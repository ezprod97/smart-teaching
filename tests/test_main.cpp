// Unit tests. Many cases are the worked examples and homework from the course,
// so a passing run also checks the theory.
#include <cmath>
#include <cstdio>
#include <string>

#include "check.h"
#include "core/Expr.h"
#include "core/TeachingSystem.h"
#include "ds/AVLTree.h"
#include "ds/Graph.h"
#include "ds/HashMap.h"
#include "ds/Huffman.h"
#include "ds/LinkedList.h"
#include "ds/PriorityQueue.h"
#include "ds/Queue.h"
#include "ds/Search.h"
#include "ds/SeqList.h"
#include "ds/Sort.h"
#include "ds/SparseMatrix.h"
#include "ds/Stack.h"

int failures = 0, checks = 0;

template <class T> static std::string str(const ds::SeqList<T>& v) { std::string s; for (int i = 0; i < v.size(); ++i) { if (i) s += ' '; s += std::to_string(v[i]); } return s; }

static void testSeqList() {
    ds::SeqList<int> a; for (int i = 1; i <= 5; ++i) a.push_back(i);
    a.insert(2, 99); CHECK(str(a) == "1 2 99 3 4 5");
    a.erase(0); CHECK(str(a) == "2 99 3 4 5");
    CHECK(a.indexOf([](int x) { return x == 4; }) == 3);
}

static void testLinkedList() {
    ds::LinkedList<int> l; for (int i = 1; i <= 4; ++i) l.push_back(i);
    l.reverse();                                   // homework: 单链表倒置
    std::string s; l.forEach([&](int x) { s += std::to_string(x); }); CHECK(s == "4321");
    CHECK(l.removeIf([](int x) { return x % 2 == 0; }) == 2);
    l.push_back(9); s.clear(); l.forEach([&](int x) { s += std::to_string(x); }); CHECK(s == "319");
    ds::LinkedList<int> copy = l; CHECK(copy.size() == 3);
}

static void testStackQueue() {
    ds::LinkedStack<char> st; for (char c : std::string("abc")) st.push(c);
    CHECK(st.pop() == 'c'); CHECK(st.top() == 'b');
    ds::CircularQueue<int> q(6);                   // M = 6: holds 5
    for (int i = 1; i <= 3; ++i) q.enqueue(i);
    q.dequeue(); q.dequeue();
    for (int i = 4; i <= 7; ++i) q.enqueue(i);     // wraps around
    CHECK(q.size() == 5); CHECK(q.full());
    q.enqueue(8);                                  // grows instead of overflowing
    CHECK(q.size() == 6); CHECK(q.dequeue() == 3);
}

static void testPriorityQueue() {
    struct L { bool operator()(int a, int b) const { return a < b; } };
    ds::PriorityQueue<int, L> pq;
    for (int x : {46, 26, 22, 68, 48, 42, 36, 84, 66}) pq.push(x);
    std::string s; while (!pq.empty()) s += std::to_string(pq.pop()) + " ";
    CHECK(s == "84 68 66 48 46 42 36 26 22 ");
}

