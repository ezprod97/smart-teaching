#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <csignal>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif

#include "server/Http.h"

#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

namespace web {

namespace {
const size_t kMaxBody = 1 << 20, kMaxHeader = 64 * 1024;

int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
std::string decode(const std::string& s, bool plusIsSpace) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '+' && plusIsSpace) o += ' ';
        else if (s[i] == '%' && i + 2 < s.size() && hexDigit(s[i + 1]) >= 0 && hexDigit(s[i + 2]) >= 0) { o += char(hexDigit(s[i + 1]) * 16 + hexDigit(s[i + 2])); i += 2; }
        else o += s[i];
    }
    return o;
}
std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t"), b = s.find_last_not_of(" \t");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
}  // namespace

std::string urlDecode(const std::string& s) { return decode(s, true); }

std::map<std::string, std::string> parseQuery(const std::string& s) {
    std::map<std::string, std::string> q; std::istringstream in(s); std::string part;
    while (std::getline(in, part, '&')) {
        if (part.empty()) continue;
        size_t e = part.find('=');
        q[urlDecode(part.substr(0, e))] = e == std::string::npos ? "" : urlDecode(part.substr(e + 1));
    }
    return q;
}

ParseResult parseRequest(const std::string& raw, Request& out) {
    size_t end = raw.find("\r\n\r\n");
    if (end == std::string::npos) return raw.size() > kMaxHeader ? ParseResult::Bad : ParseResult::Incomplete;
    out = Request();
    size_t eol = raw.find("\r\n");
    std::istringstream first(raw.substr(0, eol)); std::string target, version, extra;
    if (!(first >> out.method >> target >> version) || first >> extra || version.compare(0, 5, "HTTP/") != 0 || target[0] != '/') return ParseResult::Bad;
    size_t qm = target.find('?');
    out.path = decode(target.substr(0, qm), false);
    if (qm != std::string::npos) out.query = parseQuery(target.substr(qm + 1));
    for (size_t p = eol + 2; p < end;) {
        size_t e = raw.find("\r\n", p); std::string line = raw.substr(p, e - p); p = e + 2;
        size_t c = line.find(':'); if (c == std::string::npos) return ParseResult::Bad;
        std::string k = line.substr(0, c); for (char& ch : k) if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
        out.headers[k] = trim(line.substr(c + 1));
    }
    size_t len = 0;
    if (out.headers.count("content-length")) {
        const std::string& v = out.headers["content-length"];
        if (v.empty() || v.size() > 9) return ParseResult::Bad;
        for (char ch : v) { if (ch < '0' || ch > '9') return ParseResult::Bad; len = len * 10 + (ch - '0'); }
        if (len > kMaxBody) return ParseResult::Bad;
    }
    if (raw.size() < end + 4 + len) return ParseResult::Incomplete;
    out.body = raw.substr(end + 4, len);
    return ParseResult::Complete;
}

std::string serializeResponse(const Response& r) {
    const char* reason = r.status == 200 ? "OK" : r.status == 400 ? "Bad Request" : r.status == 401 ? "Unauthorized" : r.status == 403 ? "Forbidden"
                       : r.status == 404 ? "Not Found" : r.status == 409 ? "Conflict" : "Internal Server Error";
    return "HTTP/1.1 " + std::to_string(r.status) + " " + reason + "\r\nContent-Type: " + r.contentType + "\r\nContent-Length: " + std::to_string(r.body.size()) +
           "\r\nCache-Control: no-cache\r\nConnection: close\r\n\r\n" + r.body;
}

Response serveStatic(const std::string& root, const std::string& path) {
    Response r; r.status = 404; r.contentType = "text/plain; charset=utf-8"; r.body = "404 Not Found";
    if (path.find("..") != std::string::npos || path.find('\\') != std::string::npos || path.find('\0') != std::string::npos) return r;
    std::string file = path;
    size_t dot = path.find_last_of('.'), slash = path.find_last_of('/');
    if (dot == std::string::npos || (slash != std::string::npos && dot < slash)) file = "/index.html";
    std::ifstream in(root + file, std::ios::binary);
    if (!in) {
        if (!std::ifstream(root + "/index.html")) r.body = "Web front end not built: run \"npm run build\" in web/";
        return r;
    }
    std::ostringstream all; all << in.rdbuf(); r.body = all.str(); r.status = 200;
    std::string ext = file.substr(file.find_last_of('.'));
    r.contentType = ext == ".html" ? "text/html; charset=utf-8" : ext == ".js" ? "application/javascript; charset=utf-8" : ext == ".css" ? "text/css; charset=utf-8"
                  : ext == ".svg" ? "image/svg+xml" : ext == ".png" ? "image/png" : ext == ".jpg" ? "image/jpeg" : ext == ".ico" ? "image/x-icon" : ext == ".woff2" ? "font/woff2"
                  : ext == ".json" || ext == ".map" ? "application/json" : "application/octet-stream";
    return r;
}

// ======================= sockets =======================

