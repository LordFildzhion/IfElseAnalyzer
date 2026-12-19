#pragma once

#include <antlr4-runtime.h>

#include "core/diagnostic.h"

#include <QList>

namespace analysis {

class AntlrErrorListener final
    : public antlr4::BaseErrorListener
{
public:
    explicit AntlrErrorListener(
        QList<::Diagnostic> &diagnostics
    ) : diagnostics_(diagnostics)
    {
    }

    void syntaxError(
        antlr4::Recognizer *,
        antlr4::Token *,
        size_t line,
        size_t column,
        const std::string &message,
        std::exception_ptr
    ) override
    {
        diagnostics_.append(::Diagnostic{
            static_cast<int>(line),
            static_cast<int>(column + 1),
            QString::fromStdString(message)
        });
    }

private:
    QList<::Diagnostic> &diagnostics_;
};

}