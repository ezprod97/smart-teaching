// Minimal HTTP/1.1 server on plain sockets (POSIX or Winsock), enough for the web GUI.
// One thread: requests are answered one at a time, so TeachingSystem needs no locks.
#pragma once
#include <functional>
#include <map>
#include <string>

namespace web {

struct Request {
    std::string method, path;                       // path is decoded, without the query string
    std::map<std::string, std::string> query, headers;   // header names are lower-case
    std::string body;
    std::string header(const std::string& lowerName) const { auto it = headers.find(lowerName); return it == headers.end() ? "" : it->second; }
    std::string param(const std::string& k) const { auto it = query.find(k); return it == query.end() ? "" : it->second; }
};

struct Response {
    int status = 200;
    std::string contentType = "application/json; charset=utf-8";
    std::string body;
};

std::string urlDecode(const std::string& s);        // %XX -> byte, '+' -> space
std::map<std::string, std::string> parseQuery(const std::string& s);

enum class ParseResult { Complete, Incomplete, Bad };
ParseResult parseRequest(const std::string& raw, Request& out);   // Incomplete until headers and the whole body arrived

std::string serializeResponse(const Response& r);

// Files of the built front end. A path without extension falls back to index.html.
Response serveStatic(const std::string& root, const std::string& path);

// Listens on 127.0.0.1 only. Returns non-zero if the port cannot be used.
int runServer(int port, const std::function<Response(const Request&)>& handler);

}  // namespace web
