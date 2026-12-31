// CSV storage. One file per entity in the data directory. Commas and newlines inside
// text fields are escaped as \c and \n so every line is one record.
#include <fstream>
#include <string>

#include "core/TeachingSystem.h"

namespace core {

namespace {
std::string esc(const std::string& s) {
    std::string o;
    for (char c : s) { if (c == ',') o += "\\c"; else if (c == '\n') o += "\\n"; else if (c == '\\') o += "\\\\"; else o += c; }
    return o;
}
std::string unesc(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) { char n = s[++i]; o += n == 'c' ? ',' : n == 'n' ? '\n' : n; }
        else o += s[i];
    }
    return o;
}
ds::SeqList<std::string> split(const std::string& line, char sep = ',') {
    ds::SeqList<std::string> f; std::string cur;
    for (char c : line) { if (c == sep) { f.push_back(unesc(cur)); cur.clear(); } else cur += c; }
    f.push_back(unesc(cur));
    return f;
}
std::string joinInts(const ds::SeqList<int>& v) { std::string s; for (int i = 0; i < v.size(); ++i) { if (i) s += ';'; s += std::to_string(v[i]); } return s; }
std::string joinStr(const ds::SeqList<std::string>& v) { std::string s; for (int i = 0; i < v.size(); ++i) { if (i) s += ';'; s += v[i]; } return s; }
template <class F> bool readLines(const std::string& path, F f) {
    std::ifstream in(path); if (!in) return false;
    std::string line; std::getline(in, line);   // header
    while (std::getline(in, line)) if (!line.empty()) f(split(line));
    return true;
}
}  // namespace

void TeachingSystem::save(const std::string& dir) const {
    { std::ofstream o(dir + "/courses.csv"); o << "id,code,name,credit,weeks,sessions,prereq,teachers\n";
      for (const Course& c : courses) o << c.id << ',' << esc(c.code) << ',' << esc(c.name) << ',' << c.credit << ',' << c.weeks << ',' << c.sessions << ',' << joinInts(c.prereq) << ',' << joinStr(c.teachers) << '\n'; }
    { std::ofstream o(dir + "/teachers.csv"); o << "id,name,title,phone,email,courses,evalSum,evalCount\n";
      for (const Teacher& t : teachers) o << esc(t.id) << ',' << esc(t.name) << ',' << esc(t.title) << ',' << esc(t.phone) << ',' << esc(t.email) << ',' << joinInts(t.courses) << ',' << t.evalSum << ',' << t.evalCount << '\n'; }
    { std::ofstream o(dir + "/students.csv"); o << "id,name,major,class,phone,email\n";
      for (const Student& s : students) o << esc(s.id) << ',' << esc(s.name) << ',' << esc(s.major) << ',' << esc(s.cls) << ',' << esc(s.phone) << ',' << esc(s.email) << '\n'; }
    { std::ofstream o(dir + "/records.csv"); o << "sid,type,title,date,level\n";
      for (const Student& s : students) s.records.forEach([&](const Record& r) { o << esc(s.id) << ',' << int(r.type) << ',' << esc(r.title) << ',' << esc(r.date) << ',' << r.level << '\n'; }); }
    { std::ofstream o(dir + "/scores.csv"); o << "sid,tid,course,usual,exam\n";
      for (const Score& s : scores) o << esc(s.sid) << ',' << esc(s.tid) << ',' << s.course << ',' << s.usual << ',' << s.exam << '\n'; }
    { std::ofstream o(dir + "/attendance.csv"); o << "course,sid,session,status\n";   // only the nonzero triples
      for (int c = 0; c < courses.size(); ++c) for (const auto& t : attendance[c].triples()) o << courses[c].id << ',' << esc(students[t.i - 1].id) << ',' << t.j << ',' << t.e << '\n'; }
    { std::ofstream o(dir + "/homework.csv"); o << "id,course,tid,title,due\n";
      for (const Homework& h : homework) o << h.id << ',' << h.course << ',' << esc(h.tid) << ',' << esc(h.title) << ',' << esc(h.due) << '\n'; }
    { std::ofstream o(dir + "/submissions.csv"); o << "hw,sid,content,grade,comment\n";
      for (const Submission& s : submissions) o << s.hw << ',' << esc(s.sid) << ',' << esc(s.content) << ',' << s.grade << ',' << esc(s.comment) << '\n'; }
    { std::ofstream o(dir + "/questions.csv"); o << "id,course,sid,text,tid,answer\n";
      for (const Question& q : questions) o << q.id << ',' << q.course << ',' << esc(q.sid) << ',' << esc(q.text) << ',' << esc(q.tid) << ',' << esc(q.answer) << '\n'; }
    { std::ofstream o(dir + "/formula.txt"); o << formula.text() << '\n'; }
}