static void testSparseMatrix() {
    // Homework 6x6 matrix: triplets + rpos = 1 4 6 7 7 8 (1-based) = 0 3 5 6 6 7 here.
    ds::SparseMatrix<int> m(6, 6);
    m.set(1, 1, 15); m.set(1, 4, 22); m.set(1, 6, -15); m.set(2, 2, 11); m.set(2, 3, 3); m.set(3, 4, -6); m.set(5, 1, 91); m.set(6, 3, 28);
    CHECK(m.nonzeros() == 8);
    const ds::SeqList<int>& rp = m.rpos();
    CHECK(rp[1] + 1 == 1 && rp[2] + 1 == 4 && rp[3] + 1 == 6 && rp[4] + 1 == 7 && rp[5] + 1 == 7 && rp[6] + 1 == 8);
    CHECK(m.rowCount(4) == 0); CHECK(m.get(5, 1) == 91); CHECK(m.get(4, 4) == 0);
    // Slide example for 快速转置: 6x7, columns hold 2 2 2 1 0 1 0.
    ds::SparseMatrix<int> s(6, 7);
    int d[8][3] = {{1, 2, 12}, {1, 3, 9}, {3, 1, -3}, {3, 6, 14}, {4, 3, 24}, {5, 2, 18}, {6, 1, 15}, {6, 4, -7}};
    for (auto& t : d) s.set(t[0], t[1], t[2]);
    ds::SparseMatrix<int> t = s.transpose();
    CHECK(t.rows() == 7 && t.cols() == 6 && t.nonzeros() == 8);
    for (auto& x : d) CHECK(t.get(x[1], x[0]) == x[2]);
    const auto& tr = t.triples();
    for (int k = 1; k < tr.size(); ++k) CHECK(tr[k - 1].i < tr[k].i || (tr[k - 1].i == tr[k].i && tr[k - 1].j < tr[k].j));
    m.set(1, 4, 0); CHECK(m.nonzeros() == 7);
}

static void testAVL() {
    // Exam 五.8: insert 12 1 4 3 7 5 10 2 → ASL = 21/8, three rotations (LR, LL, RL).
    ds::AVLTree<int, int> t;
    for (int k : {12, 1, 4, 3, 7, 5, 10, 2}) t.insert(k, k * 10);
    CHECK(t.height() == 4);
    CHECK(t.rotations() == 5);                     // LR counts 2 rotations, LL 1, RL 2
    int sum = 0; for (int k : {12, 1, 4, 3, 7, 5, 10, 2}) { int c = 0; t.find(k, &c); sum += c; }
    CHECK(sum == 21);
    std::string in; t.inorder([&](int k, int) { in += std::to_string(k) + " "; });
    CHECK(in == "1 2 3 4 5 7 10 12 ");
    CHECK(t.remove(4)); CHECK(!t.find(4)); CHECK(t.size() == 7);
    in.clear(); t.inorder([&](int k, int) { in += std::to_string(k) + " "; }); CHECK(in == "1 2 3 5 7 10 12 ");
}

static void testHash() {
    // Slide example: keys 19 01 23 14 55 68 11 82 36 with chaining → ASL 13/9 when m = 7.
    ds::HashMap<int> h(7);
    CHECK(h.buckets() == 7);
    h.put("a", 1); h.put("b", 2); h.put("c", 3);
    CHECK(*h.get("b") == 2); CHECK(!h.get("z"));
    for (int i = 0; i < 100; ++i) h.put("k" + std::to_string(i), i);
    CHECK(h.size() == 103); CHECK(h.loadFactor() <= 0.75); CHECK(*h.get("k57") == 57);
    CHECK(h.remove("a")); CHECK(h.size() == 102);
}

static void testGraph() {
    // Mock exam 五.7 (b): critical path 1→3→5→8, length 33.
    ds::Graph g(8);
    int A[10][3] = {{1, 2, 1}, {1, 3, 3}, {2, 4, 14}, {2, 5, 10}, {3, 5, 11}, {4, 6, 7}, {5, 8, 19}, {5, 7, 5}, {6, 8, 8}, {7, 8, 10}};
    for (auto& a : A) g.addEdge(a[0] - 1, a[1] - 1, a[2]);
    ds::Graph::CriticalPath cp = g.criticalPath();
    CHECK(cp.ok); CHECK(cp.length == 33);
    CHECK(str(cp.ve) == "0 1 3 15 14 22 19 33"); CHECK(str(cp.vl) == "0 4 3 18 14 25 23 33");
    CHECK(cp.critU.size() == 3);
    // Homework 第6次作业: completion time 27.
    ds::Graph h(10);
    int B[14][3] = {{1, 2, 5}, {1, 3, 6}, {2, 4, 3}, {3, 4, 6}, {3, 5, 3}, {4, 5, 7}, {4, 6, 4}, {4, 7, 4}, {5, 7, 1}, {5, 8, 4}, {6, 10, 4}, {7, 9, 5}, {8, 9, 2}, {9, 10, 2}};
    for (auto& a : B) h.addEdge(a[0] - 1, a[1] - 1, a[2]);
    CHECK(h.criticalPath().length == 27);
    // Mock exam 二.10: stack topological sort gives v3 v1 v2 v4 v5 v6.
    ds::Graph t(6);
    int E[7][2] = {{1, 2}, {1, 6}, {2, 4}, {3, 2}, {3, 4}, {4, 5}, {5, 6}};
    for (auto& e : E) t.addEdge(e[0] - 1, e[1] - 1);
    ds::SeqList<int> order; CHECK(t.topoSort(order)); CHECK(str(order) == "2 0 1 3 4 5");
    t.addEdge(5, 0); CHECK(!t.topoSort(order));    // cycle detected
}

