#pragma once

#include <QWidget>
#include <QTreeView>
#include <QFileSystemModel>
#include <QVBoxLayout>
#include <QLineEdit>
#include <QToolButton>

namespace mdread {

/**
 * FileTreeView - Project file browser sidebar.
 * Displays a directory tree filtered for Markdown-related files.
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

    QVBoxLayout *m_layout;
    QLineEdit *m_filterEdit;
    QTreeView *m_treeView;
    QFileSystemModel *m_model;
    QToolButton *m_btnOpenFolder;
};

} // namespace mdread
