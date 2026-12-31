#include "core/TeachingSystem.h"

#include <cstdio>
#include <fstream>
#include <sstream>

#include "ds/Search.h"

namespace core {

static std::string fmt1(double x) { char b[32]; std::snprintf(b, sizeof b, "%.1f", x); return b; }
static std::string fmt2(double x) { char b[32]; std::snprintf(b, sizeof b, "%.2f", x); return b; }

TeachingSystem::TeachingSystem() : formula("0.1*attend + 0.2*hw + 0.2*usual + 0.5*exam") {}

// ======================= indexes and lookups =======================

void TeachingSystem::rebuildIndexes() {
    byStudentId_.clear();
    byName_.clear();
    for (int i = 0; i < students.size(); ++i) {
        byStudentId_.insert(students[i].id, i);
        byName_.getOrAdd(students[i].name).push_back(i);
    }
    // Teachers sorted by id (straight insertion: stable and small n) for 折半查找.
    teacherOrder_.clear();
    for (int i = 0; i < teachers.size(); ++i) teacherOrder_.push_back(i);
    ds::SortStats st;
    ds::insertionSort(teacherOrder_.data(), teacherOrder_.size(), [this](int a, int b) { return teachers[a].id < teachers[b].id; }, st);
    while (attendance.size() < courses.size()) attendance.push_back(ds::SparseMatrix<int>());
    for (int c = 0; c < courses.size(); ++c)
        if (attendance[c].rows() != students.size() || attendance[c].cols() != courses[c].sessions)
            attendance[c].resize(students.size(), courses[c].sessions);
}

int TeachingSystem::studentIndex(const std::string& id) const { int* p = byStudentId_.find(id); return p ? *p : -1; }

int TeachingSystem::teacherIndex(const std::string& id) const {
    struct KeyOf { const TeachingSystem* s; const std::string& operator()(int i) const { return s->teachers[i].id; } };
    int k = ds::binarySearch(teacherOrder_.begin(), teacherOrder_.size(), id, KeyOf{this});
    return k < 0 ? -1 : teacherOrder_[k];
}

int TeachingSystem::courseIndex(int id) const { return courses.indexOf([id](const Course& c) { return c.id == id; }); }

ds::SeqList<int> TeachingSystem::studentsByName(const std::string& name) const {
    ds::SeqList<int>* p = byName_.get(name);
    return p ? *p : ds::SeqList<int>();
}

ds::SeqList<int> TeachingSystem::scoresOfStudent(const std::string& sid) const {
    ds::SeqList<int> r;
    for (int i = 0; i < scores.size(); ++i) if (scores[i].sid == sid) r.push_back(i);
    return r;
}

ds::SeqList<int> TeachingSystem::studentsInCourse(int course) const {
    ds::SeqList<int> r;
    for (const Score& s : scores) if (s.course == course) { int i = studentIndex(s.sid); if (i >= 0) r.push_back(i); }
    return r;
}

// 模糊查找: substring match first (distance 0), otherwise smallest edit distance against any
// window of the field. Results sorted by distance with straight insertion (stable).
ds::SeqList<SearchHit> TeachingSystem::fuzzySearch(const std::string& q, int maxHits) const {
    ds::SeqList<SearchHit> hits;
    int len = ds::utf8Chars(q).size();
    if (len == 0) return hits;
    int maxEdits = len <= 1 ? 0 : len <= 3 ? 1 : 2;
    auto test = [&](int kind, int idx, const std::string& field, const char* label) {
        int d = ds::containsCI(field, q) ? 0 : ds::fuzzyDistance(field, q);
        if (d <= maxEdits) { SearchHit h; h.kind = kind; h.index = idx; h.distance = d; h.field = std::string(label) + ": " + field; hits.push_back(h); return true; }
        return false;
    };
    for (int i = 0; i < students.size(); ++i) {
        const Student& s = students[i];
        test(0, i, s.name, "姓名") || test(0, i, s.id, "学号") || test(0, i, s.major, "专业") || test(0, i, s.cls, "班级");
    }
    for (int i = 0; i < teachers.size(); ++i) test(1, i, teachers[i].name, "教师") || test(1, i, teachers[i].id, "工号");
    for (int i = 0; i < courses.size(); ++i) test(2, i, courses[i].name, "课程") || test(2, i, courses[i].code, "课程号");
    ds::SortStats st;
    ds::insertionSort(hits.data(), hits.size(), [](const SearchHit& a, const SearchHit& b) { return a.distance < b.distance; }, st);
    while (hits.size() > maxHits) hits.pop_back();
    return hits;
}

std::string TeachingSystem::studentDetail(int i) const {
    const Student& s = students[i];
    std::ostringstream o;
    o << "学号 " << s.id << "  姓名 " << s.name << "  专业 " << s.major << "  班级 " << s.cls << "\n"
      << "电话 " << s.phone << "  邮箱 " << s.email << "  GPA " << fmt2(s.gpa) << "\n";
    o << "课程成绩 (平时/期末/作业/考勤 → 总评):\n";
    ds::SeqList<int> sc = scoresOfStudent(s.id);
    for (int k : sc) {
        const Score& x = scores[k];
        int c = courseIndex(x.course), t = teacherIndex(x.tid);
        o << "  " << (c >= 0 ? courses[c].name : "?") << " [" << (t >= 0 ? teachers[t].name : x.tid) << "]  "
          << fmt1(x.usual) << " / " << fmt1(x.exam) << " / " << fmt1(x.hw) << " / " << fmt1(x.attend)
          << " → " << fmt1(x.total) << " (绩点 " << fmt1(gradePoint(x.total)) << ")\n";
    }
    o << "记录:\n";
    if (s.records.empty()) o << "  (无)\n";
    s.records.forEach([&](const Record& r) { o << "  [" << recordName(r.type) << "] " << r.title << "  " << r.date << "  等级 " << r.level << "\n"; });
    o << "不良记录严重程度合计: " << s.violationSeverity() << "  荣誉分: " << s.honours() << "\n";
    return o.str();
}

std::string TeachingSystem::teacherDetail(int i) const {
    const Teacher& t = teachers[i];
    std::ostringstream o;
    o << "工号 " << t.id << "  姓名 " << t.name << "  职称 " << t.title << "\n电话 " << t.phone << "  邮箱 " << t.email << "\n";
    o << "授课效果评价 " << fmt2(t.evaluation()) << " (" << t.evalCount << " 份)\n任课:\n";
    for (int cid : t.courses) {
        int c = courseIndex(cid); int n = 0; double sum = 0;
        for (const Score& s : scores) if (s.course == cid && s.tid == t.id) { ++n; sum += s.total; }
        o << "  " << (c >= 0 ? courses[c].name : "?") << "  学生 " << n << " 人  平均总评 " << fmt1(n ? sum / n : 0) << "\n";
    }
    int hw = 0, graded = 0;
    for (const Homework& h : homework) if (h.tid == t.id) { ++hw; for (const Submission& s : submissions) if (s.hw == h.id && s.grade >= 0) ++graded; }
    int answered = 0; for (const Question& q : questions) if (q.tid == t.id && !q.answer.empty()) ++answered;
    o << "布置作业 " << hw << " 次, 已批改 " << graded << " 份, 已答疑 " << answered << " 条\n";
    return o.str();
}

std::string TeachingSystem::courseDetail(int i) const {
    const Course& c = courses[i];
    std::ostringstream o;
    o << c.code << " " << c.name << "  学分 " << c.credit << "  周数 " << c.weeks << "  课次 " << c.sessions << "\n任课教师: ";
    for (const std::string& tid : c.teachers) { int t = teacherIndex(tid); o << (t >= 0 ? teachers[t].name : tid) << " "; }
    o << "\n先修课程: ";
    if (c.prereq.empty()) o << "(无)";
    for (int p : c.prereq) { int k = courseIndex(p); o << (k >= 0 ? courses[k].name : "?") << " "; }
    int n = 0; double sum = 0; for (const Score& s : scores) if (s.course == c.id) { ++n; sum += s.total; }
    o << "\n选课人数 " << n << "  平均总评 " << fmt1(n ? sum / n : 0) << "\n";
    return o.str();
}

// ======================= students =======================

int TeachingSystem::addStudent(const Student& s) {
    if (s.id.empty() || studentIndex(s.id) >= 0) return -1;
    students.push_back(s);
    rebuildIndexes();
    for (const Course& c : courses) {   // enrol in every course with the first teacher
        Score sc; sc.sid = s.id; sc.course = c.id; sc.tid = c.teachers.empty() ? "" : c.teachers[0];
        scores.push_back(sc);
    }
    computeAll();
    return students.size() - 1;
}

bool TeachingSystem::updateStudent(int i, const std::string& name, const std::string& major, const std::string& cls,
                                   const std::string& phone, const std::string& email) {
    if (i < 0 || i >= students.size()) return false;
    Student& s = students[i];
    s.name = name; s.major = major; s.cls = cls; s.phone = phone; s.email = email;
    rebuildIndexes();                   // the name hash table must follow the new name
    return true;
}

int TeachingSystem::removeRecord(int i, const std::string& title) {
    return students[i].records.removeIf([&](const Record& r) { return r.title == title; });
}

// ======================= teaching activities =======================

void TeachingSystem::markAttendance(int course, int session, int studentIdx, int status) {
    attendance[courseIndex(course)].set(studentIdx + 1, session, status);
}

// rate = 1 - (absent + 0.5 * late) / sessions; 请假 (leave) is not counted against the student.
double TeachingSystem::attendanceRate(int course, int studentIdx) const {
    int c = courseIndex(course);
    double lost = 0;
    attendance[c].forRow(studentIdx + 1, [&](int, int e) { if (e == Absent) lost += 1; else if (e == Late) lost += 0.5; });
    return 1.0 - lost / courses[c].sessions;
}

// Column view through the 快速转置: the transpose's row = one session.
ds::SeqList<int> TeachingSystem::absenteesOfSession(int course, int session) const {
    ds::SeqList<int> r;
    ds::SparseMatrix<int> t = attendance[courseIndex(course)].transpose();
    t.forRow(session, [&](int studentRow, int e) { if (e == Absent) r.push_back(studentRow - 1); });
    return r;
}

int TeachingSystem::assignHomework(int course, const std::string& tid, const std::string& title, const std::string& due) {
    Homework h; h.id = homework.size() ? homework.back().id + 1 : 1; h.course = course; h.tid = tid; h.title = title; h.due = due;
    homework.push_back(h);
    return h.id;
}

void TeachingSystem::resetQueues() {
    gradingQueues_.clear(); qaQueues_.clear();
    for (int c = 0; c < courses.size(); ++c) { gradingQueues_.push_back(ds::CircularQueue<int>()); qaQueues_.push_back(ds::CircularQueue<int>()); }
    while (!undo_.empty()) undo_.pop();          // undo steps hold indexes into the old score table
    while (!notices_.empty()) notices_.pop();
}

static int totalSize(const ds::SeqList<ds::CircularQueue<int>>& qs) { int n = 0; for (const auto& q : qs) n += q.size(); return n; }
static ds::SeqList<int> listQueue(const ds::CircularQueue<int>& q) { ds::SeqList<int> r; for (int i = 0; i < q.size(); ++i) r.push_back(q.peek(i)); return r; }

void TeachingSystem::submitHomework(int hw, const std::string& sid, const std::string& content) {
    Submission s; s.hw = hw; s.sid = sid; s.content = content;
    submissions.push_back(s);
    int h = homework.indexOf([hw](const Homework& x) { return x.id == hw; });
    int c = h >= 0 ? courseIndex(homework[h].course) : -1;
    if (c >= 0) gradingQueues_[c].enqueue(submissions.size() - 1);
}

int TeachingSystem::pendingGrading() const { return totalSize(gradingQueues_); }
int TeachingSystem::pendingGrading(int course) const { int c = courseIndex(course); return c < 0 ? 0 : gradingQueues_[c].size(); }
ds::SeqList<int> TeachingSystem::gradingQueueOf(int course) const { int c = courseIndex(course); return c < 0 ? ds::SeqList<int>() : listQueue(gradingQueues_[c]); }

const Submission* TeachingSystem::nextToGrade(int course) {
    int c = courseIndex(course);
    return c < 0 || gradingQueues_[c].empty() ? nullptr : &submissions[gradingQueues_[c].front()];
}

void TeachingSystem::gradeNext(int course, double grade, const std::string& comment) {
    int c = courseIndex(course);
    if (c < 0 || gradingQueues_[c].empty()) return;
    int k = gradingQueues_[c].dequeue();
    submissions[k].grade = grade; submissions[k].comment = comment;
}

int TeachingSystem::askQuestion(int course, const std::string& sid, const std::string& text) {
    Question q; q.id = questions.size() + 1; q.course = course; q.sid = sid; q.text = text;
    questions.push_back(q);
    int c = courseIndex(course);
    if (c >= 0) qaQueues_[c].enqueue(questions.size() - 1);
    return q.id;
}

int TeachingSystem::pendingQuestions() const { return totalSize(qaQueues_); }
int TeachingSystem::pendingQuestions(int course) const { int c = courseIndex(course); return c < 0 ? 0 : qaQueues_[c].size(); }
ds::SeqList<int> TeachingSystem::questionQueueOf(int course) const { int c = courseIndex(course); return c < 0 ? ds::SeqList<int>() : listQueue(qaQueues_[c]); }

const Question* TeachingSystem::nextQuestion(int course) {
    int c = courseIndex(course);
    return c < 0 || qaQueues_[c].empty() ? nullptr : &questions[qaQueues_[c].front()];
}

void TeachingSystem::answerNext(int course, const std::string& tid, const std::string& answer) {
    int c = courseIndex(course);
    if (c < 0 || qaQueues_[c].empty()) return;
    int k = qaQueues_[c].dequeue();
    questions[k].tid = tid; questions[k].answer = answer;
}

void TeachingSystem::evaluateTeacher(int t, double stars) { teachers[t].evalSum += stars; teachers[t].evalCount += 1; }

void TeachingSystem::addRecord(int i, const Record& r) { students[i].records.push_back(r); }

// ======================= grades =======================

bool TeachingSystem::setScore(const std::string& sid, int course, double usual, double exam) {
    int k = scores.indexOf([&](const Score& s) { return s.sid == sid && s.course == course; });
    if (k < 0) return false;
    undo_.push(UndoAction{k, scores[k]});
    scores[k].usual = usual; scores[k].exam = exam;
    computeAll();
    return true;
}

bool TeachingSystem::undo() {
    if (undo_.empty()) return false;
    UndoAction a = undo_.pop();
    scores[a.scoreIdx] = a.before;
    computeAll();
    return true;
}

double TeachingSystem::homeworkAverage(int course, const std::string& sid) const {
    // Counted: graded submissions, and homework the student never submitted once grading
    // of that homework has started (counts as 0). A submission still waiting in the
    // grading queue is left out, so grading other students never lowers this one.
    int n = 0; double sum = 0;
    for (const Homework& h : homework) {
        if (h.course != course) continue;
        bool anyGraded = false, submitted = false; double g = -1;
        for (const Submission& s : submissions) {
            if (s.hw != h.id) continue;
            if (s.grade >= 0) anyGraded = true;
            if (s.sid == sid) { submitted = true; g = s.grade; }
        }
        if (submitted && g >= 0) { ++n; sum += g; }
        else if (!submitted && anyGraded) ++n;
    }
    return n ? sum / n : 0;
}

void TeachingSystem::computeAll() {
    ds::HashMap<double> vars(11);
    for (Score& s : scores) {
        int si = studentIndex(s.sid);
        s.attend = si >= 0 ? 100.0 * attendanceRate(s.course, si) : 0;
        s.hw = homeworkAverage(s.course, s.sid);
        vars.put("usual", s.usual); vars.put("exam", s.exam); vars.put("hw", s.hw); vars.put("attend", s.attend);
        s.total = formula.evaluate(vars);
    }
    for (Student& st : students) {   // credit-weighted GPA
        double pts = 0, cr = 0;
        for (const Score& s : scores) if (s.sid == st.id) { int c = courseIndex(s.course); double w = c >= 0 ? courses[c].credit : 0; pts += gradePoint(s.total) * w; cr += w; }
        st.gpa = cr ? pts / cr : 0;
    }
}

// ======================= notifications =======================

void TeachingSystem::postNotice(Notice n) { n.seq = ++noticeSeq_; if (!n.id) n.id = int(n.seq); notices_.push(n); }

TeachingSystem::DispatchReport TeachingSystem::dispatchAll(const std::string& dir) {
    DispatchReport rep;
    std::ofstream sms(dir + "/outbox_sms.txt", std::ios::app), mail(dir + "/outbox_email.txt", std::ios::app), app(dir + "/outbox_app.txt", std::ios::app);
    while (!notices_.empty()) {
        Notice n = notices_.pop(); ++rep.notices;
        std::string text = "【" + n.title + "】" + n.body;
        ds::Huffman hf; hf.build(text);
        // Recipients: (name, phone, email)
        ds::SeqList<std::string> names, phones, emails;
        auto addT = [&](const Teacher& t) { names.push_back(t.name); phones.push_back(t.phone); emails.push_back(t.email); };
        auto addS = [&](const Student& s) { names.push_back(s.name); phones.push_back(s.phone); emails.push_back(s.email); };
        if (n.target == AllPeople || n.target == AllTeachers) for (const Teacher& t : teachers) addT(t);
        if (n.target == AllPeople || n.target == AllStudents) for (const Student& s : students) addS(s);
        if (n.target == CourseMembers) {
            int c = courseIndex(n.course);
            if (c >= 0) { for (const std::string& tid : courses[c].teachers) { int t = teacherIndex(tid); if (t >= 0) addT(teachers[t]); }
                          for (int si : studentsInCourse(n.course)) addS(students[si]); }
        }
        const char* pr = n.priority >= 3 ? "紧急" : n.priority == 2 ? "重要" : "普通";
        for (int r = 0; r < names.size(); ++r) {
            if (n.channels & SMS) { sms << "[" << pr << "] to " << phones[r] << " (" << names[r] << "): " << text << "\n"; ++rep.sms; rep.rawBits += long(text.size()) * 8; rep.huffBits += hf.wpl(); }
            if (n.channels & Email) { mail << "To: " << names[r] << " <" << emails[r] << ">\nSubject: [" << pr << "] " << n.title << "\n\n" << n.body << "\n----\n"; ++rep.email; }
            if (n.channels & App) { app << "[" << pr << "] @" << names[r] << " " << text << "\n"; ++rep.app; }
        }
    }
    return rep;
}

// ======================= ordering =======================

ds::SeqList<int> TeachingSystem::sortStudents(StudentKey key, ds::SortAlgo algo, bool desc, int course, ds::SortStats& st) const {
    ds::SeqList<int> idx; ds::SeqList<double> val;
    for (int i = 0; i < students.size(); ++i) { idx.push_back(i); val.push_back(0); }
    for (int i = 0; i < students.size(); ++i) {
        const Student& s = students[i];
        switch (key) {
            case StudentKey::GPA: val[i] = s.gpa; break;
            case StudentKey::Violation: val[i] = s.violationSeverity(); break;
            case StudentKey::Honours: val[i] = s.honours(); break;
            case StudentKey::CourseScore: val[i] = -1; break;
            case StudentKey::Id: val[i] = 0; break;
        }
    }
    if (key == StudentKey::CourseScore) for (const Score& s : scores) if (s.course == course) { int i = studentIndex(s.sid); if (i >= 0) val[i] = s.total; }
    auto less = [&](int a, int b) {
        if (key == StudentKey::Id) return desc ? students[b].id < students[a].id : students[a].id < students[b].id;
        if (val[a] != val[b]) return desc ? val[a] > val[b] : val[a] < val[b];
        return students[a].id < students[b].id;     // tie-break keeps the order deterministic
    };
    st = ds::sortWith(algo, idx.data(), idx.size(), less);
    if (key == StudentKey::CourseScore) { ds::SeqList<int> f; for (int i : idx) if (val[i] >= 0) f.push_back(i); return f; }
    return idx;
}

ds::SeqList<int> TeachingSystem::sortTeachers(TeacherKey key, ds::SortAlgo algo, bool desc, ds::SortStats& st) const {
    ds::SeqList<int> idx; for (int i = 0; i < teachers.size(); ++i) idx.push_back(i);
    auto less = [&](int a, int b) {
        const Teacher &x = teachers[a], &y = teachers[b];
        if (key == TeacherKey::Id) return desc ? y.id < x.id : x.id < y.id;
        double u = key == TeacherKey::Evaluation ? x.evaluation() : x.courses.size(), v = key == TeacherKey::Evaluation ? y.evaluation() : y.courses.size();
        if (u != v) return desc ? u > v : u < v;
        return x.id < y.id;
    };
    st = ds::sortWith(algo, idx.data(), idx.size(), less);
    return idx;
}

// ======================= course graph =======================

// AOE net: vertex c = "course c may start", vertex n = "all courses done".
// Arc c -> d (weight = weeks of c) when c is a prerequisite of d; arc c -> end (weeks of c).
ds::Graph TeachingSystem::prerequisiteGraph() const {
    int n = courses.size();
    ds::Graph g(n + 1);
    for (int d = 0; d < n; ++d)
        for (int p : courses[d].prereq) { int c = courseIndex(p); if (c >= 0) g.addEdge(c, d, courses[c].weeks); }
    for (int c = 0; c < n; ++c) g.addEdge(c, n, courses[c].weeks);
    return g;
}

TeachingSystem::PlanData TeachingSystem::studyPlanData() const {
    PlanData p;
    ds::Graph g = prerequisiteGraph();
    int n = courses.size();                 // vertex n is the virtual end event
    ds::SeqList<int> order;
    if (!g.topoSort(order)) return p;
    for (int v : order) if (v < n) p.order.push_back(courses[v].id);
    ds::Graph::CriticalPath cp = g.criticalPath();
    for (int c = 0; c < n; ++c) { p.ve.push_back(cp.ve[c]); p.vl.push_back(cp.vl[c]); }
    for (int k = 0; k < cp.critU.size(); ++k) {
        p.critU.push_back(courses[cp.critU[k]].id);
        p.critV.push_back(cp.critV[k] == n ? -1 : courses[cp.critV[k]].id);
    }
    p.length = cp.length; p.ok = true;
    return p;
}

std::string TeachingSystem::studyPlan() const {
    PlanData p = studyPlanData();
    std::ostringstream o;
    if (!p.ok) return "先修关系存在回路 (cycle): 无法排出学习计划。\n";
    o << "拓扑排序 (one valid study order):\n  ";
    for (int id : p.order) o << courses[courseIndex(id)].name << "  ";
    o << "\n\n课程      最早开课周 ve   最迟开课周 vl   机动 slack\n";
    for (int c = 0; c < courses.size(); ++c) o << "  " << courses[c].name << "    " << p.ve[c] << "    " << p.vl[c] << "    " << (p.vl[c] - p.ve[c]) << (p.ve[c] == p.vl[c] ? "  ← 关键" : "") << "\n";
    o << "\n完成全部课程最少需要 " << p.length << " 周 (关键路径长度)。关键活动:\n";
    for (int k = 0; k < p.critU.size(); ++k)
        o << "  " << courses[courseIndex(p.critU[k])].name << " → " << (p.critV[k] < 0 ? std::string("结束") : courses[courseIndex(p.critV[k])].name) << "\n";
    return o.str();
}

}  // namespace core
