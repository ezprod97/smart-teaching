// API tests: web::Api::handle is called directly, so no socket is involved.
#include <cmath>
#include <fstream>
#include <string>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

#include "check.h"
#include "core/TeachingSystem.h"
#include "server/Api.h"
#include "server/Json.h"

namespace {
struct Reply { int status; web::JsonValue json; const web::JsonValue& data() const { return json["data"]; } std::string error() const { return json["error"].asString(); } };

Reply call(web::Api& api, const std::string& method, const std::string& url, const std::string& body, const std::string& token) {
    web::Request r; r.method = method; r.body = body;
    size_t q = url.find('?'); r.path = url.substr(0, q);
    if (q != std::string::npos) r.query = web::parseQuery(url.substr(q + 1));
    if (!token.empty()) r.headers["authorization"] = "Bearer " + token;
    web::Response res = api.handle(r); std::string err;
    Reply out{res.status, web::JsonValue::parse(res.body, &err)};
    CHECK(err.empty());
    return out;
}
std::string login(web::Api& api, const std::string& role, const std::string& id) {
    return call(api, "POST", "/api/login", "{\"role\":\"" + role + "\",\"id\":\"" + id + "\",\"password\":\"123456\"}", "").data()["token"].asString();
}
bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

struct Fixture {
    core::TeachingSystem sys; web::Api api;
    Fixture() : api(sys, dir(), "/nonexistent") { sys.generate(2026, 80); }
    static std::string dir() {
#ifdef _WIN32
        _mkdir("/tmp/st_api");
#else
        mkdir("/tmp/st_api", 0755);
#endif
        for (const char* f : {"sms", "email", "app"}) std::remove(("/tmp/st_api/outbox_" + std::string(f) + ".txt").c_str());
        return "/tmp/st_api";
    }
};
}  // namespace

static void testApiAuth() {
    Fixture f; web::Api& api = f.api;
    CHECK(call(api, "GET", "/api/me", "", "").status == 401);
    CHECK(call(api, "GET", "/api/me", "", "0123456789abcdef0123456789abcdef").status == 401);
    CHECK(call(api, "POST", "/api/login", R"({"role":"student","id":"25120008","password":"wrong"})", "").status == 401);
    CHECK(call(api, "POST", "/api/login", R"({"role":"admin","id":"T007","password":"123456"})", "").status == 401);
    CHECK(call(api, "POST", "/api/login", R"({"role":"root","id":"admin","password":"123456"})", "").error() == "账号或密码错误");
    Reply s = call(api, "POST", "/api/login", R"({"role":"student","id":"25120008","password":"123456"})", "");
    std::string st = s.data()["token"].asString();
    CHECK(s.status == 200 && st.size() == 32 && s.data()["name"].asString() == "何晨");
    CHECK(call(api, "GET", "/api/students/25120008", "", st).status == 200);
    CHECK(call(api, "GET", "/api/students/25120001", "", st).status == 403);       // not self
    CHECK(call(api, "GET", "/api/students", "", st).status == 403);
    CHECK(call(api, "GET", "/api/overview", "", st).status == 403);                // admin only
    std::string tt = login(api, "teacher", "T007");
    Reply me = call(api, "GET", "/api/me", "", tt);
    CHECK(me.data()["courses"].size() == 1 && me.data()["courses"].at(0)["id"].asNumber(-1) == 2);
    CHECK(call(api, "GET", "/api/students?course=0", "", tt).status == 403);
    CHECK(call(api, "POST", "/api/data/reset", R"({"students":80})", tt).status == 403);
    call(api, "POST", "/api/logout", "", tt); CHECK(call(api, "GET", "/api/me", "", tt).status == 401);
    CHECK(call(api, "GET", "/api/nope", "", st).status == 404);
    CHECK(call(api, "GET", "/api/me", "", login(api, "admin", "admin")).data()["courses"].size() == 6);
}

