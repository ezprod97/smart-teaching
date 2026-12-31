// Sample data so the system meets the brief out of the box:
// 6 courses, 3 teachers per course (18 teachers), 80 students by default (>= 70).
// Deterministic: the same seed always gives the same data.
#include <cmath>
#include <random>
#include <string>

#include "core/TeachingSystem.h"

namespace core {

namespace {
const char* SURNAMES[] = {"张", "王", "李", "赵", "刘", "陈", "杨", "黄", "周", "吴", "徐", "孙", "马", "朱", "胡", "郭", "何", "林", "罗", "高"};
const char* GIVEN[] = {"伟", "芳", "娜", "敏", "静", "磊", "洋", "勇", "艳", "杰", "军", "涛", "明", "超", "霞", "平", "刚", "桂英", "晨", "宇", "浩然", "子涵", "欣怡", "思远", "一鸣", "雨桐"};
const char* MAJORS[] = {"通信工程", "电子信息工程", "计算机科学与技术"};
const char* CLASS_PREFIX[] = {"通信", "电信", "计科"};
const char* TITLES[] = {"教授", "副教授", "讲师"};
const char* AWARDS[] = {"校级奖学金", "优秀学生干部", "三好学生", "国家励志奖学金"};
const char* COMPETITIONS[] = {"全国大学生数学建模竞赛", "蓝桥杯程序设计大赛", "电子设计竞赛", "ACM-ICPC 区域赛"};
const char* EXCHANGES[] = {"IEEE 学术会议报告", "暑期海外交流项目", "校际学术论坛"};
const char* VIOLATIONS[] = {"无故旷课累计", "考试违纪", "宿舍违规电器", "作业抄袭"};
template <class T, int N> int len(T (&)[N]) { return N; }
}  // namespace

void TeachingSystem::generate(unsigned seed, int studentCount) {
    if (studentCount < 70) studentCount = 70;
    if (studentCount > 1000) studentCount = 1000;
    std::mt19937 rng(seed);
    auto uni = [&](int lo, int hi) { return std::uniform_int_distribution<int>(lo, hi)(rng); };
    auto chance = [&](double p) { return std::uniform_real_distribution<double>(0, 1)(rng) < p; };
    auto clamp = [](double x, double lo, double hi) { return x < lo ? lo : x > hi ? hi : x; };

    courses.clear(); teachers.clear(); students.clear(); scores.clear(); homework.clear(); submissions.clear(); questions.clear(); attendance.clear();

    struct C { const char* code; const char* name; double credit; int weeks; int pre[2]; };
    const C cs[] = {
        {"PRG101", "程序设计基础", 4, 12, {-1, -1}},
        {"MAT101", "高等数学", 5, 16, {-1, -1}},
        {"DS201", "数据结构与算法基础", 4, 16, {0, 1}},
        {"CIR201", "电路原理", 4, 14, {1, -1}},
        {"ENG101", "大学英语", 3, 16, {-1, -1}},
        {"SIG301", "信号与系统", 4, 12, {1, 3}},
    };
    for (int i = 0; i < 6; ++i) {
        Course c; c.id = i; c.code = cs[i].code; c.name = cs[i].name; c.credit = cs[i].credit; c.weeks = cs[i].weeks; c.sessions = 16;
        for (int p : cs[i].pre) if (p >= 0) c.prereq.push_back(p);
        courses.push_back(c);
    }
    resetQueues();
    // 3 teachers per course.
    for (int c = 0; c < courses.size(); ++c)
        for (int k = 0; k < 3; ++k) {
            Teacher t; int n = teachers.size() + 1;
            t.id = std::string("T") + (n < 10 ? "00" : "0") + std::to_string(n);
            t.name = std::string(SURNAMES[uni(0, len(SURNAMES) - 1)]) + GIVEN[uni(0, len(GIVEN) - 1)] + "老师";
            t.title = TITLES[k];
            t.phone = "1390000" + std::to_string(1000 + n);
            t.email = t.id + "@shu.edu.cn";
            t.courses.push_back(courses[c].id);
            courses[c].teachers.push_back(t.id);
            teachers.push_back(t);
        }
    // Students. Two students share the name 张伟 on purpose (exact name search returns both).
    double ability[1000];
    for (int i = 0; i < studentCount; ++i) {
        Student s; int m = i % 3;
        s.id = "251" + std::to_string(20000 + i + 1);
        s.name = (i == 4 || i == 41) ? std::string("张伟") : std::string(SURNAMES[uni(0, len(SURNAMES) - 1)]) + GIVEN[uni(0, len(GIVEN) - 1)];
        s.major = MAJORS[m];
        s.cls = std::string(CLASS_PREFIX[m]) + "250" + std::to_string(1 + (i / 3) % 3);
        s.phone = "1380000" + std::to_string(2000 + i);
        s.email = s.id + "@shu.edu.cn";
        ability[i] = std::normal_distribution<double>(0, 1)(rng);
        if (chance(0.25)) s.records.push_back(Record{RecordType::Award, AWARDS[uni(0, len(AWARDS) - 1)], "2025-" + std::to_string(uni(10, 12)) + "-15", uni(1, 4)});
        if (chance(0.20)) s.records.push_back(Record{RecordType::Competition, COMPETITIONS[uni(0, len(COMPETITIONS) - 1)], "2025-11-" + std::to_string(uni(10, 28)), uni(2, 5)});
        if (chance(0.10)) s.records.push_back(Record{RecordType::Exchange, EXCHANGES[uni(0, len(EXCHANGES) - 1)], "2025-12-0" + std::to_string(uni(1, 9)), uni(1, 3)});
        if (chance(0.12)) s.records.push_back(Record{RecordType::Violation, VIOLATIONS[uni(0, len(VIOLATIONS) - 1)], "2025-11-" + std::to_string(uni(10, 28)), ability[i] < -1 ? uni(2, 4) : uni(1, 2)});
        students.push_back(s);
    }
    rebuildIndexes();

    // Enrolment: every student takes every course, sections assigned round-robin.
    for (int i = 0; i < students.size(); ++i)
        for (int c = 0; c < courses.size(); ++c) {
            Score sc; sc.sid = students[i].id; sc.course = courses[c].id; sc.tid = courses[c].teachers[i % 3];
            double base = 76 + 9 * ability[i];
            sc.usual = clamp(base + std::normal_distribution<double>(4, 6)(rng), 40, 100);
            sc.exam = clamp(base + std::normal_distribution<double>(0, 10)(rng), 20, 100);
            sc.usual = int(sc.usual * 2) / 2.0; sc.exam = int(sc.exam);
            scores.push_back(sc);
            // Attendance: absences are rare, so the matrix is sparse.
            for (int ses = 1; ses <= courses[c].sessions; ++ses) {
                double pAbs = ability[i] < -1 ? 0.10 : 0.025;
                if (chance(pAbs)) markAttendance(courses[c].id, ses, i, Absent);
                else if (chance(0.03)) markAttendance(courses[c].id, ses, i, Late);
                else if (chance(0.015)) markAttendance(courses[c].id, ses, i, Leave);
            }
            // Course evaluation of the student's teacher (1..5 stars).
            int t = teacherIndex(sc.tid);
            evaluateTeacher(t, clamp(std::round(3.9 + 0.35 * (t % 3) + std::normal_distribution<double>(0, 0.7)(rng)), 1, 5));
        }
    // Homework: 3 per course, graded straight away. The 3rd homework of 数据结构 is submitted last
    // and left ungraded, so it waits in the grading queue (FIFO) for the teacher.
    auto makeHomework = [&](int c, int k, bool grade) {
        int hw = assignHomework(courses[c].id, courses[c].teachers[0], courses[c].name + " 第" + std::to_string(k) + "次作业", "2025-" + std::to_string(9 + k) + "-20");
        for (int i = 0; i < students.size(); ++i) {
            if (!chance(ability[i] < -1 ? 0.75 : 0.95)) continue;   // some students miss homework
            submitHomework(hw, students[i].id, "作业提交内容");
            if (grade) gradeNext(courses[c].id, clamp(int(80 + 8 * ability[i] + std::normal_distribution<double>(0, 6)(rng)), 30, 100), "已批改");
        }
    };
    for (int c = 0; c < courses.size(); ++c)
        for (int k = 1; k <= 3; ++k) if (!(c == 2 && k == 3)) makeHomework(c, k, true);
    makeHomework(2, 3, false);
    askQuestion(2, students[3].id, "快速排序为什么在有序序列上最慢？");
    askQuestion(2, students[10].id, "AVL 树 LR 型调整要旋转几次？");
    askQuestion(1, students[20].id, "泰勒展开的余项怎么估计？");
    computeAll();
}

}  // namespace core
