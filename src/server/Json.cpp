#include "server/Json.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

namespace web {

// ======================= writer =======================

std::string jsonEscape(const std::string& s) {
    std::string o;
    for (unsigned char c : s) {
        if (c == '"') o += "\\\"";
        else if (c == '\\') o += "\\\\";
        else if (c == '\n') o += "\\n";
        else if (c == '\t') o += "\\t";
        else if (c == '\r') o += "\\r";
        else if (c < 0x20) { char b[8]; std::snprintf(b, sizeof b, "\\u%04x", c); o += b; }
        else o += char(c);
    }
    return o;
}

void JsonWriter::comma() {
    if (afterKey_) { afterKey_ = false; return; }
    if (first_.empty()) return;
    if (first_.back()) first_.back() = false; else out_ += ',';
}
JsonWriter& JsonWriter::open(char c) { comma(); out_ += c; first_.push_back(true); return *this; }
JsonWriter& JsonWriter::close(char c) { out_ += c; first_.pop_back(); return *this; }
JsonWriter& JsonWriter::value(const std::string& text) { comma(); out_ += text; return *this; }
JsonWriter& JsonWriter::key(const std::string& k) { comma(); out_ += "\"" + jsonEscape(k) + "\":"; afterKey_ = true; return *this; }
JsonWriter& JsonWriter::num(double x) {
    if (!std::isfinite(x)) return null();
    char b[40]; std::snprintf(b, sizeof b, "%.10g", x);
    return value(b);
}

// ======================= reader (recursive descent) =======================

class JsonParser {
public:
    explicit JsonParser(const std::string& s) : s_(s) {}
    JsonValue document() {
        JsonValue v = value(0);
        space();
        if (i_ != s_.size()) fail("trailing text");
        return v;
    }

private:
    [[noreturn]] void fail(const char* why) const { throw std::runtime_error(std::string(why) + " at " + std::to_string(i_)); }
    void space() { while (i_ < s_.size() && (s_[i_] == ' ' || s_[i_] == '\t' || s_[i_] == '\n' || s_[i_] == '\r')) ++i_; }
    bool take(char c) { space(); if (i_ < s_.size() && s_[i_] == c) { ++i_; return true; } return false; }
    void word(const std::string& w) { if (s_.compare(i_, w.size(), w) != 0) fail("bad literal"); i_ += w.size(); }

