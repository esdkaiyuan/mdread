#pragma once

#include <QWidget>

class QPaintEvent;
class QResizeEvent;

namespace mdread {

class MarkdownEditor;

/**
 * LineNumberArea - Gutter widget showing line numbers beside the editor.
 */
class LineNumberArea : public QWidget
{
    Q_OBJECT

public:
    explicit LineNumberArea(MarkdownEditor *editor);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    MarkdownEditor *m_editor;
};

} // namespace mdread
