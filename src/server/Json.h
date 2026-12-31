// Minimal JSON writer and reader for the web API (no third-party library).
#pragma once
#include <string>
#include <vector>

namespace web {

std::string jsonEscape(const std::string& s);   // UTF-8 passes through unchanged

// Commas are inserted automatically: w.beginObject().key("a").integer(1).endObject().take()
class JsonWriter {
public:
    JsonWriter& beginObject() { return open('{'); }
    JsonWriter& endObject() { return close('}'); }
    JsonWriter& beginArray() { return open('['); }
    JsonWriter& endArray() { return close(']'); }
    JsonWriter& key(const std::string& k);
    JsonWriter& str(const std::string& s) { return value("\"" + jsonEscape(s) + "\""); }
    JsonWriter& num(double x);                  // NaN and infinity become null
    JsonWriter& integer(long long x) { return value(std::to_string(x)); }
    JsonWriter& boolean(bool b) { return value(b ? "true" : "false"); }
    JsonWriter& null() { return value("null"); }
    JsonWriter& raw(const std::string& json) { return value(json); }
    std::string take() { return std::move(out_); }

private:
    void comma();
    JsonWriter& open(char c);
    JsonWriter& close(char c);
    JsonWriter& value(const std::string& text);
    std::string out_;
    std::vector<bool> first_;                   // per open bracket: nothing written inside yet
    bool afterKey_ = false;
};

class JsonValue {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    // On bad input returns Null and sets *error; on success *error is empty.
    static JsonValue parse(const std::string& text, std::string* error);

    Type type() const { return type_; }
    bool isNumber() const { return type_ == Type::Number; }
    bool has(const std::string& k) const { return find(k) != nullptr; }
    const JsonValue& operator[](const std::string& k) const;    // missing -> Null
    const JsonValue& at(size_t i) const;
    size_t size() const { return items_.size(); }
    bool asBool(bool def = false) const { return type_ == Type::Bool ? bool_ : def; }
    std::string asString(const std::string& def = "") const;    // numbers are converted to text
    double asNumber(double def) const;                          // "85" is accepted, "abc" gives def

private:
    friend class JsonParser;
    const JsonValue* find(const std::string& k) const;
    Type type_ = Type::Null;
    bool bool_ = false;
    double num_ = 0;
    std::string str_;
    std::vector<std::string> keys_;             // Object: keys_[i] names items_[i]
    std::vector<JsonValue> items_;
};

}  // namespace web
