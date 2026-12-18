#include "parser.h"

#include <iostream>
#include <random>
#include <string>
#include <vector>

int main() {
    using analysis::Parser;
    struct Test { const char* name; std::u16string text; bool valid; };
    const std::vector<Test> tests = {
        {"report 1", u"if (a > 0) { x = 1; } else { x = 0; }", true},
        {"report 2", u"if (a == b || c < 0) { c = a; } else { c = b; }", true},
        {"report 3", u"if (n % 2 == 0 && n > 0) { result = 1; } else { result = 0; }", true},
        {"no spaces", u"if(a>0){x=1;}else{x=0;}", true},
        {"spaces CRLF", u"\tif\r\n(a >= 0)\t{ x = 1; }\r\nelse { x = 0; }", true},
        {"strings", u"if(n!=0){cout << \"Привет мир!\";}else{cout<<\"\";}", true},
        {"nested expressions", u"if((a+b)*c<=d/2||x-y!=0&&z>=1){result_1=(a+b)*(c-2)%3;}else{x=0;}", true},
        {"missing parenthesis", u"if(a>0 {x=1;}else{x=0;}", false},
        {"missing else", u"if(a>0){x=1;}{x=0;}", false},
        {"no braces", u"if(a>0)x=1;else x=0;", false},
        {"missing semicolon", u"if(a>0){x=1}else{x=0;}", false},
        {"missing operand", u"if(a>0){x=1+;}else{x=0;}", false},
        {"split keyword", u"i f(a>0){x=1;}else{x=0;}", false},
        {"split operator", u"if(a > = 0){x=1;}else{x=0;}", false},
        {"split logic", u"if(a>0 & & b>0){x=1;}else{x=0;}", false},
        {"invalid identifier", u"if(a>0){2x=1;}else{x=0;}", false},
        {"keyword as identifier", u"if(a>0){int=1;}else{x=0;}", false},
        {"unfinished string", u"if(a>0){cout<<\"abc\n;}else{x=0;}", false},
        {"missing relation", u"if(a){x=1;}else{x=0;}", false},
        {"empty block", u"if(a>0){}else{x=0;}", false},
        {"nested if not in grammar", u"if(a>0){if(b>0){x=1;}else{x=2;}}else{x=0;}", false},
        {"extra action", u"if(a>0){x=1;y=2;}else{x=0;}", false},
        {"extra text", u"if(a>0){x=1;}else{x=0;} x=1;", false},
        {"empty input", u"", false},
        {"bad string char", u"if(a>0){cout<<\"@\";}else{x=0;}", false},
        {"unary minus excluded", u"if(a>-1){x=1;}else{x=0;}", false}
    };
    Parser parser;
    int failed = 0;
    for (const auto& t : tests) {
        auto result = parser.analyze(t.text);
        if (result.ok() != t.valid) { std::cerr << "FAIL: " << t.name << '\n'; ++failed; }
    }
    const auto errors = parser.analyze(u"if (a > 0\n{ x = 1 }\nelse { x = ; }");
    if (errors.diagnostics.size() < 3 || errors.diagnostics.front().position.line != 2 || errors.diagnostics.front().position.column != 1) {
        std::cerr << "FAIL: multi-error recovery / position\n"; ++failed;
    }
    for (const auto& e : errors.diagnostics) std::cout << e.position.line << ':' << e.position.column << ' ' << e.message << '\n';
    std::mt19937 rng(42);
    const std::u16string alphabet = u"ifelsecoutx123<>=!&|+-*/%{}();\" \n@";
    for (int i = 0; i < 3000; ++i) {
        std::u16string input;
        for (unsigned j = 0, n = rng() % 128; j < n; ++j) input += alphabet[rng() % alphabet.size()];
        (void)parser.analyze(input);
    }
    std::cout << tests.size() << " grammar cases, multi-error recovery, 3000 randomized inputs. Failures: " << failed << '\n';
    return failed != 0;
}
