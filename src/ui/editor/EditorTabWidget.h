#pragma once

#include <QTabWidget>
#include <QString>

namespace mdread {

class MarkdownEditor;

/**
 * EditorTabWidget - Multi-tab container for MarkdownEditor instances.
 * Handles tab creation, closing, and tracking modified state.
 */
class EditorTabWidget : public QTabWidget
{
    Q_OBJECT

public:
    explicit EditorTabWidget(QWidget *parent = nullptr);

    /// Create a new empty editor tab
    MarkdownEditor *newTab(const QString &title = {});

    /// Open a file in a new tab (or focus existing tab if already open)
    MarkdownEditor *openFile(const QString &path);

    /// Get the current editor
    MarkdownEditor *currentEditor() const;

    /// Get editor by index
    MarkdownEditor *editorAt(int index) const;

    /// Save current file
    bool saveCurrentFile();
    bool saveCurrentFileAs(const QString &path);
    bool saveAllFiles();

    /// Close handling
    bool closeTab(int index);
    bool closeAllTabs();

    /// Find tab by file path
    int findTabByPath(const QString &path) const;

signals:
    void currentEditorChanged(MarkdownEditor *editor);
    void tabCountChanged(int count);
    void editorContentChanged(const QString &markdown);

private slots:
    void onTabCloseRequested(int index);
    void onCurrentChanged(int index);
    void onEditorModified();

private:
    void setupUi();
    void updateTabTitle(int index);
    bool confirmClose(int index);
    int m_untitledCount = 0;
    bool m_closingAll = false;
};

} // namespace mdread
