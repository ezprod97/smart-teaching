// Lookups: students, teachers, courses, study plan, search.
#include "ds/Search.h"
#include "server/Api.h"

namespace web {

void Api::addReadRoutes() {
    add("GET", "/api/students", "admin,teacher", &Api::students);
    add("GET", "/api/students/:id", "admin,teacher,student", &Api::student);
    add("GET", "/api/teachers", "admin", &Api::teachers);
    add("GET", "/api/teachers/:id", "admin,student", &Api::teacher);
    add("GET", "/api/courses", "admin,teacher,student", &Api::courses);
    add("GET", "/api/plan", "admin,teacher,student", &Api::plan);
    add("GET", "/api/search", "admin", &Api::search);
}

static std::string avlTag(int comparisons) { return "AVL 树 · 比较 " + std::to_string(comparisons) + " 次"; }

Response Api::students(Ctx& c) {
    std::string q = c.req.param("q"), field = c.req.param("field"), ds = "顺序表遍历";
    int page = integer(queryNumber(c, "page", 1), 1, 1000000, "参数错误"), size = integer(queryNumber(c, "size", 10), 1, 1000, "参数错误");
    // Who may be listed: everyone (admin), or the members of the teacher's courses.
    ds::SeqList<bool> visible; for (int i = 0; i < sys_.students.size(); ++i) visible.push_back(false);
    if (!c.req.param("course").empty()) { for (int i : sys_.studentsInCourse(queryCourse(c))) visible[i] = true; }
    else if (c.who.role == "admin") { for (int i = 0; i < visible.size(); ++i) visible[i] = true; }
    else for (const core::Course& x : sys_.courses) if (teaches(c.who, x.id)) for (int i : sys_.studentsInCourse(x.id)) visible[i] = true;

    ds::SeqList<int> found; bool done = q.empty();
    if (q.empty()) { for (int i = 0; i < sys_.students.size(); ++i) found.push_back(i); }
    else if (field == "id") {
        int cmp = 0; int* p = sys_.studentTree().find(q, &cmp);
        if (p) { found.push_back(*p); ds = avlTag(cmp); done = true; }
    } else if (field == "name") {
        found = sys_.studentsByName(q);
        if (!found.empty()) { ds = "哈希表 (BKDR, 链地址法)"; done = true; }
    } else if (field != "class" && field != "major") throw ApiError(400, "参数错误");
    if (!done)   // class, major, or only part of an id / name: scan
        for (int i = 0; i < sys_.students.size(); ++i) {
            const core::Student& s = sys_.students[i];
            if (ds::containsCI(field == "id" ? s.id : field == "name" ? s.name : field == "class" ? s.cls : s.major, q)) found.push_back(i);
        }
    int total = 0; long long from = (long long)(page - 1) * size;
    JsonWriter items; items.beginArray();
    for (int i : found) { if (!visible[i]) continue; if (total >= from && total < from + size) writeStudentRow(items, i); ++total; }
    items.endArray();
    JsonWriter w; w.beginObject().key("total").integer(total).key("items").raw(items.take()).endObject();
    return ok(w.take(), ds);
}

Response Api::student(Ctx& c) {
    const std::string& id = c.params["id"];
    if (c.who.role == "student" && id != c.who.id) throw ApiError(403, "只能查看自己的信息");
    int cmp = 0; int* p = sys_.studentTree().find(id, &cmp);
    if (!p) throw ApiError(404, "找不到这名学生");
    if (c.who.role == "teacher") {
        bool mine = false; for (const core::Course& x : sys_.courses) mine = mine || (teaches(c.who, x.id) && enrolled(id, x.id));
        if (!mine) throw ApiError(403, "不是你课程的学生");
    }
    JsonWriter w; w.beginObject(); writeStudentFields(w, *p);
    w.key("records"); writeRecords(w, *p);
    w.key("scores").beginArray(); for (int k : sys_.scoresOfStudent(id)) writeScoreRow(w, k);
    w.endArray().endObject();
    return ok(w.take(), avlTag(cmp));
}

Response Api::teachers(Ctx& c) {
    std::string q = c.req.param("q"), ds = "顺序表遍历";
    JsonWriter w; w.beginObject().key("items").beginArray();
    int t = q.empty() ? -1 : sys_.teacherIndex(q);
    if (t >= 0) { writeTeacherRow(w, t); ds = "折半查找"; }
    else for (int i = 0; i < sys_.teachers.size(); ++i) if (q.empty() || ds::containsCI(sys_.teachers[i].name, q) || ds::containsCI(sys_.teachers[i].id, q)) writeTeacherRow(w, i);
    w.endArray().endObject();
    return ok(w.take(), ds);
}

Response Api::teacher(Ctx& c) { JsonWriter w; writeTeacherRow(w, needTeacher(c.params["id"])); return ok(w.take(), "折半查找"); }

Response Api::courses(Ctx&) {
    JsonWriter w; w.beginArray();
    for (const core::Course& x : sys_.courses) {
        w.beginObject(); writeCourseRef(w, x.id);
        w.key("credit").num(x.credit).key("weeks").integer(x.weeks).key("sessions").integer(x.sessions).key("prereq").beginArray();
        for (int p : x.prereq) w.integer(p);
        w.endArray().key("teachers").beginArray();
        for (const std::string& tid : x.teachers) { int t = sys_.teacherIndex(tid); w.beginObject().key("id").str(tid).key("name").str(t >= 0 ? sys_.teachers[t].name : tid).endObject(); }
        w.endArray().key("students").integer(sys_.studentsInCourse(x.id).size()).endObject();
    }
    w.endArray();
    return ok(w.take(), "顺序表");
}

Response Api::plan(Ctx&) {
    core::TeachingSystem::PlanData p = sys_.studyPlanData();
    JsonWriter w; w.beginObject().key("ok").boolean(p.ok).key("order").beginArray();
    for (int id : p.order) w.integer(id);
    w.endArray().key("rows").beginArray();
    for (int c = 0; p.ok && c < sys_.courses.size(); ++c) {
        const core::Course& x = sys_.courses[c];
        w.beginObject().key("course").integer(x.id).key("code").str(x.code).key("name").str(x.name).key("weeks").integer(x.weeks)
         .key("ve").integer(p.ve[c]).key("vl").integer(p.vl[c]).key("slack").integer(p.vl[c] - p.ve[c]).key("critical").boolean(p.ve[c] == p.vl[c]).endObject();
    }
    w.endArray().key("length").integer(p.length).key("critical").beginArray();
    for (int k = 0; k < p.critU.size(); ++k) w.beginObject().key("from").integer(p.critU[k]).key("to").integer(p.critV[k]).endObject();
    w.endArray().endObject();
    return ok(w.take(), "邻接表 · 拓扑排序(栈) · 关键路径 ve/vl");
}

Response Api::search(Ctx& c) {
    std::string mode = c.req.param("mode"), q = c.req.param("q"), ds;
    if (q.empty()) throw ApiError(400, "请输入关键词");
    JsonWriter w; w.beginObject().key("hits").beginArray();
    auto hit = [&](int kind, int i, const std::string& field, int distance) {
        const std::string id = kind == 0 ? sys_.students[i].id : kind == 1 ? sys_.teachers[i].id : std::to_string(sys_.courses[i].id);
        const std::string& label = kind == 0 ? sys_.students[i].name : kind == 1 ? sys_.teachers[i].name : sys_.courses[i].name;
        w.beginObject().key("kind").str(kind == 0 ? "student" : kind == 1 ? "teacher" : "course").key("id").str(id).key("label").str(label)
         .key("field").str(field).key("distance").integer(distance).endObject();
    };
    if (mode == "id") { int cmp = 0; int* p = sys_.studentTree().find(q, &cmp); if (p) hit(0, *p, "学号: " + q, 0); ds = avlTag(cmp); }
    else if (mode == "name") { for (int i : sys_.studentsByName(q)) hit(0, i, "姓名: " + q, 0); ds = "哈希表"; }
    else if (mode == "teacher") { int t = sys_.teacherIndex(q); if (t >= 0) hit(1, t, "工号: " + q, 0); ds = "折半查找"; }
    else if (mode == "fuzzy") { for (const core::SearchHit& h : sys_.fuzzySearch(q)) hit(h.kind, h.index, h.field, h.distance); ds = "编辑距离 (动态规划)"; }
    else throw ApiError(400, "参数错误");
    w.endArray().endObject();
    return ok(w.take(), ds);
}

}  // namespace web
