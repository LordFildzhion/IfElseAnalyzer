#pragma once

#include <QFileInfo>
#include <QMimeData>
#include <QString>
#include <QUrl>

namespace FileDrop {
inline QString localFilePath(const QMimeData &mimeData)
{
    const auto urls = mimeData.urls();
    if (urls.size() != 1 || !urls.first().isLocalFile()) {
        return {};
    }
    const QString path = urls.first().toLocalFile();
    return QFileInfo(path).isFile() ? path : QString{};
}
}
