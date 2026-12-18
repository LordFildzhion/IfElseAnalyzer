#include "parser.h"

#include <algorithm>
#include <array>
#include <bitset>
#include <limits>
#include <utility>

namespace analysis {
namespace {
using S = Symbol;
using Rule = std::vector<S>;
using Rules = std::vector<Rule>;
constexpr auto count = static_cast<std::size_t>(S::Count);
constexpr auto firstNonterminal = static_cast<std::size_t>(S::IF);
constexpr std::size_t index(S s) { return static_cast<std::size_t>(s); }
bool terminal(S s) { return index(s) < firstNonterminal; }

// 1. Продукции грамматики (после лексической декомпозиции).
const auto grammar = [] {
    std::array<Rules, count> g;
    g[index(S::IF)] = {{S::If,S::LParen,S::C,S::RParen,S::B,S::Else,S::B}};
    g[index(S::B)] = {{S::LBrace,S::A,S::RBrace}};
    g[index(S::A)] = {{S::Id,S::Assign,S::E,S::Semicolon},{S::Cout,S::Shift,S::Str,S::Semicolon}};
    g[index(S::C)] = {{S::D,S::C1}};
    g[index(S::C1)] = {{S::Or,S::D,S::C1},{}};
    g[index(S::D)] = {{S::R,S::D1}};
    g[index(S::D1)] = {{S::And,S::R,S::D1},{}};
    g[index(S::R)] = {{S::E,S::OP,S::E}};
    g[index(S::OP)] = {{S::Greater},{S::Less},{S::GreaterEqual},{S::LessEqual},{S::Equal},{S::NotEqual}};
    g[index(S::E)] = {{S::T,S::E1}};
    g[index(S::E1)] = {{S::Plus,S::T,S::E1},{S::Minus,S::T,S::E1},{}};
    g[index(S::T)] = {{S::O,S::T1}};
    g[index(S::T1)] = {{S::Star,S::O,S::T1},{S::Slash,S::O,S::T1},{S::Mod,S::O,S::T1},{}};
    g[index(S::O)] = {{S::Id},{S::Num},{S::LParen,S::E,S::RParen}};
    return g;
}();

struct GrammarInfo {
    std::array<std::bitset<count>, count> first;
    std::array<bool, count> nullable{};
    std::array<bool, count> hasCompletion{};
    std::array<Rule, count> completion;

    GrammarInfo() {
        for (std::size_t i = 0; i < firstNonterminal; ++i) {
            first[i].set(i);
            hasCompletion[i] = true;
            completion[i] = {static_cast<S>(i)};
        }
        bool changed;
        do {
            changed = false;
            for (std::size_t i = firstNonterminal; i < count; ++i) {
                for (const auto& rule : grammar[i]) {
                    const auto old = first[i];
                    bool empty = true;
                    for (S s : rule) {
                        first[i] |= first[index(s)];
                        if (!nullable[index(s)]) { empty = false; break; }
                    }
                    if (first[i] != old) changed = true;
                    if (empty && !nullable[i]) { nullable[i] = true; changed = true; }
                    Rule q;
                    bool possible = true;
                    for (S s : rule) {
                        if (!hasCompletion[index(s)]) { possible = false; break; }
                        const auto& part = completion[index(s)];
                        q.insert(q.end(), part.begin(), part.end());
                    }
                    if (possible && (!hasCompletion[i] || q.size() < completion[i].size())) {
                        completion[i] = std::move(q);
                        hasCompletion[i] = true;
                        changed = true;
                    }
                }
            }
        } while (changed);
    }