    JsonValue value(int depth) {
        if (depth > 32) fail("too deep");
        space();
        if (i_ >= s_.size()) fail("unexpected end");
        JsonValue v; char c = s_[i_];
        if (c == '{') {
            ++i_; v.type_ = JsonValue::Type::Object;
            if (take('}')) return v;
            do {
                space(); if (i_ >= s_.size() || s_[i_] != '"') fail("expected key");
                v.keys_.push_back(string());
                if (!take(':')) fail("expected ':'");
                v.items_.push_back(value(depth + 1));
            } while (take(','));
            if (!take('}')) fail("expected '}'");
        } else if (c == '[') {
            ++i_; v.type_ = JsonValue::Type::Array;
            if (take(']')) return v;
            do v.items_.push_back(value(depth + 1)); while (take(','));
            if (!take(']')) fail("expected ']'");
        } else if (c == '"') { v.type_ = JsonValue::Type::String; v.str_ = string(); }
        else if (c == 't') { word("true"); v.type_ = JsonValue::Type::Bool; v.bool_ = true; }
        else if (c == 'f') { word("false"); v.type_ = JsonValue::Type::Bool; }
        else if (c == 'n') word("null");
        else if (c == '-' || (c >= '0' && c <= '9')) {
            size_t j = i_; while (j < s_.size() && (std::string("+-.eE").find(s_[j]) != std::string::npos || (s_[j] >= '0' && s_[j] <= '9'))) ++j;
            std::string t = s_.substr(i_, j - i_); char* end = nullptr;
            v.num_ = std::strtod(t.c_str(), &end);
            if (*end || !std::isfinite(v.num_)) fail("bad number");
            v.type_ = JsonValue::Type::Number; i_ = j;
        } else fail("unexpected character");
        return v;
    }
    unsigned hex4() {
        if (i_ + 4 > s_.size()) fail("bad \\u");
        unsigned x = 0;
        for (int k = 0; k < 4; ++k) {
            char c = s_[i_++]; x <<= 4;
            if (c >= '0' && c <= '9') x += c - '0'; else if (c >= 'a' && c <= 'f') x += c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') x += c - 'A' + 10; else fail("bad \\u");
        }
        return x;
    }
    static void utf8(std::string& o, unsigned x) {
        if (x < 0x80) o += char(x);
        else if (x < 0x800) { o += char(0xC0 | (x >> 6)); o += char(0x80 | (x & 63)); }
        else if (x < 0x10000) { o += char(0xE0 | (x >> 12)); o += char(0x80 | ((x >> 6) & 63)); o += char(0x80 | (x & 63)); }
        else { o += char(0xF0 | (x >> 18)); o += char(0x80 | ((x >> 12) & 63)); o += char(0x80 | ((x >> 6) & 63)); o += char(0x80 | (x & 63)); }
    }
    std::string string() {
        std::string o; ++i_;
        for (;;) {
            if (i_ >= s_.size()) fail("unterminated string");
            char c = s_[i_++];
            if (c == '"') return o;
            if (c != '\\') { o += c; continue; }
            if (i_ >= s_.size()) fail("unterminated string");
            char e = s_[i_++];
            switch (e) {
                case 'n': o += '\n'; break; case 't': o += '\t'; break; case 'r': o += '\r'; break;
                case 'b': o += '\b'; break; case 'f': o += '\f'; break;
                case '"': case '\\': case '/': o += e; break;
                case 'u': {
                    unsigned x = hex4();
                    if (x >= 0xD800 && x < 0xDC00) {      // surrogate pair
                        if (s_.compare(i_, 2, "\\u") != 0) fail("bad surrogate");
                        i_ += 2; unsigned y = hex4();
                        if (y < 0xDC00 || y > 0xDFFF) fail("bad surrogate");
                        x = 0x10000 + ((x - 0xD800) << 10) + (y - 0xDC00);
                    } else if (x >= 0xDC00 && x < 0xE000) fail("bad surrogate");
                    utf8(o, x); break;
                }
                default: fail("bad escape");
            }
        }
    }
    const std::string& s_;
    size_t i_ = 0;
};

JsonValue JsonValue::parse(const std::string& text, std::string* error) {
    try { if (error) error->clear(); return JsonParser(text).document(); }
    catch (const std::exception& e) { if (error) *error = e.what(); return JsonValue(); }
}

static const JsonValue& nullValue() { static const JsonValue v; return v; }
const JsonValue* JsonValue::find(const std::string& k) const {
    for (size_t i = keys_.size(); i-- > 0;) if (keys_[i] == k) return &items_[i];
    return nullptr;
}
const JsonValue& JsonValue::operator[](const std::string& k) const { const JsonValue* v = find(k); return v ? *v : nullValue(); }
const JsonValue& JsonValue::at(size_t i) const { return i < items_.size() ? items_[i] : nullValue(); }

std::string JsonValue::asString(const std::string& def) const {
    if (type_ == Type::String) return str_;
    if (type_ == Type::Number) { char b[40]; std::snprintf(b, sizeof b, "%.10g", num_); return b; }
    return def;
}
double JsonValue::asNumber(double def) const {
    if (type_ == Type::Number) return num_;
    if (type_ == Type::String && !str_.empty()) {
        char* end = nullptr; double x = std::strtod(str_.c_str(), &end);
        if (!*end && std::isfinite(x)) return x;
    }
    return def;
}

}  // namespace web
