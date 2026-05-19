#include "EditorTabWidget.h"
#include "MarkdownEditor.h"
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

    setStyleSheet(R"(
        QTabWidget::pane {
            border: none;
            background: white;
        }
        QTabBar::tab {
            padding: 6px 14px;
            margin-right: 1px;
            border: 1px solid #d0d0d0;
            border-bottom: none;
            background: #f0f0f0;
            min-width: 80px;
            max-width: 200px;
        }
        QTabBar::tab:selected {
            background: white;
            border-top: 2px solid #2b579a;
        }
        QTabBar::tab:hover:!selected {
            background: #e8e8e8;
        }
        QTabBar::close-button {
            image: none;
            subcontrol-position: right;
        }
    )");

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
    emit tabCountChanged(count());
    return true;
}

bool EditorTabWidget::closeAllTabs()
{
    while (count() > 0) {
        if (!closeTab(0))
            return false;
    }
    return true;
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