namespace {
#ifdef _WIN32
using Socket = SOCKET;
const Socket kNoSocket = INVALID_SOCKET;
void closeSocket(Socket s) { closesocket(s); }
void setTimeout(Socket s, int option, int ms) { DWORD t = ms; setsockopt(s, SOL_SOCKET, option, reinterpret_cast<const char*>(&t), sizeof t); }
const size_t kMaxClients = 50;
#else
using Socket = int;
const Socket kNoSocket = -1;
void closeSocket(Socket s) { ::close(s); }
void setTimeout(Socket s, int option, int ms) { timeval t; t.tv_sec = ms / 1000; t.tv_usec = (ms % 1000) * 1000; setsockopt(s, SOL_SOCKET, option, &t, sizeof t); }
const size_t kMaxClients = 200;
#endif

struct Client { Socket fd; std::string in; std::chrono::steady_clock::time_point since; };

void reply(Socket fd, const Response& r, bool drain) {
    std::string s = serializeResponse(r);
    for (size_t sent = 0; sent < s.size();) {
        auto n = send(fd, s.data() + sent, int(s.size() - sent), 0);
        if (n <= 0) return;
        sent += size_t(n);
    }
    if (!drain) return;
    // The client is still sending: closing now would reset the connection before it reads our answer.
#ifdef _WIN32
    shutdown(fd, SD_SEND);
#else
    shutdown(fd, SHUT_WR);
#endif
    setTimeout(fd, SO_RCVTIMEO, 200);
    char buf[16384]; size_t total = 0;
    while (total < 8 * kMaxBody) { auto n = recv(fd, buf, sizeof buf, 0); if (n <= 0) break; total += size_t(n); }
}
}  // namespace

int runServer(int port, const std::function<Response(const Request&)>& handler) {
#ifdef _WIN32
    WSADATA wsa; if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) { std::cout << "Winsock 初始化失败\n"; return 1; }
#else
    std::signal(SIGPIPE, SIG_IGN);
#endif
    Socket ls = socket(AF_INET, SOCK_STREAM, 0);
    if (ls == kNoSocket) { std::cout << "无法创建 socket\n"; return 1; }
#ifndef _WIN32   // on Windows this option would let two servers share the port
    int yes = 1; setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
#endif
    sockaddr_in addr{}; addr.sin_family = AF_INET; addr.sin_port = htons(static_cast<unsigned short>(port)); addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(ls, reinterpret_cast<sockaddr*>(&addr), sizeof addr) != 0 || listen(ls, 64) != 0) {
        std::cout << "端口 " << port << " 被占用, 请用 --port 换一个端口。\n"; closeSocket(ls); return 1;
    }
    std::cout << "服务已启动 http://localhost:" << port << "  (Ctrl+C 停止)" << std::endl;

    // Browsers open spare connections and send nothing on them, so wait on all clients at once
    // instead of blocking on the first one.
    std::vector<Client> clients;
    for (;;) {
        fd_set rd; FD_ZERO(&rd);
        Socket top = ls;
        if (clients.size() < kMaxClients) FD_SET(ls, &rd);
        for (const Client& c : clients) { FD_SET(c.fd, &rd); if (c.fd > top) top = c.fd; }
        timeval tick; tick.tv_sec = 1; tick.tv_usec = 0;
        if (select(int(top) + 1, &rd, nullptr, nullptr, &tick) < 0) continue;
        auto now = std::chrono::steady_clock::now();
        std::vector<Client> keep;
        for (Client& c : clients) {
            if (!FD_ISSET(c.fd, &rd)) {
                if (now - c.since > std::chrono::seconds(15)) closeSocket(c.fd); else keep.push_back(std::move(c));
                continue;
            }
            char buf[16384]; auto n = recv(c.fd, buf, sizeof buf, 0);
            if (n <= 0) { closeSocket(c.fd); continue; }
            c.in.append(buf, size_t(n)); c.since = now;
            Request req; ParseResult p = parseRequest(c.in, req);
            if (p == ParseResult::Incomplete) { keep.push_back(std::move(c)); continue; }
            Response res;
            if (p == ParseResult::Bad) { res.status = 400; res.body = "{\"ok\":false,\"error\":\"请求格式错误\"}"; }
            else {
                try { res = handler(req); }
                catch (...) { res = Response(); res.status = 500; res.body = "{\"ok\":false,\"error\":\"服务器内部错误\"}"; }
            }
            reply(c.fd, res, p == ParseResult::Bad);
            closeSocket(c.fd);
        }
        clients.swap(keep);
        if (FD_ISSET(ls, &rd)) {
            Socket fd = accept(ls, nullptr, nullptr);
            if (fd != kNoSocket) {
#ifndef _WIN32
                if (fd >= FD_SETSIZE) { closeSocket(fd); continue; }
#endif
                setTimeout(fd, SO_SNDTIMEO, 5000);
                clients.push_back(Client{fd, "", now});
            }
        }
    }
}

}  // namespace web
