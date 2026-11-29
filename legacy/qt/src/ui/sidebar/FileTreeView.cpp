#include "FileTreeView.h"
#include "ui/DesignTokens.h"
#include "ui/IconProvider.h"
#include "app/AppConfig.h"
#include <QHeaderView>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSize>
#include <QStackedWidget>
#include <QStringList>
#include <QVBoxLayout>

namespace mdread {

namespace {
const char *kNameFilters = "*.md *.markdown *.mdown *.txt *.html *.json *.yml *.yaml";
}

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
    m_model->setNameFilters(QString::fromLatin1(kNameFilters).split(QLatin1Char(' ')));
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

    m_stack = new QStackedWidget(this);
    m_stack->addWidget(m_treeView);          // index 0
    m_stack->addWidget(createEmptyState());  // index 1
    m_layout->addWidget(m_stack, 1);

    // Connections
    connect(m_treeView, &QTreeView::doubleClicked,
            this, &FileTreeView::onItemDoubleClicked);
    connect(m_filterEdit, &QLineEdit::textChanged,
            this, &FileTreeView::onFilterTextChanged);
    connect(m_btnOpenFolder, &QToolButton::clicked, this, &FileTreeView::chooseRootFolder);

    updateEmptyState();
}

QWidget *FileTreeView::createEmptyState()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(tokens::Space20, tokens::Space20,
                               tokens::Space20, tokens::Space20);
    layout->setSpacing(tokens::Space8);
    layout->addStretch(1);

    m_emptyTitle = new QLabel(tr("No folder open"), page);
    m_emptyTitle->setObjectName(QStringLiteral("emptyStateTitle"));
    m_emptyTitle->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_emptyTitle);

    m_emptyHint = new QLabel(tr("Open a folder to browse its Markdown files."), page);
    m_emptyHint->setObjectName(QStringLiteral("emptyStateHint"));
    m_emptyHint->setAlignment(Qt::AlignCenter);
    m_emptyHint->setWordWrap(true);
    layout->addWidget(m_emptyHint);

    m_btnEmptyOpen = new QPushButton(tr("Open Folder..."), page);
    m_btnEmptyOpen->setMinimumHeight(tokens::ControlHeightDefault);
    m_btnEmptyOpen->setCursor(Qt::PointingHandCursor);
    connect(m_btnEmptyOpen, &QPushButton::clicked, this, &FileTreeView::chooseRootFolder);
    layout->addWidget(m_btnEmptyOpen, 0, Qt::AlignHCenter);

    layout->addStretch(1);
    return page;
}

void FileTreeView::chooseRootFolder()
{
    const QString start = m_hasRoot ? m_model->rootPath()
                                    : AppConfig::instance().lastOpenDir();
    const QString dir = QFileDialog::getExistingDirectory(this, tr("Open Folder"), start);
    if (!dir.isEmpty())
        setRootPath(dir);
}

void FileTreeView::updateEmptyState()
{
    if (!m_stack)
        return;
    m_stack->setCurrentIndex(m_hasRoot ? 0 : 1);
    m_filterEdit->setEnabled(m_hasRoot);
}

void FileTreeView::setRootPath(const QString &path)
{
    if (path.isEmpty())
        return;
    const QModelIndex rootIndex = m_model->setRootPath(path);
    m_treeView->setRootIndex(rootIndex);
    m_hasRoot = true;
    // Remember the folder: the tree used to come up blank on every launch.
    AppConfig::instance().setWorkspaceDir(path);
    updateEmptyState();
    emit rootPathChanged(path);
}

QString FileTreeView::rootPath() const
{
    // Without an explicit choice the model would hand back the process working
    // directory, which callers would then use as a search root.
    return m_hasRoot ? m_model->rootPath() : QString();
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
        m_model->setNameFilters(QString::fromLatin1(kNameFilters).split(QLatin1Char(' ')));
    } else {
        m_model->setNameFilters({QString("*%1*").arg(text)});
    }
}

void FileTreeView::retranslateUi()
{
    m_filterEdit->setPlaceholderText(tr("Filter files..."));
    m_btnOpenFolder->setToolTip(tr("Open Folder"));
    if (m_emptyTitle) m_emptyTitle->setText(tr("No folder open"));
    if (m_emptyHint) m_emptyHint->setText(tr("Open a folder to browse its Markdown files."));
    if (m_btnEmptyOpen) m_btnEmptyOpen->setText(tr("Open Folder..."));
}

} // namespace mdread
