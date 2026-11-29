#include "SearchPanel.h"
#include "ui/DesignTokens.h"
#include "core/search/SearchEngine.h"
#include <QHeaderView>
#include <QHBoxLayout>
#include <QFutureWatcher>
#include <QMap>
#include <QStyle>

namespace mdread {

namespace {
// Qt only re-evaluates stylesheet attribute selectors after a re-polish.
void repolish(QWidget *w)
{
    if (!w) return;
    w->style()->unpolish(w);
    w->style()->polish(w);
}
}

SearchPanel::SearchPanel(QWidget *parent) : QWidget(parent)
{
    m_searchEngine = new SearchEngine(this);
    setupUi();
}

void SearchPanel::setupUi()
{
    setObjectName(QStringLiteral("sidePanel"));
    auto *ml = new QVBoxLayout(this);
    ml->setContentsMargins(0, 0, 0, 0);
    ml->setSpacing(0);

    auto *header = new QWidget(this);
    header->setObjectName(QStringLiteral("panelHeader"));
    header->setFixedHeight(tokens::PanelHeaderHeight);
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(tokens::Space8, 0, tokens::Space4, 0);
    headerLayout->setSpacing(tokens::Space4);
    auto *title = new QLabel(tr("Search"), header);
    title->setObjectName(QStringLiteral("panelTitle"));
    m_titleLabel = title;
    headerLayout->addWidget(title);
    headerLayout->addStretch(1);
    ml->addWidget(header);

    m_tabs = new QTabWidget(this);
    m_tabs->setObjectName(QStringLiteral("sideTabs"));
    m_tabs->setDocumentMode(true);
    m_tabs->addTab(createFileSearchPage(), tr("Find in File"));
    m_tabs->addTab(createGlobalSearchPage(), tr("Find in Files"));
    ml->addWidget(m_tabs);
}

QWidget *SearchPanel::createFileSearchPage()
{
    auto *p = new QWidget();
    auto *l = new QVBoxLayout(p);
    l->setContentsMargins(tokens::Space8, tokens::Space8,
                          tokens::Space8, tokens::Space8);
    l->setSpacing(tokens::Space6);

    m_fileFindEdit = new QLineEdit(p);
    m_fileFindEdit->setPlaceholderText(tr("Find..."));
    m_fileFindEdit->setClearButtonEnabled(true);
    l->addWidget(m_fileFindEdit);

    auto *nav = new QHBoxLayout();
    m_btnFilePrev = new QPushButton(tr("< Prev"), p);
    m_btnFileNext = new QPushButton(tr("Next >"), p);
    m_btnFilePrev->setMinimumWidth(tokens::SearchNavButtonWidth);
    m_btnFileNext->setMinimumWidth(tokens::SearchNavButtonWidth);
    m_fileMatchLabel = new QLabel(p);
    m_fileMatchLabel->setObjectName(QStringLiteral("hintLabel"));
    nav->addWidget(m_btnFilePrev);
    nav->addWidget(m_btnFileNext);
    nav->addWidget(m_fileMatchLabel,1);
    l->addLayout(nav);

    auto *opt = new QHBoxLayout();
    m_fileCaseSensitive = new QCheckBox(tr("Aa"), p);
    m_fileCaseSensitive->setToolTip(tr("Case Sensitive"));
    m_fileWholeWord = new QCheckBox(tr("W"), p);
    m_fileWholeWord->setToolTip(tr("Whole Word"));
    m_fileUseRegex = new QCheckBox(tr(".*"), p);
    m_fileUseRegex->setToolTip(tr("Regular Expression"));
    opt->addWidget(m_fileCaseSensitive);
    opt->addWidget(m_fileWholeWord);
    opt->addWidget(m_fileUseRegex);
    opt->addStretch();
    l->addLayout(opt);

    m_fileReplaceEdit = new QLineEdit(p);
    m_fileReplaceEdit->setPlaceholderText(tr("Replace with..."));
    m_fileReplaceEdit->setClearButtonEnabled(true);
    l->addWidget(m_fileReplaceEdit);

    auto *rl = new QHBoxLayout();
    m_btnFileReplace = new QPushButton(tr("Replace"), p);
    m_btnFileReplaceAll = new QPushButton(tr("Replace All"), p);
    rl->addWidget(m_btnFileReplace);
    rl->addWidget(m_btnFileReplaceAll);
    rl->addStretch();
    l->addLayout(rl);
    l->addStretch();

    connect(m_fileFindEdit, &QLineEdit::textChanged, this, &SearchPanel::onFileSearchTextChanged);
    connect(m_fileFindEdit, &QLineEdit::returnPressed, this, [this](){ emit findNextRequested(); });
    connect(m_btnFileNext, &QPushButton::clicked, this, &SearchPanel::findNextRequested);
    connect(m_btnFilePrev, &QPushButton::clicked, this, &SearchPanel::findPrevRequested);
    connect(m_btnFileReplace, &QPushButton::clicked, this, [this](){
        emit replaceRequested(m_fileFindEdit->text(), m_fileReplaceEdit->text(),
            m_fileCaseSensitive->isChecked(), m_fileWholeWord->isChecked(), m_fileUseRegex->isChecked());
    });
    connect(m_btnFileReplaceAll, &QPushButton::clicked, this, [this](){
        emit replaceAllRequested(m_fileFindEdit->text(), m_fileReplaceEdit->text(),
            m_fileCaseSensitive->isChecked(), m_fileWholeWord->isChecked(), m_fileUseRegex->isChecked());
    });
    auto reS = [this](){ onFileSearchTextChanged(m_fileFindEdit->text()); };
    connect(m_fileCaseSensitive, &QCheckBox::toggled, this, reS);
    connect(m_fileWholeWord, &QCheckBox::toggled, this, reS);
    connect(m_fileUseRegex, &QCheckBox::toggled, this, reS);
    return p;
}

QWidget *SearchPanel::createGlobalSearchPage()
{
    auto *p = new QWidget();
    auto *l = new QVBoxLayout(p);
    l->setContentsMargins(tokens::Space8, tokens::Space8,
                          tokens::Space8, tokens::Space8);
    l->setSpacing(tokens::Space6);

    m_globalFindEdit = new QLineEdit(p);
    m_globalFindEdit->setPlaceholderText(tr("Search in all files..."));
    m_globalFindEdit->setClearButtonEnabled(true);
    l->addWidget(m_globalFindEdit);

    m_globalFileFilter = new QLineEdit(p);
    m_globalFileFilter->setText("*.md *.markdown *.txt");
    m_globalFileFilter->setPlaceholderText(tr("File filter (e.g. *.md *.txt)"));
    l->addWidget(m_globalFileFilter);

    auto *opt = new QHBoxLayout();
    m_globalCaseSensitive = new QCheckBox(tr("Aa"), p);
    m_globalCaseSensitive->setToolTip(tr("Case Sensitive"));
    m_globalWholeWord = new QCheckBox(tr("W"), p);
    m_globalWholeWord->setToolTip(tr("Whole Word"));
    m_globalUseRegex = new QCheckBox(tr(".*"), p);
    m_globalUseRegex->setToolTip(tr("Regular Expression"));
    opt->addWidget(m_globalCaseSensitive);
    opt->addWidget(m_globalWholeWord);
    opt->addWidget(m_globalUseRegex);
    opt->addStretch();
    l->addLayout(opt);

    auto *bl = new QHBoxLayout();
    m_btnGlobalSearch = new QPushButton(tr("Search"), p);
    m_btnGlobalSearch->setObjectName(QStringLiteral("primaryButton"));
    m_btnGlobalStop = new QPushButton(tr("Stop"), p);
    m_btnGlobalStop->setEnabled(false);
    bl->addWidget(m_btnGlobalSearch);
    bl->addWidget(m_btnGlobalStop);
    bl->addStretch();
    l->addLayout(bl);

    m_globalProgress = new QProgressBar(p);
    m_globalProgress->setVisible(false);
    m_globalProgress->setFixedHeight(tokens::Space4);
    m_globalProgress->setTextVisible(false);
    l->addWidget(m_globalProgress);

    m_globalStatusLabel = new QLabel(p);
    m_globalStatusLabel->setObjectName(QStringLiteral("hintLabel"));
    l->addWidget(m_globalStatusLabel);

    m_globalResultsTree = new QTreeWidget(p);
    m_globalResultsTree->setHeaderLabels({tr("Location"), tr("Text")});
    m_globalResultsTree->setAlternatingRowColors(true);
    m_globalResultsTree->setRootIsDecorated(true);
    m_globalResultsTree->header()->setStretchLastSection(true);
    m_globalResultsTree->header()->resizeSection(0, 180);
    l->addWidget(m_globalResultsTree, 1);

    connect(m_globalFindEdit, &QLineEdit::returnPressed, this, &SearchPanel::onGlobalSearchTriggered);
    connect(m_btnGlobalSearch, &QPushButton::clicked, this, &SearchPanel::onGlobalSearchTriggered);
    connect(m_globalResultsTree, &QTreeWidget::itemDoubleClicked, this, &SearchPanel::onGlobalResultDoubleClicked);

    // Wire these once, not per search: re-connecting on every run leaked
    // connections and made the Stop button a no-op.
    connect(m_btnGlobalStop, &QPushButton::clicked, this, [this]() {
        if (!m_globalSearchRunning) return;
        m_searchEngine->requestCancel();
        m_globalStatusLabel->setText(tr("Stopping..."));
        m_btnGlobalStop->setEnabled(false);
    });
    connect(m_searchEngine, &SearchEngine::searchProgress, this,
            [this](int done, int total) {
        if (!m_globalSearchRunning) return;
        m_globalProgress->setMaximum(qMax(1, total));
        m_globalProgress->setValue(done);
    });
    return p;
}

void SearchPanel::onFileSearchTextChanged(const QString &t)
{
    if (t.isEmpty()) { m_fileMatchLabel->clear(); emit searchCleared(); return; }
    emit findRequested(t, m_fileCaseSensitive->isChecked(), m_fileWholeWord->isChecked(), m_fileUseRegex->isChecked());
}

void SearchPanel::setMatchInfo(int idx, int total)
{
    if (total <= 0) {
        if (m_fileFindEdit->text().isEmpty()) m_fileMatchLabel->clear();
        else {
            m_fileMatchLabel->setText(tr("No matches"));
            m_fileMatchLabel->setObjectName(QStringLiteral("errorLabel"));
            repolish(m_fileMatchLabel);
        }
    } else {
        m_fileMatchLabel->setText(tr("%1 of %2 matches").arg(idx+1).arg(total));
        m_fileMatchLabel->setObjectName(QStringLiteral("hintLabel"));
        repolish(m_fileMatchLabel);
    }
}

void SearchPanel::onGlobalSearchTriggered()
{
    QString kw = m_globalFindEdit->text().trimmed();
    if (kw.isEmpty()) return;
    if (m_searchRootDir.isEmpty()) {
        // Silence here looked like a broken button: there was nothing to search.
        m_globalStatusLabel->setText(tr("Open a folder to search across files."));
        return;
    }
    m_globalResultsTree->clear();
    m_globalSearchRunning = true;
    m_btnGlobalSearch->setEnabled(false);
    m_btnGlobalStop->setEnabled(true);
    m_globalProgress->setVisible(true);
    m_globalProgress->setValue(0);
    m_globalStatusLabel->setText(tr("Searching..."));

    SearchEngine::SearchOptions opts;
    opts.keyword = kw;
    opts.caseSensitive = m_globalCaseSensitive->isChecked();
    opts.wholeWord = m_globalWholeWord->isChecked();
    opts.useRegex = m_globalUseRegex->isChecked();
    opts.fileFilter = m_globalFileFilter->text();

    auto future = m_searchEngine->searchInFilesAsync(m_searchRootDir, opts);
    auto *w = new QFutureWatcher<SearchEngine::GlobalSearchResult>(this);
    connect(w, &QFutureWatcher<SearchEngine::GlobalSearchResult>::finished, this, [this, w](){
        auto r = w->result(); w->deleteLater();
        m_globalSearchRunning = false;
        m_btnGlobalSearch->setEnabled(true);
        m_btnGlobalStop->setEnabled(false);
        m_globalProgress->setVisible(false);
        QMap<QString, QTreeWidgetItem*> fi;
        for (const auto &m : r.matches) {
            if (!fi.contains(m.filePath)) {
                auto *n = new QTreeWidgetItem(m_globalResultsTree);
                QString rel = m.filePath;
                if (rel.startsWith(m_searchRootDir)) { rel = rel.mid(m_searchRootDir.length()); if (rel.startsWith('/') || rel.startsWith('\\')) rel = rel.mid(1); }
                n->setText(0, rel); n->setData(0, Qt::UserRole, m.filePath);
                n->setData(0, Qt::UserRole+1, -1);
                n->setIcon(0, style()->standardIcon(QStyle::SP_FileIcon));
                n->setExpanded(true); fi.insert(m.filePath, n);
            }
            auto *ln = new QTreeWidgetItem(fi[m.filePath]);
            ln->setText(0, tr("Line %1").arg(m.lineNumber));
            ln->setText(1, m.lineText.trimmed());
            ln->setData(0, Qt::UserRole, m.filePath);
            ln->setData(0, Qt::UserRole+1, m.lineNumber);
            ln->setData(0, Qt::UserRole+2, m.column);
            ln->setToolTip(1, m.lineText.trimmed());
        }
        for (auto it=fi.begin(); it!=fi.end(); ++it)
            it.value()->setText(0, QString("%1  (%2)").arg(it.value()->text(0)).arg(it.value()->childCount()));
        m_globalStatusLabel->setText(tr("%1 matches in %2 files (%3 files searched, %4 ms)")
            .arg(r.totalMatches).arg(r.filesMatched).arg(r.filesSearched).arg(r.durationMs));
    });
    w->setFuture(future);
}

void SearchPanel::onGlobalResultDoubleClicked(QTreeWidgetItem *item, int)
{
    if (!item) return;
    int ln = item->data(0, Qt::UserRole+1).toInt();
    if (ln > 0) emit globalResultActivated(item->data(0, Qt::UserRole).toString(), ln, item->data(0, Qt::UserRole+2).toInt());
    else item->setExpanded(!item->isExpanded());
}

void SearchPanel::activateFileSearch() { m_tabs->setCurrentIndex(0); m_fileFindEdit->setFocus(); m_fileFindEdit->selectAll(); }
void SearchPanel::activateGlobalSearch() { m_tabs->setCurrentIndex(1); m_globalFindEdit->setFocus(); m_globalFindEdit->selectAll(); }
void SearchPanel::setSearchRootDir(const QString &d) { m_searchRootDir = d; }

void SearchPanel::retranslateUi()
{
    if (m_titleLabel) m_titleLabel->setText(tr("Search"));
    m_tabs->setTabText(0, tr("Find in File"));
    m_tabs->setTabText(1, tr("Find in Files"));
    m_fileFindEdit->setPlaceholderText(tr("Find..."));
    m_fileReplaceEdit->setPlaceholderText(tr("Replace with..."));
    m_btnFilePrev->setText(tr("< Prev"));
    m_btnFileNext->setText(tr("Next >"));
    m_btnFileReplace->setText(tr("Replace"));
    m_btnFileReplaceAll->setText(tr("Replace All"));
    m_globalFindEdit->setPlaceholderText(tr("Search in all files..."));
    m_btnGlobalSearch->setText(tr("Search"));
    m_btnGlobalStop->setText(tr("Stop"));
    m_globalResultsTree->setHeaderLabels({tr("Location"), tr("Text")});
}

} // namespace mdread
