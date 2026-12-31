// 智慧教学管理软件系统: all data plus the operations the menu calls.
// Every container below is one of our own structures from include/ds.
#pragma once
#include <string>
#include "core/Expr.h"
#include "core/Models.h"
#include "ds/AVLTree.h"
#include "ds/Graph.h"
#include "ds/HashMap.h"
#include "ds/Huffman.h"
#include "ds/PriorityQueue.h"
#include "ds/Queue.h"
#include "ds/SeqList.h"
#include "ds/Sort.h"
#include "ds/SparseMatrix.h"
#include "ds/Stack.h"

namespace core {

struct NoticeLess {   // lower priority first out of the heap last; equal priority -> FIFO by seq
    bool operator()(const Notice& a, const Notice& b) const { return a.priority < b.priority || (a.priority == b.priority && a.seq > b.seq); }
};

struct SearchHit { int kind = 0; int index = 0; int distance = 0; std::string field; };  // kind 0 student, 1 teacher, 2 course

enum class StudentKey { GPA, Violation, Honours, CourseScore, Id };
enum class TeacherKey { Evaluation, CourseCount, Id };

class TeachingSystem {
public:
    TeachingSystem();

    // ---------- data ----------
    ds::SeqList<Course> courses;
    ds::SeqList<Teacher> teachers;
    ds::SeqList<Student> students;
    ds::SeqList<Score> scores;
    ds::SeqList<Homework> homework;
    ds::SeqList<Submission> submissions;
    ds::SeqList<Question> questions;
    ds::SeqList<ds::SparseMatrix<int>> attendance;   // one matrix per course: rows = students, cols = sessions
    Formula formula;

    // ---------- setup / storage ----------
    void generate(unsigned seed = 2026, int studentCount = 80);   // >= 3 teachers per course, >= 70 students
    bool load(const std::string& dir);
    void save(const std::string& dir) const;
    void rebuildIndexes();

    // ---------- lookups ----------
    int studentIndex(const std::string& id) const;     // AVL tree, O(log n)
    int teacherIndex(const std::string& id) const;     // 折半查找 on teachers sorted by id
    int courseIndex(int id) const;
    ds::SeqList<int> studentsByName(const std::string& name) const;   // hash table, O(1) average
    ds::SeqList<int> scoresOfStudent(const std::string& sid) const;
    ds::SeqList<int> studentsInCourse(int course) const;
    ds::SeqList<SearchHit> fuzzySearch(const std::string& q, int maxHits = 20) const;
    std::string studentDetail(int i) const;
    std::string teacherDetail(int i) const;
    std::string courseDetail(int i) const;

    // ---------- students ----------
    int addStudent(const Student& s);        // new index, or -1 if the id is empty or taken; enrols in every course
    bool updateStudent(int i, const std::string& name, const std::string& major, const std::string& cls,
                       const std::string& phone, const std::string& email);
    int removeRecord(int i, const std::string& title);   // 单链表删除, returns how many were removed

    // ---------- teaching activities ----------
    void markAttendance(int course, int session, int studentIdx, int status);   // status 0 clears
    double attendanceRate(int course, int studentIdx) const;
    ds::SeqList<int> absenteesOfSession(int course, int session) const;      // via fast transpose
    int assignHomework(int course, const std::string& tid, const std::string& title, const std::string& due);
    void submitHomework(int hw, const std::string& sid, const std::string& content);   // joins its course's grading queue
    int pendingGrading() const;                          // all courses together
    int pendingGrading(int course) const;
    const Submission* nextToGrade(int course);           // front of the course's queue, nullptr if none
    void gradeNext(int course, double grade, const std::string& comment);
    ds::SeqList<int> gradingQueueOf(int course) const;   // submission indexes, front to back, nothing dequeued
    int askQuestion(int course, const std::string& sid, const std::string& text);
    int pendingQuestions() const;
    int pendingQuestions(int course) const;
    const Question* nextQuestion(int course);
    void answerNext(int course, const std::string& tid, const std::string& answer);
    ds::SeqList<int> questionQueueOf(int course) const;
    void evaluateTeacher(int teacherIdx, double stars);
    void addRecord(int studentIdx, const Record& r);

    // ---------- grades ----------
    bool setScore(const std::string& sid, int course, double usual, double exam);   // undoable
    bool undo();
    int undoDepth() const { return undo_.size(); }
    int undoTopCourse() const { return undo_.empty() ? -1 : undo_.top().before.course; }   // course undo() would change
    void setFormula(const std::string& f) { formula.parse(f); computeAll(); }
    void computeAll();   // homework average, attendance rate, total by formula, GPA

    // ---------- notifications ----------
    void postNotice(Notice n);
    int queuedNotices() const { return notices_.size(); }
    struct DispatchReport { int notices = 0, sms = 0, email = 0, app = 0; long rawBits = 0, huffBits = 0; };
    DispatchReport dispatchAll(const std::string& outboxDir);

    // ---------- ordering ----------
    ds::SeqList<int> sortStudents(StudentKey key, ds::SortAlgo algo, bool descending, int course, ds::SortStats& st) const;
    ds::SeqList<int> sortTeachers(TeacherKey key, ds::SortAlgo algo, bool descending, ds::SortStats& st) const;

    // ---------- course graph ----------
    ds::Graph prerequisiteGraph() const;   // vertices = courses + 1 virtual end event
    struct PlanData {
        bool ok = false;                   // false: the prerequisites contain a cycle
        ds::SeqList<int> order;            // course ids in topological order
        ds::SeqList<int> ve, vl;           // per course index
        int length = 0;                    // weeks
        ds::SeqList<int> critU, critV;     // critical activities by course id, -1 = 结束
    };
    PlanData studyPlanData() const;
    std::string studyPlan() const;         // the same, as text

    const ds::AVLTree<std::string, int>& studentTree() const { return byStudentId_; }
    const ds::HashMap<ds::SeqList<int>>& nameIndex() const { return byName_; }

private:
    double homeworkAverage(int course, const std::string& sid) const;
    void resetQueues();                        // one empty queue per course; also drops undo steps and queued notices
    ds::AVLTree<std::string, int> byStudentId_;
    ds::HashMap<ds::SeqList<int>> byName_;
    ds::SeqList<int> teacherOrder_;            // teacher indexes sorted by id, for binary search
    ds::SeqList<ds::CircularQueue<int>> gradingQueues_;   // per course index: submissions waiting to be graded (FIFO)
    ds::SeqList<ds::CircularQueue<int>> qaQueues_;        // per course index: questions waiting for an answer (FIFO)
    struct UndoAction { int scoreIdx; Score before; };
    ds::LinkedStack<UndoAction> undo_;         // last change first (LIFO)
    ds::PriorityQueue<Notice, NoticeLess> notices_;
    long noticeSeq_ = 0;
};

}  // namespace core