static void testHuffman() {
    // Homework W = {8,2,5,3,2,17,4} → WPL 100; 2n-1 nodes.
    std::string text = std::string(8, 'a') + std::string(2, 'b') + std::string(5, 'c') + std::string(3, 'd') + std::string(2, 'e') + std::string(17, 'f') + std::string(4, 'g');
    ds::Huffman h; h.build(text);
    CHECK(h.wpl() == 100); CHECK(h.nodeCount() == 13);
    CHECK(h.decode(h.encode("fade")) == "fade");
    // Mock exam 五.6: AAAAFFFFDEEEEEEBBBCC → average length 2.45 → 49 bits.
    ds::Huffman e; e.build("AAAAFFFFDEEEEEEBBBCC"); CHECK(e.wpl() == 49);
}

static void testSorts() {
    const double T[11] = {12, 2, 16, 30, 8, 28, 4, 10, 20, 6, 18};
    for (int a = 0; a < 6; ++a) {
        double v[11]; for (int i = 0; i < 11; ++i) v[i] = T[i];
        ds::sortWith(ds::SortAlgo(a), v, 11, [](double x, double y) { return x < y; });
        bool ok = true; for (int i = 1; i < 11; ++i) if (v[i] < v[i - 1]) ok = false;
        CHECK(ok);
    }
    // Mock exam 五.3 (3): first quick-sort pass with pivot 12.
    double q[11]; for (int i = 0; i < 11; ++i) q[i] = T[i];
    ds::SortStats st; int k = ds::quickPartition(q, 0, 10, [](double x, double y) { return x < y; }, st);
    std::string s; for (double x : q) s += std::to_string(int(x)) + " ";
    CHECK(k == 5); CHECK(s == "6 2 10 4 8 12 28 30 20 16 18 ");
    // Stability: insertion keeps equal keys in input order.
    struct R { int key, tag; };
    R r[5] = {{4, 0}, {3, 1}, {4, 2}, {1, 3}, {3, 4}};
    ds::insertionSort(r, 5, [](const R& a, const R& b) { return a.key < b.key; }, st);
    CHECK(r[1].tag == 1 && r[2].tag == 4 && r[3].tag == 0 && r[4].tag == 2);
}

static void testSearch() {
    int a[11] = {5, 13, 19, 21, 37, 56, 64, 75, 80, 88, 92};
    int c = 0;
    CHECK(ds::binarySearch(a, 11, 64, [](int x) { return x; }, &c) == 6); CHECK(c == 3);
    CHECK(ds::binarySearch(a, 11, 60, [](int x) { return x; }, &c) == -1);
    CHECK(ds::fuzzyDistance("张伟明", "张伟") == 0);
    CHECK(ds::fuzzyDistance("张伟", "张为") == 1);
    CHECK(ds::fuzzyDistance("Data Structure", "struct") == 0);
}

