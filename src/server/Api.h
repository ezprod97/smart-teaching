// JSON API of the web GUI. Every handler calls core::TeachingSystem; no teaching logic lives here.
#pragma once
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "core/TeachingSystem.h"
#include "ds/HashMap.h"
#include "server/Http.h"
#include "server/Json.h"

namespace web {

struct ApiError : std::runtime_error {
    int status;
    ApiError(int s, const std::string& msg) : std::runtime_error(msg), status(s) {}
};

struct Session { std::string role, id; };

class Api {
public:
    Api(core::TeachingSystem& sys, std::string dataDir, std::string staticRoot);
    Response handle(const Request& r);              // /api/* -> routes, everything else -> static files

private:
    struct Ctx { const Request& req; std::map<std::string, std::string> params; JsonValue body; Session who; std::string token; };
    using Handler = Response (Api::*)(Ctx&);
    struct Route { std::string method, pattern, roles; Handler handler; };   // roles: "" = no login needed

    void add(const char* method, const char* pattern, const char* roles, Handler h) { routes_.push_back(Route{method, pattern, roles, h}); }
    void addReadRoutes();      // ApiRead.cpp
    void addAdminRoutes();     // ApiAdmin.cpp
    void addTeachingRoutes();  // ApiTeaching.cpp
    static bool match(const std::string& pattern, const std::string& path, std::map<std::string, std::string>& params);

    // ---------- helpers ----------
    static Response ok(const std::string& dataJson, const std::string& ds = "");
    static Response fail(int status, const std::string& msg);
    void persist() { sys_.computeAll(); sys_.save(dataDir_); }
    bool teaches(const Session& s, int course) const;
    bool enrolled(const std::string& sid, int course) const;
    int needCourse(double id) const;                       // 400 not a number, 404 unknown
    int courseFor(const Ctx& c, double id) const;          // needCourse + 403 unless the user belongs to the course (admin: any)
    int queryCourse(const Ctx& c) const { return courseFor(c, queryNumber(c, "course", -1)); }
    int bodyCourse(const Ctx& c) const { return courseFor(c, c.body["course"].asNumber(-1)); }
    int needStudent(const std::string& sid) const;
    int needTeacher(const std::string& tid) const;
    static double queryNumber(const Ctx& c, const char* key, double def);
    static int integer(double v, int lo, int hi, const std::string& msg);   // 400 unless a whole number in lo..hi
    static double mark(const JsonValue& v);                // 成绩 0..100
    static std::string text(const JsonValue& v);           // trimmed, 400 if empty
    static std::string date(const JsonValue& v);           // YYYY-MM-DD

    void writeStudentFields(JsonWriter& w, int i) const;   // inside an open object
    void writeStudentRow(JsonWriter& w, int i) const { w.beginObject(); writeStudentFields(w, i); w.endObject(); }
    void writeRecords(JsonWriter& w, int i) const;
    void writeScoreRow(JsonWriter& w, int scoreIdx) const;
    void writeTeacherFields(JsonWriter& w, int t) const;
    void writeTeacherRow(JsonWriter& w, int t) const { w.beginObject(); writeTeacherFields(w, t); w.endObject(); }
    void writeCourseRef(JsonWriter& w, int courseId) const;   // id, code, name fields inside an open object

    // ---------- Api.cpp ----------
    Response login(Ctx&); Response logout(Ctx&); Response me(Ctx&);
    // ---------- ApiRead.cpp ----------
    Response students(Ctx&); Response student(Ctx&); Response teachers(Ctx&); Response teacher(Ctx&);
    Response courses(Ctx&); Response plan(Ctx&); Response search(Ctx&);
    // ---------- ApiAdmin.cpp ----------
    Response addStudent(Ctx&); Response editStudent(Ctx&); Response addRecord(Ctx&); Response deleteRecord(Ctx&);
    Response overview(Ctx&); Response sort(Ctx&); Response benchmark(Ctx&); Response formula(Ctx&); Response setFormula(Ctx&);
    Response postNotice(Ctx&); Response dispatch(Ctx&); Response saveData(Ctx&); Response resetData(Ctx&);
    // ---------- ApiTeaching.cpp ----------
    Response attendance(Ctx&); Response markAttendance(Ctx&); Response absentees(Ctx&); Response myAttendance(Ctx&);
    Response homework(Ctx&); Response assignHomework(Ctx&); Response submitHomework(Ctx&);
    Response grading(Ctx&); Response gradeNext(Ctx&); Response gradingList(int course);
    Response questions(Ctx&); Response ask(Ctx&); Response answerNext(Ctx&); Response myQuestions(Ctx&); Response questionList(int course);
    Response scores(Ctx&); Response setScore(Ctx&); Response undoScore(Ctx&); Response myScores(Ctx&); Response scoreList(int course);
    Response evaluate(Ctx&); Response myNotices(Ctx&);

    core::TeachingSystem& sys_;
    std::string dataDir_, staticRoot_;
    std::vector<Route> routes_;
    ds::HashMap<Session> sessions_;                 // token -> who, our own 链地址法 hash table
};

}  // namespace web