    bool starts(const Rule& rule, S lookahead) const {
        for (S s : rule) {
            if (first[index(s)].test(index(lookahead))) return true;
            if (!nullable[index(s)]) break;
        }
        return false;
    }
    bool empty(const Rule& rule) const {
        return std::all_of(rule.begin(), rule.end(), [&](S s) { return nullable[index(s)]; });
    }
};
const GrammarInfo info;

std::string expectedName(S s) {
    if (s == S::O || s == S::E || s == S::T || s == S::R || s == S::C || s == S::D)
        return std::string(name(s)) + " (идентификатор, число или '(')";
    if (s == S::A) return "действие (присваивание или cout)";
    if (s == S::OP) return "операция сравнения (>, <, >=, <=, ==, !=)";
    return std::string("«") + name(s) + "»";
}
const char* example(S s) {
    if (s == S::Id) return "x";
    if (s == S::Num) return "0";
    if (s == S::Str) return "\"\"";
    return name(s);
}
} // namespace

const Parser::Rules& Parser::productions(Symbol symbol) { return grammar[index(symbol)]; }

AnalysisResult Parser::analyze(std::u16string_view source) {
    auto lex = Lexer{}.scan(source);
    input_ = std::move(lex.tokens);
    diagnostics_ = std::move(lex.diagnostics);
    pending_.clear();
    depth_ = 0;
    stopped_ = false;
    sequence({S::IF, S::End});
    std::stable_sort(diagnostics_.begin(), diagnostics_.end(), [](const auto& a, const auto& b) {
        if (a.position.line != b.position.line) return a.position.line < b.position.line;
        return a.position.column < b.position.column;
    });
    return {std::move(diagnostics_)};
}

// 2. Рекурсивный спуск с учётом остаточных символов активных продукций.
void Parser::sequence(const Rule& rule) {
    for (auto it = rule.rbegin(); it != rule.rend(); ++it) pending_.push_back(*it);
    for (std::size_t i = 0; i < rule.size() && !stopped_; ++i) {
        const auto next = pending_.back();
        pending_.pop_back();
        recognize(next);
    }
}

void Parser::recognize(Symbol s) {
    if (stopped_) return;
    if (terminal(s)) {
        if (input_.front().kind != s) recover(s);
        if (!stopped_) input_.pop_front();
        return;
    }
    if (++depth_ > 512) {
        diagnostics_.push_back({input_.front().position, "Превышена допустимая глубина рекурсивного разбора."});
        stopped_ = true;
        --depth_;
        return;
    }
    switch (s) {
    case S::IF: IF(); break; case S::B: B(); break; case S::A: A(); break;
    case S::C: C(); break; case S::C1: C1(); break; case S::D: D(); break; case S::D1: D1(); break;
    case S::R: R(); break; case S::OP: OP(); break;
    case S::E: E(); break; case S::E1: E1(); break; case S::T: T(); break; case S::T1: T1(); break; case S::O: O(); break;
    default: break;
    }
    --depth_;
}

void Parser::expand(Symbol s) {
    const auto& rules = productions(s);
    for (;;) {
        for (const auto& rule : rules) {
            if (info.starts(rule, input_.front().kind)) { sequence(rule); return; }
        }
        for (const auto& rule : rules) {
            if (info.empty(rule)) { sequence(rule); return; }
        }
        recover(s);
        if (stopped_) return;
    }
}

void Parser::IF() { expand(S::IF); }
void Parser::B()  { expand(S::B); }
void Parser::A()  { expand(S::A); }
void Parser::C()  { expand(S::C); }
void Parser::C1() { expand(S::C1); }
void Parser::D()  { expand(S::D); }
void Parser::D1() { expand(S::D1); }
void Parser::R()  { expand(S::R); }
void Parser::OP() { expand(S::OP); }
void Parser::E()  { expand(S::E); }
void Parser::E1() { expand(S::E1); }
void Parser::T()  { expand(S::T); }
void Parser::T1() { expand(S::T1); }
void Parser::O()  { expand(S::O); }

// 3. Нейтрализация по остаткам незавершённых кустов (метод Айронса).
void Parser::recover(Symbol expected) {
    const auto errorPosition = input_.front().position;
    std::string message = "Ожидалось: " + expectedName(expected) + "; получено: «" + name(input_.front().kind) + "».";
    Rule residual{expected};
    residual.insert(residual.end(), pending_.rbegin(), pending_.rend());
    std::size_t skipped = 0;
    std::size_t match = residual.size();
    while (!input_.empty()) {
        for (std::size_t k = 0; k < residual.size(); ++k) {
            if (info.first[index(residual[k])].test(index(input_.front().kind))) { match = k; break; }
        }
        if (match != residual.size()) break;
        if (input_.front().kind == S::End) break;
        input_.pop_front();
        ++skipped;
    }
    if (skipped) message += " Пропущено лексем: " + std::to_string(skipped) + ".";
    if (match == residual.size()) {
        diagnostics_.push_back({errorPosition, std::move(message)});
        stopped_ = true;
        return;
    }
    Rule q;
    for (std::size_t k = 0; k < match; ++k) {
        const auto& part = info.completion[index(residual[k])];
        q.insert(q.end(), part.begin(), part.end());
    }
    if (!q.empty()) {
        message += " Виртуально вставлено: ";
        for (std::size_t k = 0; k < q.size(); ++k) {
            if (k) message += ' ';
            message += example(q[k]);
        }
        message += '.';
        const auto position = input_.front().position;
        for (auto it = q.rbegin(); it != q.rend(); ++it) input_.push_front({*it, position, true});
    }
    diagnostics_.push_back({errorPosition, std::move(message)});
}
} // namespace analysis
