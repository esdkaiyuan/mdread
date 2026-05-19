#include "LineNumberArea.h"
#include "MarkdownEditor.h"

namespace mdread {

LineNumberArea::LineNumberArea(MarkdownEditor *editor)
    : QWidget(editor), m_editor(editor)
{
}

QSize LineNumberArea::sizeHint() const
{
    return QSize(m_editor->lineNumberAreaWidth(), 0);
}

void LineNumberArea::paintEvent(QPaintEvent *event)
{
    m_editor->lineNumberAreaPaintEvent(event);
}

} // namespace mdread
