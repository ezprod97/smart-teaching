// Router, login and the helpers shared by all handlers.
#include "server/Api.h"

#include <cmath>
#include <random>
#include <sstream>

namespace web {

static const char* kPassword = "123456";   // classroom demo: every account has the same password

Api::Api(core::TeachingSystem& sys, std::string dataDir, std::string staticRoot)
    : sys_(sys), dataDir_(std::move(dataDir)), staticRoot_(std::move(staticRoot)) {
    add("POST", "/api/login", "", &Api::login);
    add("POST", "/api/logout", "admin,teacher,student", &Api::logout);
    add("GET", "/api/me", "admin,teacher,student", &Api::me);
    addReadRoutes(); addAdminRoutes(); addTeachingRoutes();
}

bool Api::match(const std::string& pattern, const std::string& path, std::map<std::string, std::string>& params) {
    std::istringstream a(pattern), b(path); std::string x, y;
    params.clear();
    for (;;) {
        bool p = bool(std::getline(a, x, '/')), q = bool(std::getline(b, y, '/'));
        if (!p || !q) return p == q;
        if (!x.empty() && x[0] == ':') { if (y.empty()) return false; params[x.substr(1)] = y; }
        else if (x != y) return false;
    }
}

Response Api::handle(const Request& r) {
    if (r.path.compare(0, 5, "/api/") != 0) return r.method == "GET" ? serveStatic(staticRoot_, r.path) : fail(404, "没有这个地址");
    try {
        Ctx c{r, {}, {}, {}, ""};
        // Literal routes win over ":id" routes because they are matched first.
        const Route* hit = nullptr;
        for (int pass = 0; pass < 2 && !hit; ++pass)
            for (const Route& t : routes_)
                if (t.method == r.method && (t.pattern.find(':') != std::string::npos) == (pass == 1) && match(t.pattern, r.path, c.params)) { hit = &t; break; }
        if (!hit) return fail(404, "没有这个地址");
        if (!hit->roles.empty()) {
            std::string h = r.header("authorization");
            if (h.compare(0, 7, "Bearer ") == 0) c.token = h.substr(7);
            Session* s = c.token.empty() ? nullptr : sessions_.get(c.token);
            if (!s) return fail(401, "请先登录");
            c.who = *s;
            if (("," + hit->roles + ",").find("," + c.who.role + ",") == std::string::npos) return fail(403, "没有权限");
        }
        if (r.method == "POST" && !r.body.empty()) {
            std::string err; c.body = JsonValue::parse(r.body, &err);
            if (!err.empty() || c.body.type() != JsonValue::Type::Object) return fail(400, "请求格式错误");
        }
        return (this->*hit->handler)(c);
    }
    catch (const ApiError& e) { return fail(e.status, e.what()); }
    catch (const std::exception& e) { return fail(400, std::string("请求无效: ") + e.what()); }
}

Response Api::ok(const std::string& dataJson, const std::string& ds) {
    Response r; r.body = "{\"ok\":true,\"data\":" + dataJson + ",\"ds\":\"" + jsonEscape(ds) + "\"}"; return r;
}
Response Api::fail(int status, const std::string& msg) {
    Response r; r.status = status; r.body = "{\"ok\":false,\"error\":\"" + jsonEscape(msg) + "\"}"; return r;
}

// ======================= checks =======================

bool Api::teaches(const Session& s, int course) const {
    int c = sys_.courseIndex(course);
    return s.role == "teacher" && c >= 0 && sys_.courses[c].teachers.contains(s.id);
}
bool Api::enrolled(const std::string& sid, int course) const {
    return sys_.scores.indexOf([&](const core::Score& x) { return x.course == course && x.sid == sid; }) >= 0;
}
int Api::needCourse(double id) const {
    int v = integer(id, 0, 1000000, "请选择课程");
    if (sys_.courseIndex(v) < 0) throw ApiError(404, "没有这门课程");
    return v;
}
int Api::courseFor(const Ctx& c, double id) const {
    int v = needCourse(id);
    if (c.who.role == "teacher" && !teaches(c.who, v)) throw ApiError(403, "不是你任教的课程");
    if (c.who.role == "student" && !enrolled(c.who.id, v)) throw ApiError(403, "你没有选这门课");
    return v;
}
int Api::needStudent(const std::string& sid) const { int i = sys_.studentIndex(sid); if (i < 0) throw ApiError(404, "找不到这名学生"); return i; }
int Api::needTeacher(const std::string& tid) const { int i = sys_.teacherIndex(tid); if (i < 0) throw ApiError(404, "找不到这位教师"); return i; }

double Api::queryNumber(const Ctx& c, const char* key, double def) {
    std::string s = c.req.param(key); if (s.empty()) return def;
    size_t k = 0; double v = 0;
    try { v = std::stod(s, &k); } catch (const std::exception&) { k = 0; }
    if (k != s.size() || !std::isfinite(v)) throw ApiError(400, "参数错误");
    return v;
}
int Api::integer(double v, int lo, int hi, const std::string& msg) {
    if (!(v >= lo && v <= hi) || v != std::floor(v)) throw ApiError(400, msg);
    return int(v);
}
double Api::mark(const JsonValue& v) {
    double x = v.asNumber(-1);
    if (!(x >= 0 && x <= 100)) throw ApiError(400, "成绩必须是 0~100 之间的数");
    return x;
}
std::string Api::text(const JsonValue& v) {
    std::string s = v.asString(); const char* ws = " \t\r\n";
    size_t a = s.find_first_not_of(ws);
    if (a == std::string::npos) throw ApiError(400, "内容不能为空");
    return s.substr(a, s.find_last_not_of(ws) - a + 1);
}
std::string Api::date(const JsonValue& v) {
    std::string s = v.asString(); bool good = s.size() == 10;
    for (size_t i = 0; good && i < 10; ++i) good = (i == 4 || i == 7) ? s[i] == '-' : (s[i] >= '0' && s[i] <= '9');
    if (!good) throw ApiError(400, "日期格式应为 YYYY-MM-DD");
    return s;
}

// ======================= shared rows =======================

void Api::writeStudentFields(JsonWriter& w, int i) const {
    const core::Student& s = sys_.students[i];
    w.key("id").str(s.id).key("name").str(s.name).key("major").str(s.major).key("class").str(s.cls).key("phone").str(s.phone).key("email").str(s.email)
     .key("gpa").num(s.gpa).key("honours").integer(s.honours()).key("violations").integer(s.violationSeverity());
}
void Api::writeRecords(JsonWriter& w, int i) const {
    w.beginArray();
    sys_.students[i].records.forEach([&](const core::Record& r) {
        w.beginObject().key("type").integer(int(r.type)).key("typeName").str(core::recordName(r.type)).key("title").str(r.title)
         .key("date").str(r.date).key("level").integer(r.level).endObject();
    });
    w.endArray();
}
void Api::writeScoreRow(JsonWriter& w, int k) const {
    const core::Score& s = sys_.scores[k];
    int c = sys_.courseIndex(s.course), t = sys_.teacherIndex(s.tid);
    w.beginObject().key("course").integer(s.course).key("courseName").str(c >= 0 ? sys_.courses[c].name : "?").key("tid").str(s.tid)
     .key("teacherName").str(t >= 0 ? sys_.teachers[t].name : s.tid).key("usual").num(s.usual).key("exam").num(s.exam).key("hw").num(s.hw)
     .key("attend").num(s.attend).key("total").num(s.total).key("gradePoint").num(core::gradePoint(s.total)).endObject();
}
void Api::writeCourseRef(JsonWriter& w, int id) const {
    int c = sys_.courseIndex(id);
    w.key("id").integer(id).key("code").str(c >= 0 ? sys_.courses[c].code : "?").key("name").str(c >= 0 ? sys_.courses[c].name : "?");
}
void Api::writeTeacherFields(JsonWriter& w, int i) const {
    const core::Teacher& t = sys_.teachers[i];
    w.key("id").str(t.id).key("name").str(t.name).key("title").str(t.title).key("phone").str(t.phone).key("email").str(t.email).key("courses").beginArray();
    for (int id : t.courses) { w.beginObject(); writeCourseRef(w, id); w.endObject(); }
    w.endArray().key("rating").num(t.evaluation()).key("votes").integer(t.evalCount);
}

// ======================= login =======================

Response Api::login(Ctx& c) {
    std::string role = c.body["role"].asString(), id = c.body["id"].asString(), name;
    int i = role == "teacher" ? sys_.teacherIndex(id) : role == "student" ? sys_.studentIndex(id) : -1;   // 折半查找 / AVL 树
    bool known = role == "admin" ? id == "admin" : i >= 0;
    if (!known || c.body["password"].asString() != kPassword) return fail(401, "账号或密码错误");
    name = role == "admin" ? "管理员" : role == "teacher" ? sys_.teachers[i].name : sys_.students[i].name;
    std::random_device rd; std::string token;
    for (int k = 0; k < 4; ++k) { char b[12]; std::snprintf(b, sizeof b, "%08x", unsigned(rd())); token += b; }
    sessions_.put(token, Session{role, id});
    JsonWriter w; w.beginObject().key("token").str(token).key("role").str(role).key("id").str(id).key("name").str(name).endObject();
    return ok(w.take());
}

Response Api::logout(Ctx& c) { sessions_.remove(c.token); return ok("{}"); }

Response Api::me(Ctx& c) {
    std::string name = c.who.role == "admin" ? "管理员" : c.who.role == "teacher" ? sys_.teachers[needTeacher(c.who.id)].name : sys_.students[needStudent(c.who.id)].name;
    JsonWriter w; w.beginObject().key("role").str(c.who.role).key("id").str(c.who.id).key("name").str(name).key("courses").beginArray();
    for (const core::Course& x : sys_.courses) {
        if (c.who.role == "teacher" ? !teaches(c.who, x.id) : c.who.role == "student" && !enrolled(c.who.id, x.id)) continue;
        w.beginObject(); writeCourseRef(w, x.id);
        w.key("pendingGrading").integer(sys_.pendingGrading(x.id)).key("pendingQuestions").integer(sys_.pendingQuestions(x.id)).endObject();
    }
    w.endArray().endObject();
    return ok(w.take());
}

}  // namespace web