static void testFormula() {
    core::Formula f("0.1*attend + 0.2*hw + 0.2*usual + 0.5*exam");
    ds::HashMap<double> v; v.put("attend", 100); v.put("hw", 80); v.put("usual", 90); v.put("exam", 70);
    CHECK(std::fabs(f.evaluate(v) - 79) < 1e-9);
    CHECK(f.toPostfix() == "0.1 attend * 0.2 hw * + 0.2 usual * + 0.5 exam * + ");
    core::Formula g("(1+2)*3-8/4"); CHECK(std::fabs(g.evaluate(v) - 7) < 1e-9);
}

static void testSystem() {
    core::TeachingSystem sys; sys.generate(2026, 80);
    CHECK(sys.students.size() >= 70);
    for (const core::Course& c : sys.courses) CHECK(c.teachers.size() >= 3);
    CHECK(sys.studentsByName("张伟").size() >= 2);
    CHECK(sys.teacherIndex("T005") == 4); CHECK(sys.teacherIndex("T999") == -1);
    const std::string sid = sys.students[7].id;
    double g = sys.students[7].gpa;
    CHECK(sys.setScore(sid, 2, 100, 100)); CHECK(sys.students[7].gpa >= g);
    CHECK(sys.undo()); CHECK(std::fabs(sys.students[7].gpa - g) < 1e-9);
    CHECK(sys.pendingGrading() > 0); CHECK(sys.pendingQuestions() == 3);
    core::Notice n; n.title = "t"; n.body = "b"; n.priority = 1; sys.postNotice(n);
    n.priority = 3; n.title = "urgent"; sys.postNotice(n); CHECK(sys.queuedNotices() == 2);
    ds::SortStats st;
    ds::SeqList<int> o = sys.sortStudents(core::StudentKey::GPA, ds::SortAlgo::Heap, true, -1, st);
    for (int k = 1; k < o.size(); ++k) CHECK(sys.students[o[k - 1]].gpa >= sys.students[o[k]].gpa);
    CHECK(!sys.fuzzySearch("数据结构").empty());
    // Round trip through CSV.
    sys.save("/tmp"); core::TeachingSystem b; CHECK(b.load("/tmp"));
    CHECK(b.students.size() == sys.students.size());
    CHECK(std::fabs(b.students[7].gpa - sys.students[7].gpa) < 1e-9);
    CHECK(b.attendance[2].nonzeros() == sys.attendance[2].nonzeros());
    CHECK(b.pendingGrading() == sys.pendingGrading());
    CHECK(sys.studyPlan().find("42") != std::string::npos);   // 高等数学 16 + 电路原理 14 + 信号与系统 12
}

static void testQueueCopy() {
    ds::CircularQueue<int> a(2); for (int i = 1; i <= 5; ++i) a.enqueue(i);
    ds::CircularQueue<int> b = a; a.dequeue();
    CHECK(b.size() == 5 && b.front() == 1 && a.front() == 2);
    ds::SeqList<ds::CircularQueue<int>> qs; qs.push_back(ds::CircularQueue<int>()); qs.push_back(ds::CircularQueue<int>());
    qs[1].enqueue(7); CHECK(qs[0].empty() && qs[1].front() == 7);
}

