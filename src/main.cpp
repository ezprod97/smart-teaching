// 智慧教学管理软件系统: command-line interface.
//   smart_teaching                 interactive menu (data in ./data, generated on first run)
//   smart_teaching --demo          run every feature once, non-interactive (for 验收 / CI)
//   smart_teaching --bench         performance report: sorts and searches (性能指标)
//   smart_teaching --reset         regenerate the sample data
//   smart_teaching --serve [--port N]   web GUI back end on http://localhost:8088 (pages from web/dist)
//   smart_teaching --data DIR      use another data directory
#include <chrono>
#include <cstdio>
#include <iostream>
#include <string>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

#include "Benchmark.h"
#include "core/TeachingSystem.h"
#include "ds/Search.h"
#include "server/Api.h"

using namespace core;

namespace {

std::string dataDir = "data";

// ---------------- input helpers ----------------
std::string readLine(const std::string& prompt) {
    std::cout << prompt; std::cout.flush();
    std::string s; if (!std::getline(std::cin, s)) { std::cout << "\n"; std::exit(0); }
    return s;
}
int readInt(const std::string& prompt, int lo, int hi) {
    for (;;) {
        std::string s = readLine(prompt);
        try { size_t k; int v = std::stoi(s, &k); if (k == s.size() && v >= lo && v <= hi) return v; } catch (...) {}
        std::cout << "  请输入 " << lo << " ~ " << hi << " 之间的整数。\n";
    }
}
double readDouble(const std::string& prompt, double lo, double hi) {
    for (;;) {
        std::string s = readLine(prompt);
        try { size_t k; double v = std::stod(s, &k); if (k == s.size() && v >= lo && v <= hi) return v; } catch (...) {}
        std::cout << "  请输入 " << lo << " ~ " << hi << " 之间的数。\n";
    }
}
void pause() { readLine("\n(按回车继续 Enter to continue)"); }
void title(const std::string& t) { std::cout << "\n==================== " << t << " ====================\n"; }

int pickCourse(TeachingSystem& sys) {
    for (int i = 0; i < sys.courses.size(); ++i) std::printf("  %d. %s %s\n", sys.courses[i].id, sys.courses[i].code.c_str(), sys.courses[i].name.c_str());
    int id = readInt("课程编号 Course id: ", 0, 1000000);
    if (sys.courseIndex(id) < 0) { std::cout << "  没有这门课程。\n"; return -1; }
    return id;
}
int pickStudent(TeachingSystem& sys) {
    std::string id = readLine("学号 Student id: ");
    int i = sys.studentIndex(id);
    if (i < 0) std::cout << "  找不到学号 " << id << "\n";
    return i;
}
ds::SortAlgo pickAlgo() {
    for (int a = 0; a < 6; ++a) std::printf("  %d. %s\n", a + 1, ds::sortName(ds::SortAlgo(a)));
    return ds::SortAlgo(readInt("排序算法 Algorithm: ", 1, 6) - 1);
}
void printStats(ds::SortAlgo a, const ds::SortStats& st, double ms) {
    std::printf("  [%s] 比较 %lld 次, 移动 %lld 次, %.3f ms, %s\n", ds::sortName(a), st.comparisons, st.moves, ms, ds::isStable(a) ? "稳定" : "不稳定");
}

// ---------------- menus ----------------
void menuStudents(TeachingSystem& sys) {
    for (;;) {
        title("学生管理 Students");
        std::cout << "1. 列出全部学生  2. 查看学生详情  3. 新增学生  4. 添加获奖/竞赛/交流/不良记录  5. 删除一条记录  0. 返回\n";
        int c = readInt("> ", 0, 5);
        if (c == 0) return;
        if (c == 1) {
            // AVL inorder traversal = students in ascending id order, no sorting needed.
            sys.studentTree().inorder([&](const std::string&, int i) {
                const Student& s = sys.students[i];
                std::printf("  %s  %-10s %-14s GPA %.2f\n", s.id.c_str(), s.name.c_str(), s.cls.c_str(), s.gpa);
            });
            std::cout << "  共 " << sys.students.size() << " 名学生 (AVL 树高 " << sys.studentTree().height() << ")\n";
        } else if (c == 2) {
            int i = pickStudent(sys); if (i >= 0) std::cout << sys.studentDetail(i);
        } else if (c == 3) {
            Student s; s.id = readLine("学号: ");
            if (s.id.empty() || sys.studentIndex(s.id) >= 0) { std::cout << "  学号为空或已存在。\n"; continue; }
            s.name = readLine("姓名: "); s.major = readLine("专业: "); s.cls = readLine("班级: "); s.phone = readLine("手机: "); s.email = readLine("邮箱: ");
            std::cout << (sys.addStudent(s) >= 0 ? "  已添加。\n" : "  学号为空或已存在。\n");
        } else if (c == 4) {
            int i = pickStudent(sys); if (i < 0) continue;
            Record r; std::cout << "  0 获奖  1 竞赛  2 学术交流  3 不良记录\n";
            r.type = RecordType(readInt("类型: ", 0, 3)); r.title = readLine("名称: "); r.date = readLine("日期 (YYYY-MM-DD): ");
            r.level = readInt(r.type == RecordType::Violation ? "严重程度 1 警告..5 开除: " : "级别 1 班级..5 国家: ", 1, 5);
            sys.addRecord(i, r); std::cout << "  已记录。\n";
        } else if (c == 5) {
            int i = pickStudent(sys); if (i < 0) continue;
            std::string t = readLine("要删除的记录名称: ");
            int n = sys.removeRecord(i, t);
            std::cout << "  删除 " << n << " 条。\n";
        }
        pause();
    }
}

void menuTeachers(TeachingSystem& sys) {
    for (;;) {
        title("教师管理 Teachers");
        std::cout << "1. 列出教师  2. 查看教师详情 (工号, 折半查找)  3. 学生评教  0. 返回\n";
        int c = readInt("> ", 0, 3);
        if (c == 0) return;
        if (c == 1) for (const Teacher& t : sys.teachers) std::printf("  %s  %-12s %-6s 评价 %.2f\n", t.id.c_str(), t.name.c_str(), t.title.c_str(), t.evaluation());
        else if (c == 2) { int t = sys.teacherIndex(readLine("工号: ")); if (t < 0) std::cout << "  找不到。\n"; else std::cout << sys.teacherDetail(t); }
        else if (c == 3) { int t = sys.teacherIndex(readLine("工号: ")); if (t < 0) { std::cout << "  找不到。\n"; continue; } sys.evaluateTeacher(t, readInt("评分 1..5: ", 1, 5)); std::cout << "  当前评价 " << sys.teachers[t].evaluation() << "\n"; }
        pause();
    }
}

void menuCourses(TeachingSystem& sys) {
    for (;;) {
        title("课程与学习计划 Courses");
        std::cout << "1. 课程详情  2. 学习计划 (拓扑排序 + 关键路径)  3. 后续课程 (BFS)  0. 返回\n";
        int c = readInt("> ", 0, 3);
        if (c == 0) return;
        if (c == 1) { int id = pickCourse(sys); if (id >= 0) std::cout << sys.courseDetail(sys.courseIndex(id)); }
        else if (c == 2) std::cout << sys.studyPlan();
        else if (c == 3) {
            int id = pickCourse(sys); if (id < 0) continue;
            ds::Graph g = sys.prerequisiteGraph();
            std::cout << "  学完 " << sys.courses[sys.courseIndex(id)].name << " 之后可以继续学习: ";
            for (int v : g.bfs(sys.courseIndex(id))) if (v != sys.courseIndex(id) && v < sys.courses.size()) std::cout << sys.courses[v].name << "  ";
            std::cout << "\n";
        }
        pause();
    }
}

void menuAttendance(TeachingSystem& sys) {
    for (;;) {
        title("考勤 Attendance (稀疏矩阵)");
        std::cout << "1. 记录考勤  2. 学生考勤情况 (按行, rpos)  3. 某次课缺勤名单 (快速转置)  4. 矩阵统计  0. 返回\n";
        int c = readInt("> ", 0, 4);
        if (c == 0) return;
        int id = pickCourse(sys); if (id < 0) continue;
        int ci = sys.courseIndex(id);
        if (c == 1) {
            int i = pickStudent(sys); if (i < 0) continue;
            int ses = readInt("第几次课 Session: ", 1, sys.courses[ci].sessions);
            int st = readInt("0 出勤  1 迟到  2 请假  3 缺勤: ", 0, 3);
            sys.markAttendance(id, ses, i, st); sys.computeAll(); std::cout << "  已记录。\n";
        } else if (c == 2) {
            int i = pickStudent(sys); if (i < 0) continue;
            const char* nm[] = {"出勤", "迟到", "请假", "缺勤"};
            sys.attendance[ci].forRow(i + 1, [&](int ses, int e) { std::cout << "  第 " << ses << " 次课: " << nm[e] << "\n"; });
            std::printf("  出勤率 %.1f%%\n", 100 * sys.attendanceRate(id, i));
        } else if (c == 3) {
            int ses = readInt("第几次课 Session: ", 1, sys.courses[ci].sessions);
            ds::SeqList<int> a = sys.absenteesOfSession(id, ses);
            for (int i : a) std::cout << "  " << sys.students[i].id << " " << sys.students[i].name << "\n";
            std::cout << "  缺勤 " << a.size() << " 人\n";
        } else {
            const auto& m = sys.attendance[ci];
            long full = long(m.rows()) * m.cols();
            std::printf("  %d x %d 矩阵, 非零元 tu = %d (%.1f%%). 三元组存储 %d 个单元, 普通二维数组需 %ld 个。\n",
                        m.rows(), m.cols(), m.nonzeros(), 100.0 * m.nonzeros() / full, 3 * m.nonzeros(), full);
        }
        pause();
    }
}

void menuHomework(TeachingSystem& sys) {
    for (;;) {
        title("作业与答疑 Homework & Q&A");
        std::cout << "1. 布置作业  2. 提交作业  3. 批改下一份 (队列)  4. 提问  5. 回答下一个问题 (队列)  6. 查看作业列表  0. 返回\n";
        int c = readInt("> ", 0, 6);
        if (c == 0) return;
        if (c == 1) { int id = pickCourse(sys); if (id < 0) continue; std::string tid = readLine("教师工号: "); int h = sys.assignHomework(id, tid, readLine("作业标题: "), readLine("截止日期: ")); std::cout << "  作业编号 " << h << "\n"; }
        else if (c == 2) { int hw = readInt("作业编号: ", 1, 1000000); int i = pickStudent(sys); if (i < 0) continue; sys.submitHomework(hw, sys.students[i].id, readLine("提交内容: ")); std::cout << "  已提交, 待批改 " << sys.pendingGrading() << " 份\n"; }
        else if (c == 3) {
            int id = pickCourse(sys); if (id < 0) continue;
            const Submission* s = sys.nextToGrade(id);
            if (!s) { std::cout << "  没有待批改的作业。\n"; continue; }
            int i = sys.studentIndex(s->sid);
            std::cout << "  作业 " << s->hw << "  学生 " << s->sid << " " << (i >= 0 ? sys.students[i].name : "") << "\n  内容: " << s->content << "\n";
            double g = readDouble("  分数 0..100: ", 0, 100); sys.gradeNext(id, g, readLine("  评语: ")); sys.computeAll();
            std::cout << "  本课程剩余待批改 " << sys.pendingGrading(id) << " 份\n";
        } else if (c == 4) { int id = pickCourse(sys); if (id < 0) continue; int i = pickStudent(sys); if (i < 0) continue; sys.askQuestion(id, sys.students[i].id, readLine("问题: ")); std::cout << "  待答疑 " << sys.pendingQuestions() << " 个\n"; }
        else if (c == 5) {
            int id = pickCourse(sys); if (id < 0) continue;
            const Question* q = sys.nextQuestion(id);
            if (!q) { std::cout << "  没有待回答的问题。\n"; continue; }
            std::cout << "  [" << sys.courses[sys.courseIndex(q->course)].name << "] " << q->sid << ": " << q->text << "\n";
            std::string tid = readLine("  教师工号: "); sys.answerNext(id, tid, readLine("  回答: "));
        } else for (const Homework& h : sys.homework) std::printf("  #%d %s (%s, 截止 %s)\n", h.id, h.title.c_str(), h.tid.c_str(), h.due.c_str());
        pause();
    }
}

void menuGrades(TeachingSystem& sys) {
    for (;;) {
        title("成绩管理 Grades");
        std::cout << "1. 录入/修改成绩  2. 撤销上一次修改 (栈)  3. 查看总评公式  4. 修改总评公式  0. 返回\n";
        int c = readInt("> ", 0, 4);
        if (c == 0) return;
        if (c == 1) {
            int i = pickStudent(sys); if (i < 0) continue; int id = pickCourse(sys); if (id < 0) continue;
            double u = readDouble("平时成绩 0..100: ", 0, 100), e = readDouble("期末成绩 0..100: ", 0, 100);
            if (sys.setScore(sys.students[i].id, id, u, e)) std::printf("  已保存。新 GPA %.2f (可撤销 %d 步)\n", sys.students[i].gpa, sys.undoDepth());
            else std::cout << "  该学生没有选这门课。\n";
        } else if (c == 2) std::cout << (sys.undo() ? "  已撤销。\n" : "  没有可撤销的操作。\n");
        else if (c == 3) std::cout << "  中缀: " << sys.formula.text() << "\n  后缀: " << sys.formula.toPostfix() << "\n";
        else {
            std::string f = readLine("新公式 (变量 usual exam hw attend): ");
            try { sys.setFormula(f); std::cout << "  后缀: " << sys.formula.toPostfix() << "\n"; } catch (const std::exception& ex) { std::cout << "  公式错误: " << ex.what() << "\n"; }
        }
        pause();
    }
}

void menuNotices(TeachingSystem& sys) {
    for (;;) {
        title("通知 Notifications");
        std::cout << "1. 发布通知 (进入优先队列)  2. 发送全部 (短信/邮件/App)  0. 返回\n";
        int c = readInt("> ", 0, 2);
        if (c == 0) return;
        if (c == 1) {
            Notice n; n.title = readLine("标题: "); n.body = readLine("内容: ");
            n.priority = readInt("优先级 1 普通 2 重要 3 紧急: ", 1, 3);
            n.target = readInt("对象 0 全体 1 教师 2 学生 3 某课程: ", 0, 3);
            if (n.target == CourseMembers) n.course = pickCourse(sys);
            n.channels = (readInt("短信? 1/0: ", 0, 1) ? SMS : 0) | (readInt("邮件? 1/0: ", 0, 1) ? Email : 0) | (readInt("App? 1/0: ", 0, 1) ? App : 0);
            sys.postNotice(n); std::cout << "  排队中 " << sys.queuedNotices() << " 条\n";
        } else {
            TeachingSystem::DispatchReport r = sys.dispatchAll(dataDir);
            std::printf("  发送通知 %d 条: 短信 %d, 邮件 %d, App %d (写入 %s/outbox_*.txt)\n", r.notices, r.sms, r.email, r.app, dataDir.c_str());
            if (r.sms) std::printf("  短信哈夫曼编码: %ld bit → %ld bit, 压缩到 %.1f%%\n", r.rawBits, r.huffBits, 100.0 * r.huffBits / r.rawBits);
        }
        pause();
    }
}

void printHits(TeachingSystem& sys, const ds::SeqList<SearchHit>& hits) {
    if (hits.empty()) { std::cout << "  没有找到。\n"; return; }
    const char* kinds[] = {"学生", "教师", "课程"};
    for (const SearchHit& h : hits) {
        std::string who = h.kind == 0 ? sys.students[h.index].id + " " + sys.students[h.index].name
                        : h.kind == 1 ? sys.teachers[h.index].id + " " + sys.teachers[h.index].name : sys.courses[h.index].name;
        std::printf("  [%s] %-24s 匹配 %s (编辑距离 %d)\n", kinds[h.kind], who.c_str(), h.field.c_str(), h.distance);
    }
}

void menuSearch(TeachingSystem& sys) {
    for (;;) {
        title("查询 Search");
        std::cout << "1. 学号精确查找 (AVL)  2. 姓名精确查找 (哈希表)  3. 工号精确查找 (折半)  4. 模糊查找  0. 返回\n";
        int c = readInt("> ", 0, 4);
        if (c == 0) return;
        if (c == 1) { std::string id = readLine("学号: "); int cmp = 0; int* p = sys.studentTree().find(id, &cmp);
                      if (p) std::cout << sys.studentDetail(*p) << "  (比较 " << cmp << " 次)\n"; else std::cout << "  找不到 (比较 " << cmp << " 次)\n"; }
        else if (c == 2) { ds::SeqList<int> r = sys.studentsByName(readLine("姓名: ")); if (r.empty()) std::cout << "  找不到。\n"; for (int i : r) std::cout << sys.studentDetail(i) << "\n"; }
        else if (c == 3) { int t = sys.teacherIndex(readLine("工号: ")); if (t < 0) std::cout << "  找不到。\n"; else std::cout << sys.teacherDetail(t); }
        else {
            ds::SeqList<SearchHit> hits = sys.fuzzySearch(readLine("关键词 (姓名/学号/专业/班级/教师/课程): "));
            printHits(sys, hits);
            if (!hits.empty()) {
                int k = readInt("查看第几条详情 (0 跳过): ", 0, hits.size());
                if (k) { const SearchHit& h = hits[k - 1]; std::cout << (h.kind == 0 ? sys.studentDetail(h.index) : h.kind == 1 ? sys.teacherDetail(h.index) : sys.courseDetail(h.index)); }
            }
        }
        pause();
    }
}

void menuSort(TeachingSystem& sys) {
    for (;;) {
        title("排序 Ordering");
        std::cout << "1. 学生按绩点  2. 学生按不良记录严重程度  3. 学生按荣誉  4. 学生按某课程成绩  5. 教师按授课评价  6. 教师按任课数  0. 返回\n";
        int c = readInt("> ", 0, 6);
        if (c == 0) return;
        ds::SortAlgo a = pickAlgo();
        bool desc = readInt("1 降序  0 升序: ", 0, 1);
        int top = readInt("显示前几名: ", 1, 10000);
        ds::SortStats st; auto t0 = std::chrono::steady_clock::now();
        ds::SeqList<int> order;
        int course = -1;
        if (c == 4) { course = pickCourse(sys); if (course < 0) continue; }
        if (c <= 4) order = sys.sortStudents(c == 1 ? StudentKey::GPA : c == 2 ? StudentKey::Violation : c == 3 ? StudentKey::Honours : StudentKey::CourseScore, a, desc, course, st);
        else order = sys.sortTeachers(c == 5 ? TeacherKey::Evaluation : TeacherKey::CourseCount, a, desc, st);
        double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        for (int k = 0; k < order.size() && k < top; ++k) {
            int i = order[k];
            if (c <= 4) {
                const Student& s = sys.students[i];
                double v = c == 1 ? s.gpa : c == 2 ? s.violationSeverity() : c == 3 ? s.honours() : 0;
                if (c == 4) for (const Score& x : sys.scores) if (x.sid == s.id && x.course == course) v = x.total;
                std::printf("  %3d. %s %-10s %.2f\n", k + 1, s.id.c_str(), s.name.c_str(), v);
            } else {
                const Teacher& t = sys.teachers[i];
                std::printf("  %3d. %s %-12s %.2f\n", k + 1, t.id.c_str(), t.name.c_str(), c == 5 ? t.evaluation() : t.courses.size());
            }
        }
        printStats(a, st, ms);
        pause();
    }
}

// ---------------- benchmark (性能指标) ----------------
void benchmark(TeachingSystem& sys) {
    title("性能测试 Benchmark");
    std::printf("%-22s %8s %14s %14s %10s\n", "算法", "n", "比较次数", "移动次数", "毫秒");
    for (const BenchRow& r : runBenchmarkRandom()) std::printf("%-22s %8d %14lld %14lld %10.3f\n", r.algo, r.n, r.comparisons, r.moves, r.ms);
    std::cout << "\n已排序输入 (n = 2000): 快速排序最坏 O(n²), 直接插入最好 O(n)\n";
    for (const BenchRow& r : runBenchmarkSorted()) std::printf("  %-22s 比较 %lld 次\n", r.algo, r.comparisons);
    // Search: average comparisons over every student id.
    long seq = 0, avl = 0;
    for (int i = 0; i < sys.students.size(); ++i) {
        seq += i + 1;
        int c = 0; sys.studentTree().find(sys.students[i].id, &c); avl += c;
    }
    int n = sys.students.size();
    std::printf("\n查找 n = %d 名学生的平均比较次数 (ASL):\n  顺序查找 %.2f (理论 (n+1)/2 = %.1f)\n  AVL 树    %.2f (树高 %d)\n  哈希表 (链地址法, 姓名) ASL %.2f, 装填因子 α = %.2f\n",
                n, double(seq) / n, (n + 1) / 2.0, double(avl) / n, sys.studentTree().height(), sys.nameIndex().aslSuccess(), sys.nameIndex().loadFactor());
}

// ---------------- demo (non-interactive tour of every feature) ----------------
void demo(TeachingSystem& sys) {
    title("1. 基本数据 Data");
    std::printf("课程 %d 门, 教师 %d 人, 学生 %d 人, 成绩 %d 条, 作业提交 %d 份\n", sys.courses.size(), sys.teachers.size(), sys.students.size(), sys.scores.size(), sys.submissions.size());
    for (const Course& c : sys.courses) std::printf("  %-8s %-16s 任课教师 %d 人\n", c.code.c_str(), c.name.c_str(), c.teachers.size());

    title("2. 精确查找 Exact search");
    const std::string sid = sys.students[7].id;
    int cmp = 0; int* p = sys.studentTree().find(sid, &cmp);
    std::cout << "学号 " << sid << " (AVL, 比较 " << cmp << " 次):\n" << sys.studentDetail(*p);
    ds::SeqList<int> same = sys.studentsByName("张伟");
    std::cout << "姓名 张伟 (哈希表): " << same.size() << " 人 → ";
    for (int i : same) std::cout << sys.students[i].id << " ";
    std::cout << "\n工号 T005 (折半查找): " << sys.teachers[sys.teacherIndex("T005")].name << "\n";

    title("3. 模糊查找 Fuzzy search");
    for (const char* q : {"张为", "数据结构", "通信2502", "信号"}) { std::cout << "查询 \"" << q << "\":\n"; printHits(sys, sys.fuzzySearch(q, 5)); }

    title("4. 排序 Ordering");
    ds::SortStats st;
    ds::SeqList<int> o = sys.sortStudents(StudentKey::GPA, ds::SortAlgo::Heap, true, -1, st);
    std::cout << "绩点前 5 名 (堆排序):\n";
    for (int k = 0; k < 5; ++k) std::printf("  %d. %s %s GPA %.2f\n", k + 1, sys.students[o[k]].id.c_str(), sys.students[o[k]].name.c_str(), sys.students[o[k]].gpa);
    printStats(ds::SortAlgo::Heap, st, 0);
    o = sys.sortStudents(StudentKey::Violation, ds::SortAlgo::Quick, true, -1, st);
    std::cout << "不良记录最严重 3 人 (快速排序):\n";
    for (int k = 0; k < 3; ++k) std::printf("  %s %s 严重程度 %d\n", sys.students[o[k]].id.c_str(), sys.students[o[k]].name.c_str(), sys.students[o[k]].violationSeverity());
    o = sys.sortTeachers(TeacherKey::Evaluation, ds::SortAlgo::Shell, true, st);
    std::cout << "授课评价前 3 名 (希尔排序):\n";
    for (int k = 0; k < 3; ++k) std::printf("  %s %s %.2f\n", sys.teachers[o[k]].id.c_str(), sys.teachers[o[k]].name.c_str(), sys.teachers[o[k]].evaluation());
    o = sys.sortStudents(StudentKey::CourseScore, ds::SortAlgo::Insertion, true, 2, st);
    std::printf("数据结构总评最高: %s %s\n", sys.students[o[0]].id.c_str(), sys.students[o[0]].name.c_str());

    title("5. 考勤 Attendance (稀疏矩阵)");
    const auto& m = sys.attendance[2];
    std::printf("数据结构考勤矩阵 %d x %d, 非零元 tu = %d (%.1f%%)\n", m.rows(), m.cols(), m.nonzeros(), 100.0 * m.nonzeros() / (m.rows() * m.cols()));
    ds::SeqList<int> abs = sys.absenteesOfSession(2, 3);
    std::cout << "第 3 次课缺勤 (快速转置后按行读取): ";
    for (int i : abs) std::cout << sys.students[i].name << " ";
    std::cout << "\n";

    title("6. 作业批改 / 答疑 (队列)");
    std::cout << "待批改 " << sys.pendingGrading() << " 份; 批改队首 2 份:\n";
    for (int k = 0; k < 2 && sys.nextToGrade(2); ++k) { const Submission* s = sys.nextToGrade(2); std::cout << "  作业 " << s->hw << " 学生 " << s->sid << " → 88 分\n"; sys.gradeNext(2, 88, "思路清晰"); }
    sys.computeAll();   // 未交作业此时按 0 分计入, 总评随之更新
    std::cout << "待答疑 " << sys.pendingQuestions() << " 个; 回答队首:\n";
    if (const Question* q = sys.nextQuestion(2)) { std::cout << "  问: " << q->text << "\n"; sys.answerNext(2, sys.courses[2].teachers[0], "有序时每次划分只去掉枢轴, 递归深度 n, 比较 n(n-1)/2 次。"); }

    title("7. 成绩与撤销 (栈) / 总评公式 (表达式求值)");
    std::cout << "公式: " << sys.formula.text() << "\n后缀: " << sys.formula.toPostfix() << "\n";
    int si = sys.studentIndex(sid);
    std::printf("%s 当前 GPA %.2f\n", sys.students[si].name.c_str(), sys.students[si].gpa);
    sys.setScore(sid, 2, 100, 100);
    std::printf("把数据结构改成 100/100 后 GPA %.2f\n", sys.students[si].gpa);
    sys.undo();
    std::printf("撤销后 GPA %.2f\n", sys.students[si].gpa);

    title("8. 通知 (优先队列 + 哈夫曼编码)");
    Notice a; a.title = "期末考试安排"; a.body = "数据结构期末考试定于第十周周三上午在 J201 进行。"; a.priority = 2; a.target = CourseMembers; a.course = 2; a.channels = SMS | Email; sys.postNotice(a);
    Notice b; b.title = "停课通知"; b.body = "因台风预警, 明天全校停课。"; b.priority = 3; b.target = AllPeople; b.channels = SMS | App; sys.postNotice(b);
    TeachingSystem::DispatchReport r = sys.dispatchAll(dataDir);
    std::printf("紧急通知先发出。共 %d 条通知: 短信 %d, 邮件 %d, App %d\n", r.notices, r.sms, r.email, r.app);
    std::printf("短信哈夫曼编码 %ld bit → %ld bit (%.1f%%)\n", r.rawBits, r.huffBits, 100.0 * r.huffBits / r.rawBits);

    title("9. 学习计划 (拓扑排序 + 关键路径)");
    std::cout << sys.studyPlan();
}

void makeDir(const std::string& p) {
#ifdef _WIN32
    _mkdir(p.c_str());
#else
    mkdir(p.c_str(), 0755);
#endif
}
bool exists(const std::string& p) { struct stat s; return stat(p.c_str(), &s) == 0; }

}  // namespace

