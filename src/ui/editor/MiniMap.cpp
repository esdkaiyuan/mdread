#include "MiniMap.h"
#include "MarkdownEditor.h"
#include <QScrollBar>
#include <QMouseEvent>
#include <QPainter>

namespace mdread {

MiniMap::MiniMap(MarkdownEditor *editor, QWidget *parent)
    : QPlainTextEdit(parent), m_editor(editor)
{
    setReadOnly(true);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setTextInteractionFlags(Qt::NoTextInteraction);
    setFixedWidth(120);
    setFont(QFont(editor->font().family(), 2));
    setWordWrapMode(QTextOption::NoWrap);
    setLineWrapMode(NoWrap);
    setFrameStyle(QFrame::NoFrame);
    setCursor(Qt::PointingHandCursor);

    connect(m_editor, &QPlainTextEdit::textChanged, this, &MiniMap::syncFromEditor);
}

void MiniMap::syncFromEditor()
{
    setPlainText(m_editor->toPlainText());
}

void MiniMap::mousePressEvent(QMouseEvent *event)
{
    scrollEditorTo(event->pos().y());
}

void MiniMap::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton)
        scrollEditorTo(event->pos().y());
}

void MiniMap::scrollEditorTo(int y)
{
    double ratio = static_cast<double>(y) / height();
    int maxScroll = m_editor->verticalScrollBar()->maximum();
    m_editor->verticalScrollBar()->setValue(static_cast<int>(ratio * maxScroll));
}

void MiniMap::paintEvent(QPaintEvent *event)
{
    QPlainTextEdit::paintEvent(event);

    // Draw viewport indicator
    QPainter painter(viewport());
    painter.setOpacity(0.15);
    painter.setBrush(QColor("#2b579a"));

    int editorMax = m_editor->verticalScrollBar()->maximum();
    if (editorMax <= 0) return;

    double ratio = static_cast<double>(m_editor->verticalScrollBar()->value()) / editorMax;
    int visibleLines = m_editor->viewport()->height() / m_editor->fontMetrics().height();
    int totalLines = m_editor->blockCount();
    if (totalLines <= 0) return;

    double viewportRatio = static_cast<double>(visibleLines) / totalLines;
    int rectY = static_cast<int>(ratio * height());
    int rectH = qMax(20, static_cast<int>(viewportRatio * height()));

    painter.drawRect(0, rectY, width(), rectH);
}

} // namespace mdread