bool TeachingSystem::load(const std::string& dir) {
    courses.clear(); teachers.clear(); students.clear(); scores.clear(); homework.clear(); submissions.clear(); questions.clear(); attendance.clear();
    bool ok = readLines(dir + "/courses.csv", [&](const ds::SeqList<std::string>& f) {
        Course c; c.id = std::stoi(f[0]); c.code = f[1]; c.name = f[2]; c.credit = std::stod(f[3]); c.weeks = std::stoi(f[4]); c.sessions = std::stoi(f[5]);
        for (const std::string& p : split(f[6], ';')) if (!p.empty()) c.prereq.push_back(std::stoi(p));
        for (const std::string& t : split(f[7], ';')) if (!t.empty()) c.teachers.push_back(t);
        courses.push_back(c);
    });
    resetQueues();
    if (!ok) return false;
    readLines(dir + "/teachers.csv", [&](const ds::SeqList<std::string>& f) {
        Teacher t; t.id = f[0]; t.name = f[1]; t.title = f[2]; t.phone = f[3]; t.email = f[4];
        for (const std::string& c : split(f[5], ';')) if (!c.empty()) t.courses.push_back(std::stoi(c));
        t.evalSum = std::stod(f[6]); t.evalCount = std::stoi(f[7]);
        teachers.push_back(t);
    });
    readLines(dir + "/students.csv", [&](const ds::SeqList<std::string>& f) {
        Student s; s.id = f[0]; s.name = f[1]; s.major = f[2]; s.cls = f[3]; s.phone = f[4]; s.email = f[5];
        students.push_back(s);
    });
    rebuildIndexes();
    readLines(dir + "/records.csv", [&](const ds::SeqList<std::string>& f) {
        int i = studentIndex(f[0]); if (i < 0) return;
        students[i].records.push_back(Record{RecordType(std::stoi(f[1])), f[2], f[3], std::stoi(f[4])});
    });
    readLines(dir + "/scores.csv", [&](const ds::SeqList<std::string>& f) {
        Score s; s.sid = f[0]; s.tid = f[1]; s.course = std::stoi(f[2]); s.usual = std::stod(f[3]); s.exam = std::stod(f[4]);
        scores.push_back(s);
    });
    readLines(dir + "/attendance.csv", [&](const ds::SeqList<std::string>& f) {
        int i = studentIndex(f[1]); if (i >= 0 && courseIndex(std::stoi(f[0])) >= 0) markAttendance(std::stoi(f[0]), std::stoi(f[2]), i, std::stoi(f[3]));
    });
    readLines(dir + "/homework.csv", [&](const ds::SeqList<std::string>& f) {
        Homework h; h.id = std::stoi(f[0]); h.course = std::stoi(f[1]); h.tid = f[2]; h.title = f[3]; h.due = f[4]; homework.push_back(h);
    });
    readLines(dir + "/submissions.csv", [&](const ds::SeqList<std::string>& f) {
        Submission s; s.hw = std::stoi(f[0]); s.sid = f[1]; s.content = f[2]; s.grade = std::stod(f[3]); s.comment = f[4];
        submissions.push_back(s);
        int h = homework.indexOf([&](const Homework& x) { return x.id == s.hw; });
        int c = h >= 0 ? courseIndex(homework[h].course) : -1;
        if (s.grade < 0 && c >= 0) gradingQueues_[c].enqueue(submissions.size() - 1);
    });
    readLines(dir + "/questions.csv", [&](const ds::SeqList<std::string>& f) {
        Question q; q.id = std::stoi(f[0]); q.course = std::stoi(f[1]); q.sid = f[2]; q.text = f[3]; q.tid = f[4]; q.answer = f[5];
        questions.push_back(q);
        int c = courseIndex(q.course);
        if (q.answer.empty() && c >= 0) qaQueues_[c].enqueue(questions.size() - 1);
    });
    std::ifstream fin(dir + "/formula.txt"); std::string f;
    if (fin && std::getline(fin, f) && !f.empty()) formula.parse(f);
    computeAll();
    return true;
}

}  // namespace core