static void testApiRead() {
    Fixture f; web::Api& api = f.api; std::string a = login(api, "admin", "admin");
    Reply r = call(api, "GET", "/api/students?field=id&q=25120008", "", a);
    CHECK(r.data()["total"].asNumber(0) == 1 && r.json["ds"].asString().find("AVL 树 · 比较 ") == 0);
    r = call(api, "GET", "/api/students?field=name&q=%E5%BC%A0%E4%BC%9F", "", a);
    CHECK(r.data()["total"].asNumber(0) == 2 && has(r.json["ds"].asString(), "哈希表"));
    r = call(api, "GET", "/api/students?field=name&q=%E5%BC%A0", "", a);            // surname only: falls back to a scan
    CHECK(r.data()["total"].asNumber(0) > 2 && has(r.json["ds"].asString(), "顺序表"));
    r = call(api, "GET", "/api/students?page=2&size=10", "", a);
    CHECK(r.data()["total"].asNumber(0) == 80 && r.data()["items"].size() == 10 && r.data()["items"].at(0)["id"].asString() == "25120011");
    CHECK(call(api, "GET", "/api/students?page=99&size=10", "", a).data()["items"].size() == 0);
    CHECK(call(api, "GET", "/api/students?page=x", "", a).status == 400);
    r = call(api, "GET", "/api/students/25120008", "", a);
    CHECK(r.data()["scores"].size() == 6 && std::fabs(r.data()["gpa"].asNumber(0) - 3.3375) < 1e-6);
    CHECK(call(api, "GET", "/api/students/zzz", "", a).status == 404);
    r = call(api, "GET", "/api/teachers?q=T005", "", a);
    CHECK(r.data()["items"].size() == 1 && r.data()["items"].at(0)["courses"].at(0)["id"].asNumber(-1) == 1 && r.json["ds"].asString() == "折半查找");
    CHECK(call(api, "GET", "/api/teachers", "", a).data()["items"].size() == 18);
    CHECK(call(api, "GET", "/api/teachers/T005", "", a).data()["name"].asString() == "朱伟老师");
    r = call(api, "GET", "/api/courses", "", a);
    CHECK(r.data().size() == 6 && r.data().at(2)["prereq"].size() == 2 && r.data().at(2)["teachers"].size() == 3 && r.data().at(2)["students"].asNumber(0) == 80);
    r = call(api, "GET", "/api/search?mode=name&q=%E5%BC%A0%E4%BC%9F", "", a);
    CHECK(r.data()["hits"].size() == 2 && r.data()["hits"].at(0)["kind"].asString() == "student");
    CHECK(call(api, "GET", "/api/search?mode=id&q=25120008", "", a).data()["hits"].size() == 1);
    CHECK(call(api, "GET", "/api/search?mode=teacher&q=T005", "", a).data()["hits"].at(0)["kind"].asString() == "teacher");
    r = call(api, "GET", "/api/search?mode=fuzzy&q=%E6%95%B0%E6%8D%AE%E7%BB%93%E6%9E%84", "", a);
    CHECK(r.data()["hits"].at(0)["kind"].asString() == "course" && r.data()["hits"].at(0)["label"].asString() == "数据结构与算法基础");
    CHECK(call(api, "GET", "/api/search?mode=xx&q=1", "", a).status == 400);
    r = call(api, "GET", "/api/plan", "", a);
    CHECK(r.data()["length"].asNumber(0) == 42 && r.data()["rows"].at(1)["critical"].asBool() && r.data()["rows"].at(0)["slack"].asNumber(0) == 14);
}

