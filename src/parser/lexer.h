#pragma once

#include <deque>
#include <string>
#include <string_view>
#include <vector>

namespace analysis {

enum class Symbol {
    End, Unknown, If, Else, Cout, Id, Num, Str,
    LParen, RParen, LBrace, RBrace, Semicolon, Assign, Shift,
    Greater, Less, GreaterEqual, LessEqual, Equal, NotEqual,
    Plus, Minus, Star, Slash, Mod, And, Or,
    IF, B, A, C, C1, D, D1, R, OP, E, E1, T, T1, O, Count
};

struct Position {
    int line = 1;
    int column = 1;
};

struct Diagnostic {
    Position position;
    std::string message;
};

struct Token {
    Symbol kind;
    Position position;
    bool synthetic = false;
};

struct LexResult {
    std::deque<Token> tokens;
    std::vector<Diagnostic> diagnostics;
};

class Lexer {
public:
    LexResult scan(std::u16string_view source) const;
};

const char* name(Symbol symbol);

} // namespace analysis
