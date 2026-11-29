#include "EditorTabWidget.h"
#include "MarkdownEditor.h"
#include <QTabBar>
#include <QFileInfo>
#include <QMessageBox>
#include <QFileDialog>

namespace mdread {

EditorTabWidget::EditorTabWidget(QWidget *parent)
    : QTabWidget(parent)
{
    setupUi();
}

void EditorTabWidget::setupUi()
{
    setTabsClosable(true);
    setMovable(true);
    setDocumentMode(true);
    setElideMode(Qt::ElideRight);

    // Document tabs are styled by the global theme QSS via these object names.
    setObjectName(QStringLiteral("editorTabWidget"));
    tabBar()->setObjectName(QStringLiteral("editorTabBar"));

    connect(this, &QTabWidget::tabCloseRequested,
            this, &EditorTabWidget::onTabCloseRequested);
    connect(this, &QTabWidget::currentChanged,
            this, &EditorTabWidget::onCurrentChanged);
}

MarkdownEditor *EditorTabWidget::newTab(const QString &title)
{
    auto *editor = new MarkdownEditor(this);

    QString tabTitle = title;
    if (tabTitle.isEmpty()) {
        ++m_untitledCount;
        tabTitle = tr("Untitled %1").arg(m_untitledCount);
    }
    // Keep the caption on the editor itself: updateTabTitle() rebuilds the tab
    // text from the editor, and without this the counter was lost the moment
    // the buffer was modified ("Untitled 2" became "Untitled *").
    editor->setDisplayName(tabTitle);

    int idx = addTab(editor, tabTitle);
    setCurrentIndex(idx);

    connect(editor->document(), &QTextDocument::modificationChanged,
            this, &EditorTabWidget::onEditorModified);
    connect(editor, &MarkdownEditor::contentChanged,
            this, &EditorTabWidget::editorContentChanged);

    emit tabCountChanged(count());
    return editor;
}

MarkdownEditor *EditorTabWidget::openFile(const QString &path)
{
    // Check if file is already open
    int existingIdx = findTabByPath(path);
    if (existingIdx >= 0) {
        setCurrentIndex(existingIdx);
        return editorAt(existingIdx);
    }

    // Reuse the pristine "Untitled" buffer the window starts with instead of
    // leaving an empty document behind every time a file is opened.
    if (count() == 1) {
        auto *only = editorAt(0);
        if (only && only->filePath().isEmpty() && !only->isFileModified()
            && only->toPlainText().isEmpty()) {
            removeTab(0);
            delete only;
        }
    }

    auto *editor = new MarkdownEditor(this);
    if (!editor->openFile(path)) {
        delete editor;
        return nullptr;
    }

    QString tabTitle = QFileInfo(path).fileName();
    int idx = addTab(editor, tabTitle);
    setCurrentIndex(idx);

    connect(editor->document(), &QTextDocument::modificationChanged,
            this, &EditorTabWidget::onEditorModified);
    connect(editor, &MarkdownEditor::contentChanged,
            this, &EditorTabWidget::editorContentChanged);

    emit tabCountChanged(count());
    return editor;
}

MarkdownEditor *EditorTabWidget::currentEditor() const
{
    return qobject_cast<MarkdownEditor *>(currentWidget());
}

MarkdownEditor *EditorTabWidget::editorAt(int index) const
{
    return qobject_cast<MarkdownEditor *>(widget(index));
}

bool EditorTabWidget::saveCurrentFile()
{
    auto *editor = currentEditor();
    if (!editor) return false;

    if (editor->filePath().isEmpty()) {
        QString path = QFileDialog::getSaveFileName(
            this, tr("Save File"), {},
            tr("Markdown Files (*.md *.markdown);;All Files (*)"));
        if (path.isEmpty()) return false;
        return editor->saveFile(path);
    }
    return editor->saveFile();
}

bool EditorTabWidget::saveCurrentFileAs(const QString &path)
{
    auto *editor = currentEditor();
    if (!editor) return false;
    return editor->saveFileAs(path);
}

bool EditorTabWidget::saveAllFiles()
{
    bool allOk = true;
    for (int i = 0; i < count(); ++i) {
        auto *ed = editorAt(i);
        if (ed && ed->isFileModified()) {
            if (!ed->filePath().isEmpty()) {
                allOk &= ed->saveFile();
            }
        }
    }
    return allOk;
}

bool EditorTabWidget::closeTab(int index)
{
    if (!confirmClose(index))
        return false;

    auto *editor = editorAt(index);
    removeTab(index);
    delete editor;
    // Closing the last tab left a window with no document and no way to type.
    // Recreate an empty buffer unless the whole window is going away.
    if (count() == 0 && !m_closingAll) {
        newTab();
    } else {
        emit tabCountChanged(count());
    }
    return true;
}

bool EditorTabWidget::closeAllTabs()
{
    m_closingAll = true;
    bool ok = true;
    while (count() > 0) {
        if (!closeTab(0)) {
            ok = false;
            break;
        }
    }
    m_closingAll = false;
    return ok;
}

int EditorTabWidget::findTabByPath(const QString &path) const
{
    for (int i = 0; i < count(); ++i) {
        auto *ed = editorAt(i);
        if (ed && ed->filePath() == path)
            return i;
    }
    return -1;
}

void EditorTabWidget::onTabCloseRequested(int index)
{
    closeTab(index);
}

void EditorTabWidget::onCurrentChanged(int index)
{
    auto *editor = editorAt(index);
    emit currentEditorChanged(editor);
    if (editor)
        emit editorContentChanged(editor->toPlainText());
}

void EditorTabWidget::onEditorModified()
{
    for (int i = 0; i < count(); ++i) {
        updateTabTitle(i);
    }
}

void EditorTabWidget::updateTabTitle(int index)
{
    auto *editor = editorAt(index);
    if (!editor) return;

    QString title = editor->fileName();
    if (editor->isFileModified())
        title += " *";
    setTabText(index, title);
}

bool EditorTabWidget::confirmClose(int index)
{
    auto *editor = editorAt(index);
    if (!editor || !editor->isFileModified())
        return true;

    auto result = QMessageBox::question(
        this, tr("Save Changes"),
        tr("The file \"%1\" has been modified.\nDo you want to save your changes?")
            .arg(editor->fileName()),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);

    if (result == QMessageBox::Save) {
        if (editor->filePath().isEmpty()) {
            QString path = QFileDialog::getSaveFileName(
                this, tr("Save File"), {},
                tr("Markdown Files (*.md *.markdown);;All Files (*)"));
            if (path.isEmpty()) return false;
            return editor->saveFile(path);
        }
        return editor->saveFile();
    } else if (result == QMessageBox::Cancel) {
        return false;
    }
    return true; // Discard
}

} // namespace mdread
