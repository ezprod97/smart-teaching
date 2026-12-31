// Tests for the web layer: JSON, HTTP parsing, static files, and the API called directly (no socket).
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <string>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

#include "check.h"
#include "server/Http.h"
#include "server/Json.h"

static void makeDir(const std::string& p) {
#ifdef _WIN32
    _mkdir(p.c_str());
#else
    mkdir(p.c_str(), 0755);
#endif
}

static void testJsonWriter() {
    web::JsonWriter w;
    w.beginObject().key("name").str("张伟 \"A\"\n").key("gpa").num(3.3375).key("ok").boolean(true)
     .key("list").beginArray().integer(1).integer(2).endArray().key("bad").num(std::nan("")).endObject();
    CHECK(w.take() == "{\"name\":\"张伟 \\\"A\\\"\\n\",\"gpa\":3.3375,\"ok\":true,\"list\":[1,2],\"bad\":null}");
    CHECK(web::jsonEscape(std::string("a\\\x01")) == "a\\\\\\u0001");
    web::JsonWriter e; e.beginArray().beginObject().endObject().raw("[1]").null().endArray(); CHECK(e.take() == "[{},[1],null]");
}

static void testJsonReader() {
    std::string err;
    web::JsonValue v = web::JsonValue::parse("{\"t\":\"\\u5f20\\u4f1f\",\"n\":\"85\",\"x\":[1,{\"y\":null}],\"s\":\"数据\",\"e\":\"\\ud83d\\ude00\"}", &err);
    CHECK(err.empty() && v["t"].asString() == "张伟" && v["n"].asNumber(-1) == 85 && v["s"].asString() == "数据");
    CHECK(v["e"].asString() == "😀");
    CHECK(v["x"].size() == 2 && v["x"].at(1)["y"].asString("d") == "d" && !v.has("zz"));
    CHECK(v["missing"].asNumber(7) == 7 && web::JsonValue::parse("{\"a\":\"abc\"}", &err)["a"].asNumber(-1) == -1);
    CHECK(web::JsonValue::parse("{\"a\":\"nan\"}", &err)["a"].asNumber(-1) == -1);
    for (const char* bad : {"{\"a\":", "{\"a\":1} x", "[1,]", "{a:1}", "\"abc", "01x", ""}) { web::JsonValue::parse(bad, &err); CHECK(!err.empty()); }
    web::JsonValue::parse(std::string(100000, '['), &err); CHECK(!err.empty());   // deep nesting must not overflow the stack
}

static void testUrlDecode() {
    CHECK(web::urlDecode("%E5%BC%A0%E4%BC%9F") == "张伟" && web::urlDecode("a+b%2B") == "a b+");
    CHECK(web::urlDecode("100%") == "100%" && web::urlDecode("%zz") == "%zz");
    auto q = web::parseQuery("mode=name&q=%E5%BC%A0%E4%BC%9F&empty=");
    CHECK(q["mode"] == "name" && q["q"] == "张伟" && q.count("empty") && q["empty"].empty());
}

static void testParseRequestPartial() {
    std::string raw = "POST /api/scores?course=2 HTTP/1.1\r\nHost: x\r\nContent-Type: application/json\r\nContent-Length: 11\r\nAuthorization: Bearer abc\r\n\r\n{\"a\":";
    web::Request r;
    CHECK(web::parseRequest(raw.substr(0, 30), r) == web::ParseResult::Incomplete);
    CHECK(web::parseRequest(raw, r) == web::ParseResult::Incomplete);
    raw += "12345}";
    CHECK(web::parseRequest(raw, r) == web::ParseResult::Complete);
    CHECK(r.method == "POST" && r.path == "/api/scores" && r.param("course") == "2");
    CHECK(r.header("authorization") == "Bearer abc" && r.body == "{\"a\":12345}");
    CHECK(web::parseRequest("garbage\r\n\r\n", r) == web::ParseResult::Bad);
    CHECK(web::parseRequest("POST / HTTP/1.1\r\nContent-Length: abc\r\n\r\n", r) == web::ParseResult::Bad);
    CHECK(web::parseRequest("POST / HTTP/1.1\r\nContent-Length: 99999999999999999999\r\n\r\n", r) == web::ParseResult::Bad);
    CHECK(web::parseRequest("POST / HTTP/1.1\r\nContent-Length: 1048577\r\n\r\n", r) == web::ParseResult::Bad);
    CHECK(web::parseRequest(std::string(70000, 'a'), r) == web::ParseResult::Bad);   // endless header
}

static void testStatic() {
    web::Response none = web::serveStatic("/nonexistent-dir", "/");
    CHECK(none.status == 404 && none.body.find("npm run build") != std::string::npos);
    makeDir("/tmp/st_static");
    { std::ofstream a("/tmp/st_static/index.html"); a << "<p>home</p>"; std::ofstream b("/tmp/st_static/app.js"); b << "let x;"; }
    web::Response h = web::serveStatic("/tmp/st_static", "/"), j = web::serveStatic("/tmp/st_static", "/app.js");
    CHECK(h.status == 200 && h.contentType.find("text/html") == 0 && h.body == "<p>home</p>");
    CHECK(j.status == 200 && j.contentType.find("application/javascript") == 0 && j.body == "let x;");
    CHECK(web::serveStatic("/tmp/st_static", "/teacher/home").body == "<p>home</p>");
    CHECK(web::serveStatic("/tmp/st_static", "/../x").status == 404 && web::serveStatic("/tmp/st_static", "/favicon.ico").status == 404);
    std::string s = web::serializeResponse(h);
    CHECK(s.find("HTTP/1.1 200 OK\r\n") == 0 && s.find("Content-Length: 11\r\n") != std::string::npos && s.find("\r\n\r\n<p>home</p>") != std::string::npos);
}

void runServerTests() {
    testJsonWriter(); testJsonReader(); testUrlDecode(); testParseRequestPartial(); testStatic();
}
