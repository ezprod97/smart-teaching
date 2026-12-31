// Daily teaching: attendance, homework, grading queue, Q&A queue, scores, 评教, received notices.
#include <fstream>

#include "server/Api.h"

namespace web {

void Api::addTeachingRoutes() {
    add("GET", "/api/attendance", "admin,teacher", &Api::attendance);
    add("POST", "/api/attendance", "teacher", &Api::markAttendance);
    add("GET", "/api/attendance/absentees", "admin,teacher", &Api::absentees);
    add("GET", "/api/attendance/mine", "student", &Api::myAttendance);
    add("GET", "/api/homework", "teacher,student", &Api::homework);
    add("POST", "/api/homework", "teacher", &Api::assignHomework);
    add("POST", "/api/homework/:id/submit", "student", &Api::submitHomework);
    add("GET", "/api/grading", "teacher", &Api::grading);
    add("POST", "/api/grading/next", "teacher", &Api::gradeNext);
    add("GET", "/api/questions", "teacher", &Api::questions);
    add("POST", "/api/questions", "student", &Api::ask);
    add("POST", "/api/questions/next", "teacher", &Api::answerNext);
    add("GET", "/api/questions/mine", "student", &Api::myQuestions);
    add("GET", "/api/scores", "teacher", &Api::scores);
    add("POST", "/api/scores", "teacher", &Api::setScore);
    add("POST", "/api/scores/undo", "teacher", &Api::undoScore);
    add("GET", "/api/scores/mine", "student", &Api::myScores);
    add("POST", "/api/teachers/:id/evaluate", "student", &Api::evaluate);
    add("GET", "/api/notices/mine", "teacher,student", &Api::myNotices);
}

// ======================= attendance =======================

Response Api::attendance(Ctx& c) {
    int course = queryCourse(c), ci = sys_.courseIndex(course);
    const ds::SparseMatrix<int>& m = sys_.attendance[ci];
    JsonWriter w; w.beginObject().key("sessions").integer(sys_.courses[ci].sessions).key("students").beginArray();
    for (int i : sys_.studentsInCourse(course)) w.beginObject().key("id").str(sys_.students[i].id).key("name").str(sys_.students[i].name).key("rate").num(sys_.attendanceRate(course, i)).endObject();
    w.endArray().key("cells").beginArray();
    for (const auto& t : m.triples()) w.beginObject().key("sid").str(sys_.students[t.i - 1].id).key("session").integer(t.j).key("status").integer(t.e).endObject();
    w.endArray().endObject();
    return ok(w.take(), "稀疏矩阵三元组 · 非零元 tu = " + std::to_string(m.nonzeros()));
}

Response Api::markAttendance(Ctx& c) {
    int course = bodyCourse(c), i = needStudent(c.body["sid"].asString());
    if (!enrolled(sys_.students[i].id, course)) throw ApiError(404, "该学生没有选这门课");
    int session = integer(c.body["session"].asNumber(-1), 1, sys_.courses[sys_.courseIndex(course)].sessions, "课次超出范围");
    sys_.markAttendance(course, session, i, integer(c.body["status"].asNumber(-1), 0, 3, "考勤状态错误"));
    persist();
    JsonWriter w; w.beginObject().key("rate").num(sys_.attendanceRate(course, i)).endObject();
    return ok(w.take(), "稀疏矩阵 插入/删除三元组");
}

Response Api::absentees(Ctx& c) {
    int course = queryCourse(c), session = integer(queryNumber(c, "session", -1), 1, sys_.courses[sys_.courseIndex(course)].sessions, "课次超出范围");
    JsonWriter w; w.beginObject().key("students").beginArray();
    for (int i : sys_.absenteesOfSession(course, session)) w.beginObject().key("id").str(sys_.students[i].id).key("name").str(sys_.students[i].name).endObject();
    w.endArray().endObject();
    return ok(w.take(), "快速转置 (num/cpot)");
}

Response Api::myAttendance(Ctx& c) {
    int i = needStudent(c.who.id);
    JsonWriter w; w.beginArray();
    for (int k = 0; k < sys_.courses.size(); ++k) {
        const core::Course& x = sys_.courses[k]; if (!enrolled(c.who.id, x.id)) continue;
        w.beginObject().key("course").integer(x.id).key("courseName").str(x.name).key("rate").num(sys_.attendanceRate(x.id, i)).key("entries").beginArray();
        sys_.attendance[k].forRow(i + 1, [&](int session, int e) { w.beginObject().key("session").integer(session).key("status").integer(e).endObject(); });
        w.endArray().endObject();
    }
    w.endArray();
    return ok(w.take(), "稀疏矩阵 按行 rpos");
}

// ======================= homework and the grading queue =======================

Response Api::homework(Ctx& c) {
    int course = queryCourse(c);
    JsonWriter w; w.beginArray();
    for (const core::Homework& h : sys_.homework) {
        if (h.course != course) continue;
        int submitted = 0, graded = 0; const core::Submission* mine = nullptr;
        for (const core::Submission& s : sys_.submissions) if (s.hw == h.id) { ++submitted; if (s.grade >= 0) ++graded; if (s.sid == c.who.id) mine = &s; }
        w.beginObject().key("id").integer(h.id).key("course").integer(h.course).key("tid").str(h.tid).key("title").str(h.title).key("due").str(h.due)
         .key("submitted").integer(submitted).key("graded").integer(graded);
        if (c.who.role == "student") {
            w.key("mine");
            if (mine) w.beginObject().key("content").str(mine->content).key("grade").num(mine->grade).key("comment").str(mine->comment).endObject(); else w.null();
        }
        w.endObject();
    }
    w.endArray();
    return ok(w.take(), "顺序表");
}

Response Api::assignHomework(Ctx& c) {
    int course = bodyCourse(c); std::string title = text(c.body["title"]), due = date(c.body["due"]);
    int id = sys_.assignHomework(course, c.who.id, title, due); persist();
    JsonWriter w; w.beginObject().key("id").integer(id).endObject(); return ok(w.take(), "顺序表 尾插");
}

Response Api::submitHomework(Ctx& c) {
    const std::string& p = c.params["id"]; int k = sys_.homework.indexOf([&](const core::Homework& h) { return std::to_string(h.id) == p; });
    if (k < 0) throw ApiError(404, "没有这次作业");
    int hw = sys_.homework[k].id, course = courseFor(c, sys_.homework[k].course);
    std::string content = text(c.body["content"]);
    if (sys_.submissions.indexOf([&](const core::Submission& s) { return s.hw == hw && s.sid == c.who.id; }) >= 0) throw ApiError(409, "这次作业已经提交过了");
    sys_.submitHomework(hw, c.who.id, content); persist();
    JsonWriter w; w.beginObject().key("pending").integer(sys_.pendingGrading(course)).endObject();
    return ok(w.take(), "循环队列 入队");
}

static std::string queueTag(int n) { return "循环队列 FIFO · 队长 " + std::to_string(n); }

Response Api::gradingList(int course) {
    ds::SeqList<int> q = sys_.gradingQueueOf(course);
    JsonWriter w; w.beginObject().key("pending").integer(q.size()).key("items").beginArray();
    for (int k = 0; k < q.size(); ++k) {
        const core::Submission& s = sys_.submissions[q[k]];
        int h = sys_.homework.indexOf([&](const core::Homework& x) { return x.id == s.hw; }), i = sys_.studentIndex(s.sid);
        w.beginObject().key("position").integer(k + 1).key("hw").integer(s.hw).key("hwTitle").str(h >= 0 ? sys_.homework[h].title : "?")
         .key("sid").str(s.sid).key("name").str(i >= 0 ? sys_.students[i].name : "?").key("content").str(s.content).endObject();
    }
    w.endArray().endObject();
    return ok(w.take(), queueTag(q.size()));
}
Response Api::grading(Ctx& c) { return gradingList(queryCourse(c)); }
Response Api::gradeNext(Ctx& c) {
    int course = bodyCourse(c); double g = mark(c.body["grade"]);
    const core::Submission* front = sys_.nextToGrade(course);
    if (!front) throw ApiError(400, "没有待批改的作业");
    // The page sends what it showed; a colleague may have graded it in the meantime.
    if (c.body.has("sid") && (front->sid != c.body["sid"].asString() || front->hw != c.body["hw"].asNumber(-1))) throw ApiError(409, "队首作业已变化, 请刷新后再批改");
    sys_.gradeNext(course, g, c.body["comment"].asString()); persist();
    return gradingList(course);
}

// ======================= questions =======================

Response Api::questionList(int course) {
    ds::SeqList<int> q = sys_.questionQueueOf(course);
    JsonWriter w; w.beginObject().key("pending").integer(q.size()).key("items").beginArray();
    for (int k : q) {
        const core::Question& x = sys_.questions[k]; int i = sys_.studentIndex(x.sid);
        w.beginObject().key("id").integer(x.id).key("sid").str(x.sid).key("name").str(i >= 0 ? sys_.students[i].name : "?").key("text").str(x.text).endObject();
    }
    w.endArray().endObject();
    return ok(w.take(), queueTag(q.size()));
}
Response Api::questions(Ctx& c) { return questionList(queryCourse(c)); }
Response Api::ask(Ctx& c) {
    int course = bodyCourse(c), id = sys_.askQuestion(course, c.who.id, text(c.body["text"])); persist();
    JsonWriter w; w.beginObject().key("id").integer(id).key("pending").integer(sys_.pendingQuestions(course)).endObject();
    return ok(w.take(), "循环队列 入队");
}
Response Api::answerNext(Ctx& c) {
    int course = bodyCourse(c);
    const core::Question* front = sys_.nextQuestion(course);
    if (!front) throw ApiError(400, "没有待回答的问题");
    if (c.body.has("id") && front->id != c.body["id"].asNumber(-1)) throw ApiError(409, "队首问题已变化, 请刷新后再回答");
    sys_.answerNext(course, c.who.id, text(c.body["answer"])); persist();
    return questionList(course);
}
Response Api::myQuestions(Ctx& c) {
    JsonWriter w; w.beginArray();
    for (const core::Question& q : sys_.questions) {
        if (q.sid != c.who.id) continue;
        int k = sys_.courseIndex(q.course);
        w.beginObject().key("id").integer(q.id).key("course").integer(q.course).key("courseName").str(k >= 0 ? sys_.courses[k].name : "?")
         .key("text").str(q.text).key("answer").str(q.answer).key("tid").str(q.tid).endObject();
    }
    w.endArray();
    return ok(w.take());
}

// ======================= scores =======================

Response Api::scoreList(int course) {
    JsonWriter w; w.beginObject().key("undoDepth").integer(sys_.undoDepth()).key("formula").str(sys_.formula.text()).key("items").beginArray();
    for (const core::Score& s : sys_.scores) {
        if (s.course != course) continue;
        int i = sys_.studentIndex(s.sid);
        w.beginObject().key("sid").str(s.sid).key("name").str(i >= 0 ? sys_.students[i].name : "?").key("usual").num(s.usual).key("exam").num(s.exam)
         .key("hw").num(s.hw).key("attend").num(s.attend).key("total").num(s.total).key("gradePoint").num(core::gradePoint(s.total)).endObject();
    }
    w.endArray().endObject();
    return ok(w.take(), "链栈 · 撤销深度 " + std::to_string(sys_.undoDepth()));
}
Response Api::scores(Ctx& c) { return scoreList(queryCourse(c)); }
Response Api::setScore(Ctx& c) {
    int course = bodyCourse(c); double usual = mark(c.body["usual"]), exam = mark(c.body["exam"]);
    std::string sid = sys_.students[needStudent(c.body["sid"].asString())].id;
    if (!sys_.setScore(sid, course, usual, exam)) throw ApiError(404, "该学生没有选这门课");
    persist();
    return scoreList(course);
}
Response Api::undoScore(Ctx& c) {
    int course = bodyCourse(c);
    if (sys_.undoDepth() == 0) throw ApiError(400, "没有可撤销的修改");
    if (sys_.undoTopCourse() != course) throw ApiError(409, "撤销栈顶是其他课程的修改");
    sys_.undo(); persist();
    return scoreList(course);
}
Response Api::myScores(Ctx& c) {
    int i = needStudent(c.who.id);
    JsonWriter w; w.beginObject().key("gpa").num(sys_.students[i].gpa).key("items").beginArray();
    for (int k : sys_.scoresOfStudent(c.who.id)) writeScoreRow(w, k);
    w.endArray().endObject();
    return ok(w.take(), "顺序表");
}

// ======================= evaluation and notices =======================

Response Api::evaluate(Ctx& c) {
    int t = needTeacher(c.params["id"]); bool mine = false;
    for (int course : sys_.teachers[t].courses) mine = mine || enrolled(c.who.id, course);
    if (!mine) throw ApiError(403, "只能评价自己课程的教师");
    sys_.evaluateTeacher(t, integer(c.body["stars"].asNumber(-1), 1, 5, "评分必须是 1~5 星")); persist();
    JsonWriter w; w.beginObject().key("rating").num(sys_.teachers[t].evaluation()).key("votes").integer(sys_.teachers[t].evalCount).endObject();
    return ok(w.take());
}

// Lines of outbox_app.txt look like "[紧急] @张伟 【title】body".
Response Api::myNotices(Ctx& c) {
    std::string name = c.who.role == "teacher" ? sys_.teachers[needTeacher(c.who.id)].name : sys_.students[needStudent(c.who.id)].name;
    ds::SeqList<std::string> mine; std::ifstream in(dataDir_ + "/outbox_app.txt"); std::string line;
    const std::string to = "] @" + name + " ";
    while (std::getline(in, line)) {
        size_t p = line.find(to);
        // Two students with the same name each got a line in one dispatch: show it once.
        if (line.empty() || line[0] != '[' || p == std::string::npos || p != line.find(']') || (!mine.empty() && mine.back() == line)) continue;
        mine.push_back(line);
    }
    JsonWriter w; w.beginArray();
    for (int k = mine.size() - 1; k >= 0; --k) {
        size_t p = mine[k].find(']');
        w.beginObject().key("priority").str(mine[k].substr(1, p - 1)).key("text").str(mine[k].substr(p + to.size())).endObject();
    }
    w.endArray();
    return ok(w.take());
}

}  // namespace web
