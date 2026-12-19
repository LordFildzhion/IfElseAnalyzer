#include "IfElseLexer.h"
#include "IfElseParser.h"
#include "antlrerrorlistener.h"
#include "antlranalyzer.h"

namespace analysis {

AntlrResult AntlrAnalyzer::analyze(
    const QString &source
) const
{
    AntlrResult result;
    AntlrErrorListener listener(result.diagnostics);

    antlr4::ANTLRInputStream input(
        source.toStdString()
    );

    IfElseLexer lexer(&input);

    lexer.removeErrorListeners();
    lexer.addErrorListener(&listener);

    antlr4::CommonTokenStream tokens(&lexer);

    IfElseParser parser(&tokens);

    parser.removeErrorListeners();
    parser.addErrorListener(&listener);

    auto *tree = parser.program();

    if (tree != nullptr) {
        result.parseTree = QString::fromStdString(
            tree->toStringTree(&parser)
        );
    }

    return result;
}

}