static void testApiAdmin() {
    Fixture f; web::Api& api = f.api; std::string a = login(api, "admin", "admin");
    const char* add = R"({"id":"29990002","name":"新同学","major":"通信工程","class":"通信2599","phone":"1","email":"e"})";
    CHECK(call(api, "POST", "/api/students", add, a).status == 200);
    Reply r = call(api, "POST", "/api/students", add, a);
    CHECK(r.status == 400 && r.error() == "学号为空或已存在");
    CHECK(call(api, "POST", "/api/students", R"({"id":"a/b","name":"x"})", a).status == 400);      // id is used in URLs
    CHECK(call(api, "POST", "/api/students", R"({"id":"29990003","name":""})", a).status == 400);
    CHECK(call(api, "GET", "/api/students?field=name&q=新同学", "", a).data()["total"].asNumber(0) == 1);
    CHECK(call(api, "POST", "/api/students/29990002", R"({"name":"改,名","major":"m","class":"c","phone":"2","email":"e2"})", a).data()["name"].asString() == "改,名");
    r = call(api, "POST", "/api/students/29990002/records", R"({"type":3,"title":"迟到","date":"2026-01-02","level":2})", a);
    CHECK(r.data()["records"].size() == 1 && r.data()["records"].at(0)["typeName"].asString() == "不良记录");
    CHECK(call(api, "POST", "/api/students/29990002/records", R"({"type":9,"title":"x","date":"2026-01-02","level":2})", a).status == 400);
    r = call(api, "POST", "/api/students/29990002/records/delete", R"({"title":"迟到"})", a);
    CHECK(r.data()["removed"].asNumber(0) == 1 && r.data()["records"].size() == 0);

    r = call(api, "GET", "/api/sort?target=students&key=gpa&algo=heap&desc=1", "", a);
    CHECK(r.data()["items"].at(0)["gpa"].asNumber(0) >= r.data()["items"].at(1)["gpa"].asNumber(9) && r.data()["comparisons"].asNumber(0) > 0 && has(r.json["ds"].asString(), "堆"));
    CHECK(call(api, "GET", "/api/sort?target=students&key=course&course=2&algo=quick&desc=1", "", a).data()["items"].size() == 81);
    CHECK(call(api, "GET", "/api/sort?target=teachers&key=evaluation&algo=shell&desc=1", "", a).data()["items"].size() == 18);
    CHECK(call(api, "GET", "/api/sort?target=students&key=gpa&algo=nope", "", a).status == 400);
    CHECK(call(api, "GET", "/api/sort?target=students&key=nope&algo=heap", "", a).status == 400);
    std::string t = login(api, "teacher", "T007");
    CHECK(call(api, "GET", "/api/sort?target=students&key=course&course=2&algo=heap", "", t).status == 200);
    CHECK(call(api, "GET", "/api/sort?target=students&key=course&course=0&algo=heap", "", t).status == 403);
    CHECK(call(api, "GET", "/api/sort?target=students&key=gpa&algo=heap", "", t).status == 403);
    r = call(api, "GET", "/api/benchmark", "", a);
    CHECK(r.data()["random"].size() == 18 && r.data()["sorted"].size() == 2);

    r = call(api, "POST", "/api/formula", R"({"text":"0.5*exam + 0.5*usual"})", a);
    CHECK(r.data()["postfix"].asString() == "0.5 exam * 0.5 usual * + ");
    r = call(api, "POST", "/api/formula", R"({"text":"0.5*"})", a);
    CHECK(r.status == 400 && r.error().find("公式错误") == 0);
    CHECK(call(api, "POST", "/api/formula", R"({"text":"0.5*exma"})", a).status == 400);             // misspelt variable
    CHECK(call(api, "POST", "/api/formula", R"({"text":"0.5，exam"})", a).status == 400);
    CHECK(call(api, "GET", "/api/formula", "", a).data()["text"].asString() == "0.5*exam + 0.5*usual");   // bad input left it alone

    const char* note = R"({"title":"放假","body":"明天停课","priority":1,"channels":7,"target":0})";
    CHECK(call(api, "POST", "/api/notices", note, a).data()["queued"].asNumber(0) == 1);
    CHECK(call(api, "POST", "/api/notices", R"({"title":"考试","body":"周三考试","priority":3,"channels":5,"target":3,"course":2})", a).data()["queued"].asNumber(0) == 2);
    CHECK(call(api, "POST", "/api/notices", R"({"title":"","body":"x","priority":3,"channels":5,"target":1})", a).status == 400);
    CHECK(call(api, "POST", "/api/notices", R"({"title":"x","body":"x","priority":3,"channels":5,"target":3,"course":77})", a).status == 404);
    r = call(api, "POST", "/api/notices/dispatch", "", a);
    CHECK(r.data()["notices"].asNumber(0) == 2 && r.data()["huffBits"].asNumber(9e9) < r.data()["rawBits"].asNumber(0));
    CHECK(call(api, "POST", "/api/notices/dispatch", "", a).status == 400);                          // nothing queued
    std::string z = login(api, "student", "25120005");                                            // one of two 张伟
    r = call(api, "GET", "/api/notices/mine", "", z);
    CHECK(r.data().size() == 2 && r.data().at(0)["text"].asString() == "【放假】明天停课" && r.data().at(1)["priority"].asString() == "紧急");

    r = call(api, "GET", "/api/overview", "", a);
    CHECK(r.data()["counts"]["students"].asNumber(0) == 81 && r.data()["planLength"].asNumber(0) == 42 && r.data()["attendance"].size() == 96);
    int sum = 0; for (size_t i = 0; i < r.data()["gpaHistogram"].size(); ++i) sum += int(r.data()["gpaHistogram"].at(i)["count"].asNumber(0));
    CHECK(sum == 81);
    core::TeachingSystem b; b.load("/tmp/st_api"); CHECK(b.students.size() == 81 && b.studentsByName("改,名").size() == 1);

    CHECK(call(api, "POST", "/api/data/reset", R"({"students":20})", a).status == 400);
    r = call(api, "POST", "/api/data/reset", R"({"students":100})", a);
    CHECK(r.data()["students"].asNumber(0) == 100 && f.sys.formula.text() == "0.1*attend + 0.2*hw + 0.2*usual + 0.5*exam");
    CHECK(call(api, "GET", "/api/me", "", a).status == 200 && call(api, "GET", "/api/me", "", z).status == 401);   // others log in again
    CHECK(call(api, "POST", "/api/data/save", "", a).status == 200);
}

