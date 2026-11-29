#include "FileTreeView.h"
#include "ui/DesignTokens.h"
#include "ui/IconProvider.h"
#include <QHeaderView>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QSize>

namespace mdread {

FileTreeView::FileTreeView(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

void FileTreeView::setupUi()
{
    setObjectName(QStringLiteral("sidePanel"));
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(tokens::Space2);

    // Panel anatomy shared with the outline and search panels: a 28px
    // header band (caption + actions), then a local filter row.
    auto *header = new QWidget(this);
    header->setObjectName(QStringLiteral("panelHeader"));
    header->setFixedHeight(tokens::PanelHeaderHeight);
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(tokens::Space8, 0, tokens::Space4, 0);
    headerLayout->setSpacing(tokens::Space4);

    auto *title = new QLabel(tr("Files"), header);
    title->setObjectName(QStringLiteral("panelTitle"));
    headerLayout->addWidget(title);
    headerLayout->addStretch(1);

    m_btnOpenFolder = new QToolButton(header);
    m_btnOpenFolder->setObjectName(QStringLiteral("panelHeaderButton"));
    m_btnOpenFolder->setIcon(IconProvider::instance().icon(QStringLiteral("open")));
    m_btnOpenFolder->setIconSize(QSize(tokens::IconSmall, tokens::IconSmall));
    m_btnOpenFolder->setFixedSize(tokens::PanelIconButton, tokens::PanelIconButton);
    m_btnOpenFolder->setToolTip(tr("Open Folder"));
    m_btnOpenFolder->setCursor(Qt::PointingHandCursor);
    headerLayout->addWidget(m_btnOpenFolder);
    // Rendered icons carry the theme colour, so re-render on a theme switch.
    connect(&IconProvider::instance(), &IconProvider::iconsChanged, this, [this]() {
        m_btnOpenFolder->setIcon(IconProvider::instance().icon(QStringLiteral("open")));
    });

    m_layout->addWidget(header);

    auto *filterRow = new QHBoxLayout();
    filterRow->setContentsMargins(tokens::Space8, tokens::Space6,
                                  tokens::Space8, 0);
    m_filterEdit = new QLineEdit(this);
    m_filterEdit->setPlaceholderText(tr("Filter files..."));
    m_filterEdit->setClearButtonEnabled(true);
    filterRow->addWidget(m_filterEdit);
    m_layout->addLayout(filterRow);

    // Tree view
    m_model = new QFileSystemModel(this);
    m_model->setNameFilters({"*.md", "*.markdown", "*.mdown", "*.txt", "*.html", "*.json", "*.yml", "*.yaml"});
    m_model->setNameFilterDisables(false); // hide non-matching files
    m_model->setReadOnly(true);

    m_treeView = new QTreeView(this);
    m_treeView->setModel(m_model);
    m_treeView->setHeaderHidden(true);
    m_treeView->setAnimated(true);
    m_treeView->setIndentation(tokens::TreeIndent);
    m_treeView->setSortingEnabled(true);
    m_treeView->sortByColumn(0, Qt::AscendingOrder);

    // Hide size, type, date columns
    m_treeView->hideColumn(1);
    m_treeView->hideColumn(2);
    m_treeView->hideColumn(3);

    m_treeView->setObjectName(QStringLiteral("fileTree"));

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
