#include "MiniMap.h"
#include "ui/DesignTokens.h"
#include "MarkdownEditor.h"
#include "core/theme/ThemeManager.h"
#include <QScrollBar>
#include <QMouseEvent>
#include <QTimer>
#include <QPainter>

namespace mdread {

MiniMap::MiniMap(MarkdownEditor *editor, QWidget *parent)
    : QPlainTextEdit(parent), m_editor(editor)
{
    setReadOnly(true);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setTextInteractionFlags(Qt::NoTextInteraction);
    setFixedWidth(tokens::MiniMapWidth);
    setFont(QFont(editor->font().family(), 2));
    setWordWrapMode(QTextOption::NoWrap);
    setLineWrapMode(NoWrap);
    setFrameStyle(QFrame::NoFrame);
    setCursor(Qt::PointingHandCursor);

    // Debounced content sync to stay smooth on large documents
    m_syncTimer = new QTimer(this);
    m_syncTimer->setSingleShot(true);
    m_syncTimer->setInterval(200);
    connect(m_syncTimer, &QTimer::timeout, this, &MiniMap::syncFromEditor);
    connect(m_editor, &QPlainTextEdit::textChanged, this, [this]() { m_syncTimer->start(); });

    syncFromEditor();
}

void MiniMap::syncFromEditor()
{
    setPlainText(m_editor->toPlainText());
    syncViewport();
}

void MiniMap::syncViewport()
{
    auto *esb = m_editor->verticalScrollBar();
    auto *msb = verticalScrollBar();
    if (esb->maximum() > 0)
        msb->setValue(qRound(static_cast<double>(esb->value()) / esb->maximum() * msb->maximum()));
    viewport()->update();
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
    painter.setBrush(ThemeManager::instance().colorScheme().accentColor);
    painter.setPen(Qt::NoPen);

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