int main(int argc, char** argv) {
    bool runDemo = false, runBench = false, reset = false, serve = false;
    int port = 8088;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--demo") runDemo = true;
        else if (a == "--bench") runBench = true;
        else if (a == "--reset") reset = true;
        else if (a == "--serve") serve = true;
        else if (a == "--port" && i + 1 < argc) {
            port = std::atoi(argv[++i]);
            if (port < 1 || port > 65535) { std::cout << "端口必须是 1~65535\n"; return 1; }
        }
        else if (a == "--data" && i + 1 < argc) dataDir = argv[++i];
        else { std::cout << "用法: smart_teaching [--demo] [--bench] [--reset] [--serve [--port N]] [--data DIR]\n"; return 1; }
    }
    if (!exists(dataDir)) makeDir(dataDir);

    TeachingSystem sys;
    if (reset || !sys.load(dataDir)) {
        std::cout << "生成示例数据 (6 门课程 × 3 位教师, 80 名学生) → " << dataDir << "/\n";
        sys.generate();
        sys.save(dataDir);
    }
    if (runDemo) { demo(sys); return 0; }
    if (runBench) { benchmark(sys); return 0; }
    if (serve) {
        web::Api api(sys, dataDir, "web/dist");
        return web::runServer(port, [&](const web::Request& r) { return api.handle(r); });
    }

    for (;;) {
        title("智慧教学管理软件系统");
        std::cout << "1. 学生管理      2. 教师管理      3. 课程与学习计划\n"
                     "4. 考勤          5. 作业与答疑    6. 成绩管理\n"
                     "7. 通知          8. 查询          9. 排序\n"
                     "10. 性能测试     11. 保存         0. 保存并退出\n";
        int c = readInt("> ", 0, 11);
        switch (c) {
            case 1: menuStudents(sys); break;
            case 2: menuTeachers(sys); break;
            case 3: menuCourses(sys); break;
            case 4: menuAttendance(sys); break;
            case 5: menuHomework(sys); break;
            case 6: menuGrades(sys); break;
            case 7: menuNotices(sys); break;
            case 8: menuSearch(sys); break;
            case 9: menuSort(sys); break;
            case 10: benchmark(sys); pause(); break;
            case 11: sys.save(dataDir); std::cout << "  已保存到 " << dataDir << "/\n"; break;
            case 0: sys.save(dataDir); std::cout << "已保存, 再见。\n"; return 0;
        }
    }
}
