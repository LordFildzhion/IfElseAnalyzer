#pragma once

#include "core/diagnostic.h"

#include <QList>
#include <QString>

namespace analysis {

    struct AntlrResult
    {
        QList<::Diagnostic> diagnostics;
        QString parseTree;

        [[nodiscard]] bool ok() const noexcept
        {
            return diagnostics.isEmpty();
        }
    };

    class AntlrAnalyzer final
    {
    public:
        [[nodiscard]] AntlrResult analyze(
            const QString &source
        ) const;
    };

}