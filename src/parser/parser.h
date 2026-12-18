#pragma once

#include "lexer.h"

namespace analysis {

struct AnalysisResult {
    std::vector<Diagnostic> diagnostics;
    bool ok() const { return diagnostics.empty(); }
};

class Parser {
public:
    AnalysisResult analyze(std::u16string_view source);

private:
    using Rule = std::vector<Symbol>;
    using Rules = std::vector<Rule>;
    static const Rules& productions(Symbol symbol);
    void recognize(Symbol symbol);
    void sequence(const Rule& rule);
    void expand(Symbol symbol);
    void recover(Symbol expected);
    void IF(); void B(); void A();
    void C(); void C1(); void D(); void D1(); void R(); void OP();
    void E(); void E1(); void T(); void T1(); void O();

    std::deque<Token> input_;
    std::vector<Symbol> pending_;
    std::vector<Diagnostic> diagnostics_;
    std::size_t depth_ = 0;
    bool stopped_ = false;
};

} // namespace analysis
