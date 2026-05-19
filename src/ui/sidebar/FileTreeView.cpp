#include "FileTreeView.h"
#include <QHeaderView>
#include <QFileDialog>
#include <QApplication>
#include <QStyle>

namespace mdread {

FileTreeView::FileTreeView(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

void FileTreeView::setupUi()
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(2);

    // Header with open folder button
    auto *headerLayout = new QHBoxLayout();
    headerLayout->setContentsMargins(4, 4, 4, 0);

    m_btnOpenFolder = new QToolButton(this);
    m_btnOpenFolder->setIcon(QApplication::style()->standardIcon(QStyle::SP_DirOpenIcon));
    m_btnOpenFolder->setToolTip(tr("Open Folder"));
    m_btnOpenFolder->setAutoRaise(true);
    headerLayout->addWidget(m_btnOpenFolder);

    m_filterEdit = new QLineEdit(this);
    m_filterEdit->setPlaceholderText(tr("Filter files..."));
    m_filterEdit->setClearButtonEnabled(true);
    headerLayout->addWidget(m_filterEdit);

    m_layout->addLayout(headerLayout);

    // Tree view
    m_model = new QFileSystemModel(this);
    m_model->setNameFilters({"*.md", "*.markdown", "*.mdown", "*.txt", "*.html", "*.json", "*.yml", "*.yaml"});
    m_model->setNameFilterDisables(false); // hide non-matching files
    m_model->setReadOnly(true);

    m_treeView = new QTreeView(this);
    m_treeView->setModel(m_model);
    m_treeView->setHeaderHidden(true);
    m_treeView->setAnimated(true);
    m_treeView->setIndentation(16);
    m_treeView->setSortingEnabled(true);
    m_treeView->sortByColumn(0, Qt::AscendingOrder);

    // Hide size, type, date columns
    m_treeView->hideColumn(1);
    m_treeView->hideColumn(2);
    m_treeView->hideColumn(3);

    m_treeView->setStyleSheet(R"(
        QTreeView {
            border: none;
            background: #f8f9fa;
            font-size: 13px;
        }
        QTreeView::item {
            padding: 3px 4px;
        }
        QTreeView::item:selected {
            background: #d0e0f0;
            color: #333;
        }
        QTreeView::item:hover:!selected {
            background: #e8ecef;
        }
    )");

    m_layout->addWidget(m_treeView, 1);

    // Connections
    connect(m_treeView, &QTreeView::doubleClicked,
            this, &FileTreeView::onItemDoubleClicked);
    connect(m_filterEdit, &QLineEdit::textChanged,
            this, &FileTreeView::onFilterTextChanged);
    connect(m_btnOpenFolder, &QToolButton::clicked, this, [this]() {
        QString dir = QFileDialog::getExistingDirectory(this, tr("Open Folder"));
        if (!dir.isEmpty())
            setRootPath(dir);
    });
}

void FileTreeView::setRootPath(const QString &path)
{
    QModelIndex rootIndex = m_model->setRootPath(path);
    m_treeView->setRootIndex(rootIndex);
    emit rootPathChanged(path);
}

QString FileTreeView::rootPath() const
{
    return m_model->rootPath();
}

void FileTreeView::onItemDoubleClicked(const QModelIndex &index)
{
    if (!m_model->isDir(index)) {
        emit fileActivated(m_model->filePath(index));
    }
}

void FileTreeView::onFilterTextChanged(const QString &text)
{
    if (text.isEmpty()) {
        m_model->setNameFilters({"*.md", "*.markdown", "*.mdown", "*.txt", "*.html", "*.json", "*.yml", "*.yaml"});
    } else {
        m_model->setNameFilters({QString("*%1*").arg(text)});
    }
}

void FileTreeView::retranslateUi()
{
    m_filterEdit->setPlaceholderText(tr("Filter files..."));
    m_btnOpenFolder->setToolTip(tr("Open Folder"));
}

} // namespace mdread
