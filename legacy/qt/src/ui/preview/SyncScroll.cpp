#include "SyncScroll.h"
#include "ui/editor/MarkdownEditor.h"
#include "ui/preview/PreviewPanel.h"
#include <QScrollBar>

namespace mdread {

SyncScroll::SyncScroll(MarkdownEditor *editor, PreviewPanel *preview, QObject *parent)
    : QObject(parent), m_editor(editor), m_preview(preview)
{
    connect(m_editor->verticalScrollBar(), &QScrollBar::valueChanged,
            this, &SyncScroll::onEditorScrolled);
    connect(m_preview, &PreviewPanel::scrollPositionChanged,
            this, &SyncScroll::onPreviewScrolled);
}

void SyncScroll::setEnabled(bool enabled)
{
    m_enabled = enabled;
}

void SyncScroll::onEditorScrolled()
{
    if (!m_enabled || m_syncing) return;
    m_syncing = true;

    auto *sb = m_editor->verticalScrollBar();
    int maxVal = sb->maximum();
    if (maxVal > 0) {
        double ratio = static_cast<double>(sb->value()) / maxVal;
        m_preview->scrollToRatio(ratio);
    }

    m_syncing = false;
}

void SyncScroll::onPreviewScrolled(double ratio)
{
    if (!m_enabled || m_syncing) return;
    m_syncing = true;

    auto *sb = m_editor->verticalScrollBar();
    sb->setValue(static_cast<int>(ratio * sb->maximum()));

    m_syncing = false;
}

} // namespace mdread
