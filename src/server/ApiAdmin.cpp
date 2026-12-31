// Admin: student changes, overview, sorting, benchmark, formula, notices, data. (Teachers may sort their own course.)
#include <chrono>
#include <sstream>

#include "Benchmark.h"
#include "server/Api.h"

namespace web {

void Api::addAdminRoutes() {
    add("POST", "/api/students", "admin", &Api::addStudent);
    add("POST", "/api/students/:id", "admin", &Api::editStudent);
    add("POST", "/api/students/:id/records", "admin", &Api::addRecord);
    add("POST", "/api/students/:id/records/delete", "admin", &Api::deleteRecord);
    add("GET", "/api/overview", "admin", &Api::overview);
    add("GET", "/api/sort", "admin,teacher", &Api::sort);
    add("GET", "/api/benchmark", "admin", &Api::benchmark);
    add("GET", "/api/formula", "admin,teacher", &Api::formula);
    add("POST", "/api/formula", "admin", &Api::setFormula);
    add("POST", "/api/notices", "admin", &Api::postNotice);
    add("POST", "/api/notices/dispatch", "admin", &Api::dispatch);
    add("POST", "/api/data/save", "admin", &Api::saveData);
    add("POST", "/api/data/reset", "admin", &Api::resetData);
}

// ======================= students =======================

Response Api::addStudent(Ctx& c) {
    core::Student s; s.id = c.body["id"].asString(); s.name = c.body["name"].asString(); s.major = c.body["major"].asString();
    s.cls = c.body["class"].asString(); s.phone = c.body["phone"].asString(); s.email = c.body["email"].asString();
    for (char ch : s.id) if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z'))) throw ApiError(400, "学号只能包含字母和数字");
    if (!s.id.empty()) s.name = text(c.body["name"]);
    int i = sys_.addStudent(s);
    if (i < 0) throw ApiError(400, "学号为空或已存在");
    persist();
    JsonWriter w; writeStudentRow(w, i); return ok(w.take(), "AVL 树插入 · 哈希表插入");
}

Response Api::editStudent(Ctx& c) {
    int i = needStudent(c.params["id"]);
    sys_.updateStudent(i, text(c.body["name"]), c.body["major"].asString(), c.body["class"].asString(), c.body["phone"].asString(), c.body["email"].asString());
    persist();
    JsonWriter w; writeStudentRow(w, i); return ok(w.take(), "哈希表更新");
}

Response Api::addRecord(Ctx& c) {
    int i = needStudent(c.params["id"]);
    core::Record r; r.type = core::RecordType(integer(c.body["type"].asNumber(-1), 0, 3, "请选择记录类型"));
    r.title = text(c.body["title"]); r.date = date(c.body["date"]); r.level = integer(c.body["level"].asNumber(-1), 1, 5, "等级必须是 1~5");
    sys_.addRecord(i, r); persist();
    JsonWriter w; w.beginObject().key("records"); writeRecords(w, i); w.endObject();
    return ok(w.take(), "单链表 尾插");
}

Response Api::deleteRecord(Ctx& c) {
    int i = needStudent(c.params["id"]), n = sys_.removeRecord(i, c.body["title"].asString());
    persist();
    JsonWriter w; w.beginObject().key("removed").integer(n).key("records"); writeRecords(w, i); w.endObject();
    return ok(w.take(), "单链表 删除");
}

// ======================= overview =======================

Response Api::overview(Ctx&) {
    const int kBins = 8;
    int bins[kBins] = {0}; double sum = 0;
    for (const core::Student& s : sys_.students) { int b = int(s.gpa * 2); ++bins[b < 0 ? 0 : b >= kBins ? kBins - 1 : b]; sum += s.gpa; }
    JsonWriter w; w.beginObject().key("counts").beginObject()
        .key("students").integer(sys_.students.size()).key("teachers").integer(sys_.teachers.size()).key("courses").integer(sys_.courses.size())
        .key("pendingGrading").integer(sys_.pendingGrading()).key("pendingQuestions").integer(sys_.pendingQuestions()).key("queuedNotices").integer(sys_.queuedNotices()).endObject();
    w.key("avgGpa").num(sys_.students.empty() ? 0 : sum / sys_.students.size()).key("gpaHistogram").beginArray();
    for (int b = 0; b < kBins; ++b) w.beginObject().key("from").num(b / 2.0).key("to").num((b + 1) / 2.0).key("count").integer(bins[b]).endObject();
    w.endArray().key("courses").beginArray();
    for (const core::Course& c : sys_.courses) {
        int n = 0, pass = 0; double total = 0;
        for (const core::Score& s : sys_.scores) if (s.course == c.id) { ++n; total += s.total; if (s.total >= 60) ++pass; }
        w.beginObject().key("course").integer(c.id).key("code").str(c.code).key("name").str(c.name).key("avgTotal").num(n ? total / n : 0).key("passRate").num(n ? double(pass) / n : 0).endObject();
    }
    w.endArray().key("attendance").beginArray();
    for (int c = 0; c < sys_.courses.size(); ++c) {
        ds::SparseMatrix<int> bySession = sys_.attendance[c].transpose();   // row = session
        for (int ses = 1; ses <= sys_.courses[c].sessions; ++ses) {
            int n[4] = {0}; bySession.forRow(ses, [&](int, int e) { if (e >= 1 && e <= 3) ++n[e]; });
            w.beginObject().key("course").integer(sys_.courses[c].id).key("code").str(sys_.courses[c].code).key("session").integer(ses)
             .key("absent").integer(n[core::Absent]).key("late").integer(n[core::Late]).key("leave").integer(n[core::Leave]).endObject();
        }
    }
    w.endArray().key("teachers").beginArray();
    ds::SortStats st;
    for (int t : sys_.sortTeachers(core::TeacherKey::Evaluation, ds::SortAlgo::Heap, true, st)) {
        const core::Teacher& x = sys_.teachers[t]; int c = x.courses.empty() ? -1 : sys_.courseIndex(x.courses[0]);
        w.beginObject().key("id").str(x.id).key("name").str(x.name).key("code").str(c >= 0 ? sys_.courses[c].code : "").key("rating").num(x.evaluation()).endObject();
    }
    w.endArray().key("planLength").integer(sys_.studyPlanData().length).endObject();
    return ok(w.take(), "顺序表 · 稀疏矩阵 · 关键路径");
}

// ======================= sorting =======================

Response Api::sort(Ctx& c) {
    const char* names[] = {"insertion", "shell", "bubble", "quick", "selection", "heap"};
    std::string target = c.req.param("target"), key = c.req.param("key"), algoText = c.req.param("algo");
    int a = 0; while (a < 6 && algoText != names[a]) ++a;
    bool st = target == "students", byCourse = st && key == "course";
    bool known = st ? key == "gpa" || key == "violation" || key == "honours" || key == "course" || key == "id" : target == "teachers" && (key == "evaluation" || key == "courses" || key == "id");
    if (a == 6 || !known) throw ApiError(400, "参数错误");
    if (c.who.role == "teacher" && !byCourse) throw ApiError(403, "教师只能对自己课程的成绩排序");
    int course = byCourse ? queryCourse(c) : -1;
    ds::SortAlgo algo = ds::SortAlgo(a); bool desc = c.req.param("desc") == "1";

    ds::SortStats stats; ds::SeqList<int> order;
    auto t0 = std::chrono::steady_clock::now();
    if (st) order = sys_.sortStudents(key == "gpa" ? core::StudentKey::GPA : key == "violation" ? core::StudentKey::Violation : key == "honours" ? core::StudentKey::Honours
                                      : byCourse ? core::StudentKey::CourseScore : core::StudentKey::Id, algo, desc, course, stats);
    else order = sys_.sortTeachers(key == "evaluation" ? core::TeacherKey::Evaluation : key == "courses" ? core::TeacherKey::CourseCount : core::TeacherKey::Id, algo, desc, stats);
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();

    ds::SeqList<double> total;                                   // per student index, for key = course
    if (byCourse) {
        for (int i = 0; i < sys_.students.size(); ++i) total.push_back(0);
        for (const core::Score& s : sys_.scores) if (s.course == course) { int i = sys_.studentIndex(s.sid); if (i >= 0) total[i] = s.total; }
    }
    JsonWriter w; w.beginObject().key("algoName").str(ds::sortName(algo)).key("stable").boolean(ds::isStable(algo))
        .key("comparisons").integer(stats.comparisons).key("moves").integer(stats.moves).key("ms").num(ms).key("items").beginArray();
    for (int i : order) {
        w.beginObject();
        if (st) {
            const core::Student& s = sys_.students[i]; writeStudentFields(w, i); w.key("value");
            if (key == "id") w.str(s.id); else w.num(byCourse ? total[i] : key == "gpa" ? s.gpa : key == "violation" ? s.violationSeverity() : s.honours());
        } else {
            const core::Teacher& t = sys_.teachers[i]; writeTeacherFields(w, i); w.key("value");
            if (key == "id") w.str(t.id); else w.num(key == "evaluation" ? t.evaluation() : t.courses.size());
        }
        w.endObject();
    }
    w.endArray().endObject();
    return ok(w.take(), std::string(ds::sortName(algo)) + " · 比较 " + std::to_string(stats.comparisons) + " 次 · 移动 " + std::to_string(stats.moves) + " 次");
}

Response Api::benchmark(Ctx&) {
    JsonWriter w;
    auto rows = [&](const char* name, const ds::SeqList<core::BenchRow>& v) {
        w.key(name).beginArray();
        for (const core::BenchRow& r : v) w.beginObject().key("algo").str(r.algo).key("n").integer(r.n).key("comparisons").integer(r.comparisons).key("moves").integer(r.moves).key("ms").num(r.ms).endObject();
        w.endArray();
    };
    w.beginObject(); rows("random", core::runBenchmarkRandom()); rows("sorted", core::runBenchmarkSorted()); w.endObject();
    return ok(w.take(), "6 种排序");
}

// ======================= formula =======================

static std::string formulaJson(const core::Formula& f) {
    JsonWriter w; w.beginObject().key("text").str(f.text()).key("postfix").str(f.toPostfix()).endObject(); return w.take();
}
static const char* kFormulaTag = "栈: 中缀→后缀, 双栈求值";

Response Api::formula(Ctx&) { return ok(formulaJson(sys_.formula), kFormulaTag); }

Response Api::setFormula(Ctx& c) {
    std::string f = text(c.body["text"]);
    // Try the formula on a copy first, so a bad one never replaces the working one.
    core::Formula trial;
    try { trial.parse(f); } catch (const std::exception&) { throw ApiError(400, "公式错误: 只能使用数字、变量、+ - * / 和括号"); }
    try { ds::HashMap<double> vars(11); trial.evaluate(vars); } catch (const std::exception&) { throw ApiError(400, "公式错误: 缺少运算数、运算符或括号"); }
    std::istringstream in(trial.toPostfix()); std::string tok;
    while (in >> tok)
        if (((tok[0] >= 'a' && tok[0] <= 'z') || (tok[0] >= 'A' && tok[0] <= 'Z') || tok[0] == '_') && tok != "usual" && tok != "exam" && tok != "hw" && tok != "attend")
            throw ApiError(400, "公式错误: 未知变量 " + tok + " (可用 usual exam hw attend)");
    sys_.setFormula(f); persist();
    return ok(formulaJson(sys_.formula), kFormulaTag);
}

// ======================= notices =======================

Response Api::postNotice(Ctx& c) {
    core::Notice n; n.title = text(c.body["title"]); n.body = text(c.body["body"]);
    for (std::string* s : {&n.title, &n.body}) for (char& ch : *s) if (ch == '\n' || ch == '\r') ch = ' ';   // the outbox has one message per line
    n.priority = integer(c.body["priority"].asNumber(-1), 1, 3, "请选择优先级");
    n.channels = integer(c.body["channels"].asNumber(-1), 1, 7, "请至少选择一个发送渠道");
    n.target = integer(c.body["target"].asNumber(-1), 0, 3, "请选择发送对象");
    if (n.target == core::CourseMembers) n.course = needCourse(c.body["course"].asNumber(-1));
    sys_.postNotice(n);
    JsonWriter w; w.beginObject().key("queued").integer(sys_.queuedNotices()).endObject();
    return ok(w.take(), "优先队列 (堆)");
}

Response Api::dispatch(Ctx&) {
    if (sys_.queuedNotices() == 0) throw ApiError(400, "没有待发送的通知");
    core::TeachingSystem::DispatchReport r = sys_.dispatchAll(dataDir_);
    JsonWriter w; w.beginObject().key("notices").integer(r.notices).key("sms").integer(r.sms).key("email").integer(r.email).key("app").integer(r.app)
        .key("rawBits").integer(r.rawBits).key("huffBits").integer(r.huffBits).key("ratio").num(r.rawBits ? double(r.huffBits) / r.rawBits : 0).endObject();
    return ok(w.take(), "优先队列出队 · 哈夫曼编码");
}

// ======================= data =======================

Response Api::saveData(Ctx&) { persist(); return ok("{}"); }

Response Api::resetData(Ctx& c) {
    int n = integer(c.body["students"].asNumber(80), 70, 1000, "学生人数必须是 70~1000");
    sys_.formula = core::TeachingSystem().formula;             // back to the default weights
    sys_.generate(2026, n); persist();
    Session me = c.who; sessions_.clear(); sessions_.put(c.token, me);   // other accounts may no longer exist
    JsonWriter w; w.beginObject().key("students").integer(sys_.students.size()).key("teachers").integer(sys_.teachers.size()).key("courses").integer(sys_.courses.size()).endObject();
    return ok(w.take());
}

}  // namespace web
