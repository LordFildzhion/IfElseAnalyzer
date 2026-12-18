#pragma once

#include <QPlainTextEdit>

class QDragEnterEvent;
class QDragMoveEvent;
class QDropEvent;
class QEvent;
class QPaintEvent;
class QResizeEvent;
class QWidget;
class QWheelEvent;

class CodeEditor final : public QPlainTextEdit
{
    Q_OBJECT

public:
    static constexpr int MinimumFontPointSize = 6;
    static constexpr int MaximumFontPointSize = 48;
    static constexpr int DefaultFontPointSize = 11;

    explicit CodeEditor(QWidget *parent = nullptr);

    [[nodiscard]] bool goToPosition(int line, int column);
    [[nodiscard]] int fontPointSize() const;

public slots:
    void deleteSelectionOrNextCharacter();
    void setFontPointSize(int size);
    void increaseFontSize();
    void decreaseFontSize();
    void resetFontSize();

signals:
    void fileOpenRequested(const QString &path);
    void fontPointSizeChanged(int size);

protected:
    void changeEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    class LineNumberArea;

    void paintLineNumberArea(QPaintEvent *event);
    void updateLineNumberAreaWidth();
    void updateLineNumberAreaGeometry();
    void updateLineNumberArea(const QRect &rect, int dy);
    void updateTabStopDistance();
    void highlightCurrentLine();
    [[nodiscard]] int lineNumberAreaWidth() const;

    LineNumberArea *const lineNumberArea_;
    int wheelZoomRemainder_ = 0;
};
