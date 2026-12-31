// Grade formula evaluator (Chapter 3: expression evaluation with two stacks).
// Example formula: "0.1*attend + 0.2*hw + 0.2*usual + 0.5*exam".
// toPostfix() shows the 后缀表达式 (逆波兰式), evaluate() uses the OS/NS two-stack method
// from the slides: operators wait on OS until one of lower or equal priority arrives.
#pragma once
#include <stdexcept>
#include <string>
#include "ds/HashMap.h"
#include "ds/SeqList.h"
#include "ds/Stack.h"

namespace core {

class Formula {
public:
    struct Token { int kind = 0; double num = 0; std::string name; char op = 0; };  // 0 num, 1 var, 2 op, 3 '(', 4 ')'

    explicit Formula(const std::string& text = "") { if (!text.empty()) parse(text); }

    void parse(const std::string& s) {
        text_ = s; toks_.clear();
        for (size_t i = 0; i < s.size();) {
            char c = s[i];
            if (c == ' ') { ++i; continue; }
            if ((c >= '0' && c <= '9') || c == '.') {
                size_t j = i; while (j < s.size() && ((s[j] >= '0' && s[j] <= '9') || s[j] == '.')) ++j;
                Token t; t.kind = 0; t.num = std::stod(s.substr(i, j - i)); toks_.push_back(t); i = j;
            } else if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_') {
                size_t j = i; while (j < s.size() && ((s[j] >= 'a' && s[j] <= 'z') || (s[j] >= 'A' && s[j] <= 'Z') || s[j] == '_')) ++j;
                Token t; t.kind = 1; t.name = s.substr(i, j - i); toks_.push_back(t); i = j;
            } else if (c == '+' || c == '-' || c == '*' || c == '/') { Token t; t.kind = 2; t.op = c; toks_.push_back(t); ++i; }
            else if (c == '(') { Token t; t.kind = 3; toks_.push_back(t); ++i; }
            else if (c == ')') { Token t; t.kind = 4; toks_.push_back(t); ++i; }
            else throw std::invalid_argument(std::string("bad character in formula: ") + c);
        }
    }
    const std::string& text() const { return text_; }

    // 中缀 → 后缀 with the operator stack.
    std::string toPostfix() const {
        std::string out; ds::LinkedStack<Token> os;
        for (const Token& t : toks_) {
            if (t.kind == 0) out += fmt(t.num) + " ";
            else if (t.kind == 1) out += t.name + " ";
            else if (t.kind == 3) os.push(t);
            else if (t.kind == 4) { while (!os.empty() && os.top().kind != 3) out += std::string(1, os.pop().op) + " "; if (!os.empty()) os.pop(); }
            else { while (!os.empty() && os.top().kind == 2 && prec(os.top().op) >= prec(t.op)) out += std::string(1, os.pop().op) + " "; os.push(t); }
        }
        while (!os.empty()) out += std::string(1, os.pop().op) + " ";
        return out;
    }

    // Two-stack evaluation (NS = numbers, OS = operators). Unknown variables count as 0.
    double evaluate(const ds::HashMap<double>& vars) const {
        ds::LinkedStack<double> ns; ds::LinkedStack<char> os;
        auto apply = [&]() {
            char op = os.pop();
            if (ns.size() < 2) throw std::runtime_error("malformed formula");
            double b = ns.pop(), a = ns.pop();
            ns.push(op == '+' ? a + b : op == '-' ? a - b : op == '*' ? a * b : (b == 0 ? 0 : a / b));
        };
        for (const Token& t : toks_) {
            if (t.kind == 0) ns.push(t.num);
            else if (t.kind == 1) { double* v = vars.get(t.name); ns.push(v ? *v : 0.0); }
            else if (t.kind == 3) os.push('(');
            else if (t.kind == 4) { while (!os.empty() && os.top() != '(') apply(); if (!os.empty()) os.pop(); }
            else { while (!os.empty() && os.top() != '(' && prec(os.top()) >= prec(t.op)) apply(); os.push(t.op); }
        }
        while (!os.empty()) apply();
        if (ns.size() != 1) throw std::runtime_error("malformed formula");
        return ns.pop();
    }

private:
    static int prec(char op) { return (op == '*' || op == '/') ? 2 : 1; }
    static std::string fmt(double x) { std::string s = std::to_string(x); while (s.size() > 1 && s.back() == '0') s.pop_back(); if (s.back() == '.') s.pop_back(); return s; }
    std::string text_;
    ds::SeqList<Token> toks_;
};

}  // namespace core