static void testApiTeacherFlow() {
    Fixture f; web::Api& api = f.api; std::string t = login(api, "teacher", "T007");
    Reply r = call(api, "GET", "/api/grading?course=2", "", t);
    int n = int(r.data()["pending"].asNumber(0));
    CHECK(n > 0 && r.data()["items"].at(0)["position"].asNumber(0) == 1 && int(r.data()["items"].size()) == n);
    std::string second = r.data()["items"].at(1)["sid"].asString();
    r = call(api, "POST", "/api/grading/next", R"({"course":2,"grade":88,"comment":"好"})", t);
    CHECK(r.data()["pending"].asNumber(0) == n - 1 && r.data()["items"].at(0)["sid"].asString() == second);
    CHECK(call(api, "POST", "/api/grading/next", R"({"course":2,"grade":101})", t).status == 400);
    CHECK(call(api, "POST", "/api/grading/next", R"({"course":2})", t).status == 400);
    CHECK(call(api, "GET", "/api/grading?course=0", "", t).status == 403 && call(api, "GET", "/api/grading", "", t).status == 400);
    CHECK(f.sys.pendingGrading(2) == n - 1);
    // Three teachers share a course queue: grading must hit the submission the teacher was looking at.
    r = call(api, "POST", "/api/grading/next", R"({"course":2,"grade":60,"hw":1,"sid":"00000000"})", t);
    CHECK(r.status == 409 && f.sys.pendingGrading(2) == n - 1);
    CHECK(call(api, "POST", "/api/questions/next", R"({"course":2,"answer":"x","id":999})", t).status == 409 && f.sys.pendingQuestions(2) == 2);
    while (f.sys.nextToGrade(2)) f.sys.gradeNext(2, 80, "");
    r = call(api, "POST", "/api/grading/next", R"({"course":2,"grade":88,"comment":""})", t);
    CHECK(r.status == 400 && r.error() == "没有待批改的作业");

    r = call(api, "GET", "/api/questions?course=2", "", t);
    CHECK(r.data()["pending"].asNumber(0) == 2 && r.data()["items"].at(0)["text"].asString() == "快速排序为什么在有序序列上最慢？");
    CHECK(call(api, "POST", "/api/questions/next", R"({"course":2,"answer":"  "})", t).status == 400);
    CHECK(call(api, "POST", "/api/questions/next", R"({"course":2,"answer":"因为"})", t).data()["pending"].asNumber(0) == 1);
    call(api, "POST", "/api/questions/next", R"({"course":2,"answer":"两次"})", t);
    CHECK(call(api, "POST", "/api/questions/next", R"({"course":2,"answer":"x"})", t).error() == "没有待回答的问题");

    auto absent = [&]() { Reply x = call(api, "GET", "/api/attendance/absentees?course=2&session=3", "", t); bool y = false; for (size_t i = 0; i < x.data()["students"].size(); ++i) y = y || x.data()["students"].at(i)["id"].asString() == "25120008"; return y; };
    CHECK(call(api, "POST", "/api/attendance", R"({"course":2,"session":3,"sid":"25120008","status":3})", t).status == 200 && absent());
    CHECK(call(api, "POST", "/api/attendance", R"({"course":2,"session":3,"sid":"25120008","status":0})", t).status == 200 && !absent());
    CHECK(call(api, "POST", "/api/attendance", R"({"course":2,"session":17,"sid":"25120008","status":0})", t).status == 400);
    CHECK(call(api, "POST", "/api/attendance", R"({"course":2,"session":1,"sid":"25120008","status":4})", t).status == 400);
    r = call(api, "GET", "/api/attendance?course=2", "", t);
    CHECK(r.data()["sessions"].asNumber(0) == 16 && r.data()["students"].size() == 80 && int(r.data()["cells"].size()) == f.sys.attendance[2].nonzeros());

    r = call(api, "POST", "/api/homework", R"({"course":2,"title":"第4次作业","due":"2026-01-10"})", t);
    CHECK(r.status == 200);
    CHECK(call(api, "POST", "/api/homework", R"({"course":2,"title":"x","due":"soon"})", t).status == 400);
    CHECK(call(api, "GET", "/api/homework?course=2", "", t).data().size() == 4);

    double before = f.sys.scores[f.sys.scoresOfStudent("25120008")[2]].usual;
    r = call(api, "POST", "/api/scores", R"({"course":2,"sid":"25120008","usual":100,"exam":100})", t);
    CHECK(r.data()["undoDepth"].asNumber(0) == 1 && r.data()["items"].size() == 80);
    r = call(api, "POST", "/api/scores/undo", R"({"course":2})", t);
    CHECK(r.data()["undoDepth"].asNumber(-1) == 0 && f.sys.scores[f.sys.scoresOfStudent("25120008")[2]].usual == before);
    CHECK(call(api, "POST", "/api/scores/undo", R"({"course":2})", t).error() == "没有可撤销的修改");
    std::string t1 = login(api, "teacher", "T001");
    call(api, "POST", "/api/scores", R"({"course":0,"sid":"25120008","usual":90,"exam":90})", t1);
    CHECK(call(api, "POST", "/api/scores/undo", R"({"course":2})", t).status == 409 && f.sys.undoDepth() == 1);
}

