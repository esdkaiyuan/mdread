#pragma once
#include <QObject>

class QPlainTextEdit;

namespace mdread {

class MarkdownEditor;
class PreviewPanel;

/**
 * SyncScroll - Synchronizes scroll position between editor and preview.
 */
class SyncScroll : public QObject
{
    Q_OBJECT
public:
    explicit SyncScroll(MarkdownEditor *editor, PreviewPanel *preview, QObject *parent = nullptr);

    void setEnabled(bool enabled);
    bool isEnabled() const { return m_enabled; }

private slots:
    void onEditorScrolled();
    void onPreviewScrolled(double ratio);

private:
    MarkdownEditor *m_editor;
    PreviewPanel *m_preview;
    bool m_enabled = true;
    bool m_syncing = false; // prevent recursion
};

} // namespace mdread
