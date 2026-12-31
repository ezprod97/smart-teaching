// Domain model of the 智慧教学管理软件系统.
#pragma once
#include <string>
#include "ds/LinkedList.h"
#include "ds/SeqList.h"

namespace core {

// 获奖 / 竞赛 / 学术交流 / 不良记录. level: award 1 (class) .. 5 (national);
// violation severity 1 警告, 2 严重警告, 3 记过, 4 留校察看, 5 开除学籍.
enum class RecordType { Award = 0, Competition = 1, Exchange = 2, Violation = 3 };
inline const char* recordName(RecordType t) {
    switch (t) { case RecordType::Award: return "获奖"; case RecordType::Competition: return "竞赛";
                 case RecordType::Exchange: return "学术交流"; case RecordType::Violation: return "不良记录"; }
    return "?";
}
struct Record { RecordType type = RecordType::Award; std::string title, date; int level = 1; };

struct Student {
    std::string id, name, major, cls, phone, email;
    ds::LinkedList<Record> records;     // 单链表: records are added and removed often, never indexed
    double gpa = 0;                     // computed from scores
    int violationSeverity() const { int s = 0; records.forEach([&](const Record& r) { if (r.type == RecordType::Violation) s += r.level; }); return s; }
    int honours() const { int s = 0; records.forEach([&](const Record& r) { if (r.type != RecordType::Violation) s += r.level; }); return s; }
};

struct Teacher {
    std::string id, name, title, phone, email;
    ds::SeqList<int> courses;           // course ids
    double evalSum = 0; int evalCount = 0;   // 授课效果评价 from students, 1..5
    double evaluation() const { return evalCount ? evalSum / evalCount : 0; }
};

struct Course {
    int id = 0;
    std::string code, name;
    double credit = 0;
    int weeks = 16, sessions = 16;
    ds::SeqList<int> prereq;            // prerequisite course ids (edges of the AOV net)
    ds::SeqList<std::string> teachers;  // >= 3 teachers per course
};

// One student's result in one course (a "section" = course + teacher).
struct Score {
    std::string sid, tid;
    int course = 0;
    double usual = 0, exam = 0;          // 平时成绩, 期末成绩 (entered)
    double hw = 0, attend = 100;         // computed from homework and attendance
    double total = 0;                    // computed by the grade formula
};

struct Homework { int id = 0, course = 0; std::string tid, title, due; };
struct Submission { int hw = 0; std::string sid, content; double grade = -1; std::string comment; };
struct Question { int id = 0, course = 0; std::string sid, text, tid, answer; };

// Attendance status stored in the sparse matrix (0 = present is NOT stored).
enum Attend { Late = 1, Leave = 2, Absent = 3 };

// 通知: priority 1 normal .. 3 urgent; channels bitmask; target group.
enum Channel { SMS = 1, Email = 2, App = 4 };
enum Target { AllPeople = 0, AllTeachers = 1, AllStudents = 2, CourseMembers = 3 };
struct Notice {
    int id = 0, priority = 1, channels = App, target = AllPeople, course = -1;
    long seq = 0;                        // FIFO order among equal priorities
    std::string title, body;
};

inline double gradePoint(double s) {     // 上海大学 4.0 scale
    static const double lo[] = {90, 85, 82, 78, 75, 72, 68, 66, 64, 60};
    static const double gp[] = {4.0, 3.7, 3.3, 3.0, 2.7, 2.3, 2.0, 1.7, 1.5, 1.0};
    for (int k = 0; k < 10; ++k)
        if (s >= lo[k]) return gp[k];
    return 0;
}

}  // namespace core