static void testApiStudentFlow() {
    Fixture f; web::Api& api = f.api; std::string s = login(api, "student", "25120008"), t = login(api, "teacher", "T007");
    CHECK(call(api, "POST", "/api/questions", R"({"course":2,"text":"栈和队列的\n区别？"})", s).data()["pending"].asNumber(0) == 3);
    Reply r = call(api, "GET", "/api/questions?course=2", "", t);
    CHECK(r.data()["pending"].asNumber(0) == 3 && r.data()["items"].at(2)["text"].asString() == "栈和队列的\n区别？");
    CHECK(call(api, "GET", "/api/questions/mine", "", s).data().at(0)["answer"].asString().empty());
    int hw = int(call(api, "POST", "/api/homework", R"({"course":2,"title":"新作业","due":"2026-01-10"})", t).data()["id"].asNumber(0));
    std::string url = "/api/homework/" + std::to_string(hw) + "/submit"; int n = f.sys.pendingGrading(2);
    CHECK(call(api, "POST", url, R"({"content":""})", s).status == 400);
    CHECK(call(api, "POST", url, R"({"content":"答案"})", s).data()["pending"].asNumber(0) == n + 1);
    CHECK(call(api, "POST", url, R"({"content":"再交"})", s).status == 409);                   // one submission per homework
    CHECK(call(api, "POST", "/api/homework/9999/submit", R"({"content":"答案"})", s).status == 404);
    r = call(api, "GET", "/api/grading?course=2", "", t);
    CHECK(r.data()["items"].at(size_t(n))["sid"].asString() == "25120008" && r.data()["items"].at(size_t(n))["content"].asString() == "答案");
    r = call(api, "GET", "/api/homework?course=2", "", s);
    CHECK(r.data().size() == 4 && r.data().at(3)["mine"]["content"].asString() == "答案" && r.data().at(3)["mine"]["grade"].asNumber(0) == -1);
    CHECK(call(api, "GET", "/api/scores/mine", "", s).data()["items"].size() == 6);
    CHECK(call(api, "GET", "/api/attendance/mine", "", s).data().size() == 6);
    int votes = f.sys.teachers[6].evalCount;
    CHECK(call(api, "POST", "/api/teachers/T007/evaluate", R"({"stars":5})", s).data()["votes"].asNumber(0) == votes + 1);
    CHECK(call(api, "POST", "/api/teachers/T007/evaluate", R"({"stars":9})", s).status == 400);
    CHECK(call(api, "POST", "/api/scores", R"({"course":2,"sid":"25120008","usual":100,"exam":100})", s).status == 403);
    CHECK(call(api, "GET", "/api/notices/mine", "", s).data().size() == 0);
}

static void testApiRejectsBadInput() {
    Fixture f; web::Api& api = f.api; std::string t = login(api, "teacher", "T007");
    CHECK(call(api, "POST", "/api/scores", R"({"course":2,"sid":"25120008","usual":"abc","exam":80})", t).error() == "成绩必须是 0~100 之间的数");
    CHECK(call(api, "POST", "/api/scores", R"({"course":2,"sid":"25120008","usual":80,"exam":120})", t).status == 400);
    CHECK(call(api, "POST", "/api/scores", R"({"course":2,"sid":"00000000","usual":80,"exam":80})", t).status == 404);
    CHECK(call(api, "POST", "/api/scores", R"({"course":"x","sid":"25120008","usual":80,"exam":80})", t).status == 400);
    CHECK(call(api, "POST", "/api/scores", "{bad json", t).error() == "请求格式错误");
    CHECK(call(api, "POST", "/api/scores", "[1,2]", t).status == 400);
    CHECK(f.sys.undoDepth() == 0 && call(api, "GET", "/api/me", "", t).status == 200);
}

void runApiTests() {
    testApiAuth(); testApiRead(); testApiAdmin(); testApiTeacherFlow(); testApiStudentFlow(); testApiRejectsBadInput();
}
