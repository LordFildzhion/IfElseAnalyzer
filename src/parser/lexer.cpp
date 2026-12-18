#include "lexer.h"

#include <algorithm>
#include <array>

namespace analysis {
namespace {
using S = Symbol;

bool letter(char16_t c) {
    return (c >= u'a' && c <= u'z') || (c >= u'A' && c <= u'Z') || c == u'_';
}
bool digit(char16_t c) { return c >= u'0' && c <= u'9'; }
bool russian(char16_t c) {
    return (c >= u'А' && c <= u'Я') || (c >= u'а' && c <= u'я') || c == u'Ё' || c == u'ё';
}
bool space(char16_t c) { return c == u' ' || c == u'\t' || c == u'\n' || c == u'\r'; }
bool stringChar(char16_t c) {
    return letter(c) || digit(c) || russian(c) || std::u16string_view(u" .,!?:-+=()").find(c) != std::u16string_view::npos;
}
bool keyword(std::u16string_view s) {
    static constexpr std::u16string_view words[] = {
        u"alignas",u"alignof",u"and",u"and_eq",u"asm",u"auto",u"bitand",u"bitor",u"bool",u"break",u"case",u"catch",u"char",u"char16_t",u"char32_t",u"class",u"compl",u"const",u"constexpr",u"const_cast",u"continue",u"decltype",u"default",u"delete",u"do",u"double",u"dynamic_cast",u"else",u"enum",u"explicit",u"export",u"extern",u"false",u"float",u"for",u"friend",u"goto",u"if",u"inline",u"int",u"long",u"mutable",u"namespace",u"new",u"noexcept",u"not",u"not_eq",u"nullptr",u"operator",u"or",u"or_eq",u"private",u"protected",u"public",u"register",u"reinterpret_cast",u"return",u"short",u"signed",u"sizeof",u"static",u"static_assert",u"static_cast",u"struct",u"switch",u"template",u"this",u"thread_local",u"throw",u"true",u"try",u"typedef",u"typeid",u"typename",u"union",u"unsigned",u"using",u"virtual",u"void",u"volatile",u"wchar_t",u"while",u"xor",u"xor_eq"
    };
    return std::find(std::begin(words), std::end(words), s) != std::end(words);
}
} // namespace

const char* name(Symbol s) {
    static constexpr const char* names[] = {
        "конец текста", "недопустимая лексема", "if", "else", "cout", "идентификатор", "число", "строковый литерал",
        "(", ")", "{", "}", ";", "=", "<<", ">", "<", ">=", "<=", "==", "!=", "+", "-", "*", "/", "%", "&&", "||",
        "условный оператор IF", "блок B", "действие A", "условие C", "продолжение C1", "конъюнкция D", "продолжение D1", "сравнение R", "операция сравнения OP", "выражение E", "продолжение E1", "терм T", "продолжение T1", "операнд O"
    };
    return names[static_cast<unsigned>(s)];
}

LexResult Lexer::scan(std::u16string_view source) const {
    LexResult result;
    std::size_t i = 0;
    Position pos;
    auto take = [&] {
        const auto c = source[i++];
        if (c == u'\r') { ++pos.line; pos.column = 1; }
        else if (c == u'\n') {
            if (i < 2 || source[i - 2] != u'\r') ++pos.line;
            pos.column = 1;
        } else ++pos.column;
    };
    auto emit = [&](S s, Position start) { result.tokens.push_back({s, start}); };
    auto error = [&](Position start, const char* message) { result.diagnostics.push_back({start, message}); };

    while (i < source.size()) {
        const auto c = source[i];
        const auto start = pos;
        if (space(c)) { take(); continue; }
        if (letter(c)) {
            const auto begin = i;
            do { take(); } while (i < source.size() && (letter(source[i]) || digit(source[i])));
            const auto word = source.substr(begin, i - begin);
            if (word == u"if") emit(S::If, start);
            else if (word == u"else") emit(S::Else, start);
            else if (word == u"cout") emit(S::Cout, start);
            else if (keyword(word)) {
                error(start, "Зарезервированное слово не допускается в этой грамматике.");
                emit(S::Unknown, start);
            } else emit(S::Id, start);
            continue;
        }
        if (digit(c)) {
            do { take(); } while (i < source.size() && digit(source[i]));
            if (i < source.size() && letter(source[i])) {
                do { take(); } while (i < source.size() && (letter(source[i]) || digit(source[i])));
                error(start, "Недопустимая числовая константа или идентификатор, начинающийся с цифры.");
                emit(S::Unknown, start);
            } else emit(S::Num, start);
            continue;
        }
        if (c == u'"') {
            take();
            while (i < source.size() && source[i] != u'"' && source[i] != u'\n' && source[i] != u'\r') {
                if (!stringChar(source[i])) error(pos, "Недопустимый символ строкового литерала.");
                take();
            }
            if (i < source.size() && source[i] == u'"') take();
            else error(pos, "Ожидалась закрывающая кавычка строки.");
            emit(S::Str, start);
            continue;
        }
        const auto next = i + 1 < source.size() ? source[i + 1] : char16_t{};
        S kind = S::Unknown;
        bool pair = true;
        if (c == u'<' && next == u'<') kind = S::Shift;
        else if (c == u'>' && next == u'=') kind = S::GreaterEqual;
        else if (c == u'<' && next == u'=') kind = S::LessEqual;
        else if (c == u'=' && next == u'=') kind = S::Equal;
        else if (c == u'!' && next == u'=') kind = S::NotEqual;
        else if (c == u'&' && next == u'&') kind = S::And;
        else if (c == u'|' && next == u'|') kind = S::Or;
        else {
            pair = false;
            switch (c) {
            case u'(': kind = S::LParen; break;
            case u')': kind = S::RParen; break;
            case u'{': kind = S::LBrace; break;
            case u'}': kind = S::RBrace; break;
            case u';': kind = S::Semicolon; break;
            case u'=': kind = S::Assign; break;
            case u'>': kind = S::Greater; break;
            case u'<': kind = S::Less; break;
            case u'+': kind = S::Plus; break;
            case u'-': kind = S::Minus; break;
            case u'*': kind = S::Star; break;
            case u'/': kind = S::Slash; break;
            case u'%': kind = S::Mod; break;
            default: break;
            }
        }
        take();
        if (pair) take();
        if (kind == S::Unknown) error(start, "Недопустимый символ или неполный составной оператор.");
        emit(kind, start);
    }
    emit(S::End, pos);
    return result;
}
} // namespace analysis
