#pragma once

#include <QWidget>
#include <QTreeView>
#include <QFileSystemModel>
#include <QVBoxLayout>
#include <QLineEdit>
#include <QToolButton>
#include <QLabel>

class QStackedWidget;
class QPushButton;

namespace mdread {

/**
 * FileTreeView - Project file browser sidebar.
 * Displays a directory tree filtered for Markdown-related files.
 *
 * The panel has two states: the tree, and an empty state that explains how to
 * get one. A file-system model without a root lists the machine's drives, which
 * reads as a broken panel on first launch.
 */
class FileTreeView : public QWidget
{
    Q_OBJECT

public:
    explicit FileTreeView(QWidget *parent = nullptr);

    void setRootPath(const QString &path);
    QString rootPath() const;

    void retranslateUi();

signals:
    void fileActivated(const QString &filePath);
    void rootPathChanged(const QString &path);

private slots:
    void onItemDoubleClicked(const QModelIndex &index);
    void onFilterTextChanged(const QString &text);

private:
    void setupUi();
    QWidget *createEmptyState();
    void chooseRootFolder();
    void updateEmptyState();

    QVBoxLayout *m_layout;
    QLineEdit *m_filterEdit;
    QTreeView *m_treeView;
    QFileSystemModel *m_model;
    QToolButton *m_btnOpenFolder;
    QStackedWidget *m_stack = nullptr;
    QLabel *m_emptyTitle = nullptr;
    QLabel *m_emptyHint = nullptr;
    QPushButton *m_btnEmptyOpen = nullptr;
    // QFileSystemModel::rootPath() reports the current working directory even
    // when no folder was ever chosen, so the panel tracks this itself.
    bool m_hasRoot = false;
};

} // namespace mdread