// One grading queue and one Q&A queue per course: FIFO inside a course, courses independent.
static void testCourseQueues() {
    core::TeachingSystem sys; sys.generate(2026, 80);
    int h0 = sys.assignHomework(0, "T001", "q0", "2026-01-01"), h2 = sys.assignHomework(2, "T007", "q2", "2026-01-01");
    sys.submitHomework(h2, sys.students[0].id, "x"); sys.submitHomework(h0, sys.students[1].id, "y");
    int total = 0; for (int c = 0; c < 6; ++c) total += sys.pendingGrading(c);
    CHECK(sys.pendingGrading() == total);
    int p0 = sys.pendingGrading(0); CHECK(p0 == 1);
    ds::SeqList<int> q2 = sys.gradingQueueOf(2);
    CHECK(sys.nextToGrade(2) == &sys.submissions[q2[0]] && sys.submissions[q2[q2.size() - 1]].content == "x");   // newest last
    while (sys.nextToGrade(2)) sys.gradeNext(2, 90, "ok");               // drain course 2 only
    CHECK(sys.pendingGrading(2) == 0 && sys.pendingGrading(0) == p0);
    CHECK(sys.nextToGrade(2) == nullptr); sys.gradeNext(2, 90, "ok");     // empty: no throw
    CHECK(sys.nextToGrade(99) == nullptr && sys.pendingGrading(99) == 0);   // unknown course
    CHECK(sys.pendingQuestions(2) == 2 && sys.pendingQuestions(1) == 1);
    CHECK(sys.nextQuestion(2)->text == "快速排序为什么在有序序列上最慢？");
    sys.answerNext(2, "T007", "a"); CHECK(sys.pendingQuestions(2) == 1 && sys.pendingQuestions(1) == 1);
    CHECK(sys.questionQueueOf(2).size() == 1);
    sys.submitHomework(h0, sys.students[2].id, "z");
    sys.save("/tmp"); core::TeachingSystem b; CHECK(b.load("/tmp"));      // reload keeps the order
    ds::SeqList<int> q0 = b.gradingQueueOf(0);
    CHECK(q0.size() == 2 && b.submissions[q0[0]].content == "y" && b.submissions[q0[1]].content == "z");
}

static void testCoreAdditions() {
    core::TeachingSystem sys; sys.generate(2026, 80);
    core::Student s; s.id = "29990001"; s.name = "测试生"; s.major = "通信工程"; s.cls = "通信2599";
    int absences = sys.attendance[2].nonzeros();
    int i = sys.addStudent(s);
    CHECK(i >= 0 && sys.studentIndex("29990001") == i && sys.addStudent(s) == -1);
    CHECK(sys.addStudent(core::Student()) == -1);                          // empty id
    CHECK(sys.scoresOfStudent("29990001").size() == sys.courses.size());
    CHECK(sys.attendance[2].nonzeros() == absences && sys.attendanceRate(2, i) == 1.0);
    CHECK(sys.updateStudent(i, "改名生", "通信工程", "通信2599", "1", "a@b"));
    CHECK(sys.studentsByName("测试生").empty() && sys.studentsByName("改名生").size() == 1);
    CHECK(!sys.updateStudent(-1, "", "", "", "", ""));
    sys.addRecord(i, core::Record{core::RecordType::Violation, "迟到", "2026-01-01", 1});
    CHECK(sys.removeRecord(i, "迟到") == 1 && sys.removeRecord(i, "迟到") == 0);
    CHECK(sys.undoTopCourse() == -1);
    sys.setScore("29990001", 3, 80, 80); CHECK(sys.undoTopCourse() == 3);
    core::TeachingSystem::PlanData p = sys.studyPlanData();
    CHECK(p.ok && p.length == 42 && p.order.size() == sys.courses.size());
    CHECK(p.ve[3] == 16 && p.vl[0] == 14 && p.vl[2] == 26);                // 电路原理 ve, 程序设计 vl, 数据结构 vl
    CHECK(p.critV[p.critV.size() - 1] == -1);                              // last critical activity ends the plan
    CHECK(sys.studyPlan().find("完成全部课程最少需要 42 周") != std::string::npos);
    // Regenerating drops everything that points into the old tables.
    core::Notice n; n.title = "t"; sys.postNotice(n);
    sys.generate(2026, 80);
    CHECK(sys.undoDepth() == 0 && sys.queuedNotices() == 0 && sys.pendingQuestions() == 3);
}

void runServerTests();   // test_server.cpp
void runApiTests();      // test_api.cpp

int main() {
    testSeqList(); testLinkedList(); testStackQueue(); testPriorityQueue(); testSparseMatrix(); testAVL();
    testHash(); testGraph(); testHuffman(); testSorts(); testSearch(); testFormula(); testSystem();
    testQueueCopy(); testCourseQueues(); testCoreAdditions();
    runServerTests(); runApiTests();
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
