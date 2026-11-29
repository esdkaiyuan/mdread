#include "MainWindow.h"
#include "AppConfig.h"
#include "ui/ribbon/RibbonBar.h"
#include "ui/ribbon/RibbonTab.h"
#include "ui/ribbon/RibbonGroup.h"
#include "ui/ribbon/RibbonButton.h"
#include "ui/ribbon/QuickAccessToolbar.h"
#include "ui/editor/EditorTabWidget.h"
#include "ui/editor/MarkdownEditor.h"
#include "ui/preview/PreviewPanel.h"
#include "ui/preview/SyncScroll.h"
#include "ui/sidebar/FileTreeView.h"
#include "ui/sidebar/OutlineView.h"
#include "ui/sidebar/SearchPanel.h"
#include "ui/statusbar/StatusBar.h"
#include "ui/dialogs/SettingsDialog.h"
#include "ui/dialogs/LanguageDialog.h"
#include "ui/dialogs/ExportDialog.h"
#include "ui/dialogs/TableDialog.h"
#include "ui/dialogs/ImageDialog.h"
#include "ui/dialogs/AboutDialog.h"
#include "ui/dialogs/ThemeCustomizeDialog.h"
#include "ui/dialogs/DialogKit.h"
#include "core/markdown/MarkdownParser.h"
#include "core/markdown/ExportEngine.h"
#include "core/search/SearchEngine.h"
#include "core/i18n/TranslationManager.h"
#include "core/theme/ThemeManager.h"
#include "core/io/RecentFiles.h"
#include "ui/preview/PreviewTheme.h"
#include "ui/IconProvider.h"
#include "ui/DesignTokens.h"
#include <QColor>
#include <QFileDialog>
#include <QShortcut>
#include <QEvent>
#include <QCloseEvent>
#include <QApplication>
#include <QCoreApplication>
#include <QStyle>
#include <QFileInfo>
#include <QTextBlock>
#include <QDialog>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QCursor>
#include <QStringDecoder>
#include <QStringConverter>
#include <QTextDocument>
#include <QUrl>

namespace mdread {

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    m_parser=new MarkdownParser(this);
    m_searchEngine=new SearchEngine(this);
    m_exportEngine=new ExportEngine(this);
    m_syncScroll=nullptr;
    setupUi(); setupShortcuts(); connectSignals(); applyThemeIcons();
    auto &cfg=AppConfig::instance();
    if(!cfg.windowGeometry().isEmpty()) restoreGeometry(cfg.windowGeometry()); else resize(tokens::WindowDefaultWidth,tokens::WindowDefaultHeight);
    if(!cfg.windowState().isEmpty()) restoreState(cfg.windowState());

    // Restore the panel layout before the first tab exists, otherwise the
    // window flashes in split mode and then jumps to the saved mode.
    m_fileTree->setVisible(cfg.showFileTree());
    m_outline->setVisible(cfg.showOutline());
    if(m_btnFiles) m_btnFiles->setChecked(cfg.showFileTree());
    if(m_btnOutline) m_btnOutline->setChecked(cfg.showOutline());
    setViewMode(static_cast<int>(cfg.viewMode()));

    const QString workspace=cfg.workspaceDir();
    if(!workspace.isEmpty() && QFileInfo(workspace).isDir())
        m_fileTree->setRootPath(workspace);

    m_editorTabs->newTab();
}
MainWindow::~MainWindow()=default;

void MainWindow::setupUi() { setWindowTitle("MDRead"); setMinimumSize(tokens::WindowMinWidth,tokens::WindowMinHeight); setupRibbon(); setupCentralArea(); setupStatusBar(); }

void MainWindow::setupRibbon()
{
    m_ribbon=new RibbonBar(this); setMenuWidget(m_ribbon);
    setupHomeTab(); setupInsertTab(); setupViewTab(); setupExportTab(); setupToolsTab();
    auto *q=m_ribbon->quickAccessToolbar();
    connect(q,&QuickAccessToolbar::newFileClicked,this,&MainWindow::newFile);
    connect(q,&QuickAccessToolbar::openFileClicked,this,&MainWindow::openFileDialog);
    connect(q,&QuickAccessToolbar::saveClicked,this,&MainWindow::saveFile);
    connect(q,&QuickAccessToolbar::undoClicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->undo();});
    connect(q,&QuickAccessToolbar::redoClicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->redo();});
}

void MainWindow::setupHomeTab()
{
    auto *t=m_ribbon->addTab(tr("Home"));

    auto *cg=t->addGroup(tr("Clipboard"));
    auto *bX=new RibbonButton(QStringLiteral("cut"),tr("Cut"),RibbonButton::ButtonSize::Small,t);
    auto *bC=new RibbonButton(QStringLiteral("copy"),tr("Copy"),RibbonButton::ButtonSize::Small,t);
    auto *bV=new RibbonButton(QStringLiteral("paste"),tr("Paste"),RibbonButton::ButtonSize::Small,t);
    cg->addButton(bX);cg->addButton(bC);cg->addButton(bV);
    connect(bX,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->cut();});
    connect(bC,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->copy();});
    connect(bV,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->paste();});

    auto *fg=t->addGroup(tr("Formatting"));
    auto *bB=new RibbonButton(QStringLiteral("bold"),tr("Bold"),RibbonButton::ButtonSize::Small,t);
    auto *bI=new RibbonButton(QStringLiteral("italic"),tr("Italic"),RibbonButton::ButtonSize::Small,t);
    auto *bS=new RibbonButton(QStringLiteral("strikethrough"),tr("Strike"),RibbonButton::ButtonSize::Small,t);
    auto *bCd=new RibbonButton(QStringLiteral("code"),tr("Code"),RibbonButton::ButtonSize::Small,t);
    fg->addButton(bB);fg->addButton(bI);fg->addButton(bS);fg->addButton(bCd);
    connect(bB,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->toggleBold();});
    connect(bI,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->toggleItalic();});
    connect(bS,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->toggleStrikethrough();});
    connect(bCd,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->toggleInlineCode();});

    auto *hg=t->addGroup(tr("Headings"));
    for(int i=1;i<=4;++i){auto *b=new RibbonButton(QStringLiteral("heading"),QString("H%1").arg(i),RibbonButton::ButtonSize::Small,t);hg->addButton(b);
        connect(b,&QToolButton::clicked,this,[this,i](){if(auto *e=m_editorTabs->currentEditor())e->insertHeading(i);});}

    auto *lg=t->addGroup(tr("Lists"));
    auto *bBl=new RibbonButton(QStringLiteral("bullet-list"),tr("Bullet"),RibbonButton::ButtonSize::Small,t);
    auto *bNm=new RibbonButton(QStringLiteral("numbered-list"),tr("Number"),RibbonButton::ButtonSize::Small,t);
    auto *bTk=new RibbonButton(QStringLiteral("task-list"),tr("Task"),RibbonButton::ButtonSize::Small,t);
    auto *bQt=new RibbonButton(QStringLiteral("quote"),tr("Quote"),RibbonButton::ButtonSize::Small,t);
    lg->addButton(bBl);lg->addButton(bNm);lg->addButton(bTk);lg->addButton(bQt);
    connect(bBl,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->toggleBulletList();});
    connect(bNm,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->toggleNumberedList();});
    connect(bTk,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->toggleTaskList();});
    connect(bQt,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->toggleBlockquote();});
}

void MainWindow::setupInsertTab()
{
    auto *t=m_ribbon->addTab(tr("Insert"));
    auto *eg=t->addGroup(tr("Elements"));
    auto *bL=new RibbonButton(QStringLiteral("link"),tr("Link"),RibbonButton::ButtonSize::Small,t);
    auto *bI=new RibbonButton(QStringLiteral("image"),tr("Image"),RibbonButton::ButtonSize::Small,t);
    auto *bT=new RibbonButton(QStringLiteral("table"),tr("Table"),RibbonButton::ButtonSize::Small,t);
    auto *bH=new RibbonButton(QStringLiteral("horizontal-rule"),tr("Line"),RibbonButton::ButtonSize::Small,t);
    eg->addButton(bL);eg->addButton(bI);eg->addButton(bT);eg->addButton(bH);
    connect(bL,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->insertLink();});
    connect(bI,&QToolButton::clicked,this,[this](){ImageDialog d(this);if(d.exec()==QDialog::Accepted)if(auto *e=m_editorTabs->currentEditor())e->insertImage(d.imagePath(),d.altText());});
    connect(bT,&QToolButton::clicked,this,[this](){TableDialog d(this);if(d.exec()==QDialog::Accepted)if(auto *e=m_editorTabs->currentEditor())e->insertTable(d.rows(),d.cols());});
    connect(bH,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->insertHorizontalRule();});
    auto *cg=t->addGroup(tr("Code"));
    auto *bCB=new RibbonButton(QStringLiteral("code-block"),tr("Code Block"),RibbonButton::ButtonSize::Small,t);
    auto *bM=new RibbonButton(QStringLiteral("math"),tr("Math"),RibbonButton::ButtonSize::Small,t);
    cg->addButton(bCB);cg->addButton(bM);
    connect(bCB,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->insertCodeBlock();});
    connect(bM,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->insertMathBlock();});
}

void MainWindow::setupViewTab()
{
    auto *t=m_ribbon->addTab(tr("View"));
    auto *lg=t->addGroup(tr("Layout"));
    auto *bE=new RibbonButton(QStringLiteral("editor"),tr("Editor"),RibbonButton::ButtonSize::Small,t);
    auto *bP=new RibbonButton(QStringLiteral("preview"),tr("Preview"),RibbonButton::ButtonSize::Small,t);
    auto *bS=new RibbonButton(QStringLiteral("split-horizontal"),tr("Split H"),RibbonButton::ButtonSize::Small,t);
    auto *bSV=new RibbonButton(QStringLiteral("split-vertical"),tr("Split V"),RibbonButton::ButtonSize::Small,t);
    lg->addButton(bE);lg->addButton(bP);lg->addButton(bS);lg->addButton(bSV);
    connect(bE,&QToolButton::clicked,this,[this](){setViewMode(0);});
    connect(bP,&QToolButton::clicked,this,[this](){setViewMode(1);});
    connect(bS,&QToolButton::clicked,this,[this](){setViewMode(2);});
    connect(bSV,&QToolButton::clicked,this,[this](){setViewMode(3);});
    auto *pg=t->addGroup(tr("Panels"));
    auto *bF=new RibbonButton(QStringLiteral("folder"),tr("Files"),RibbonButton::ButtonSize::Small,t);
    auto *bO=new RibbonButton(QStringLiteral("outline"),tr("Outline"),RibbonButton::ButtonSize::Small,t);
    pg->addButton(bF);pg->addButton(bO);
    // Checkable so the ribbon always shows which panels are open; the state is
    // re-synced from the actual widget visibility in toggleFileTree().
    bF->setCheckable(true);
    bO->setCheckable(true);
    bF->setChecked(true);
    bO->setChecked(true);
    m_btnFiles = bF;
    m_btnOutline = bO;
    connect(bF,&QToolButton::clicked,this,&MainWindow::toggleFileTree);
    connect(bO,&QToolButton::clicked,this,&MainWindow::toggleOutline);
    auto *sg=t->addGroup(tr("Search"));
    auto *bSr=new RibbonButton(QStringLiteral("find"),tr("Find"),RibbonButton::ButtonSize::Small,t);
    auto *bGS=new RibbonButton(QStringLiteral("find-all"),tr("Find All"),RibbonButton::ButtonSize::Small,t);
    sg->addButton(bSr);sg->addButton(bGS);
    connect(bSr,&QToolButton::clicked,this,&MainWindow::toggleSearch);
    connect(bGS,&QToolButton::clicked,this,&MainWindow::toggleGlobalSearch);
    auto *zg=t->addGroup(tr("Zoom"));
    auto *bZI=new RibbonButton(QStringLiteral("zoom-in"),tr("Zoom +"),RibbonButton::ButtonSize::Small,t);
    auto *bZO=new RibbonButton(QStringLiteral("zoom-out"),tr("Zoom -"),RibbonButton::ButtonSize::Small,t);
    auto *bZR=new RibbonButton(QStringLiteral("zoom-reset"),tr("Reset"),RibbonButton::ButtonSize::Small,t);
    zg->addButton(bZI);zg->addButton(bZO);zg->addButton(bZR);
    connect(bZI,&QToolButton::clicked,this,[this](){m_preview->zoomIn();});
    connect(bZO,&QToolButton::clicked,this,[this](){m_preview->zoomOut();});
    connect(bZR,&QToolButton::clicked,this,[this](){m_preview->resetZoom();});
}

void MainWindow::setupExportTab()
{
    auto *t=m_ribbon->addTab(tr("Export"));
    auto *g=t->addGroup(tr("Export As"));
    auto *b=new RibbonButton(QStringLiteral("export"),tr("Export..."),RibbonButton::ButtonSize::Large,t);
    g->addButton(b); connect(b,&QToolButton::clicked,this,&MainWindow::showExportDialog);
    auto *pg=t->addGroup(tr("Print"));
    auto *bp=new RibbonButton(QStringLiteral("print"),tr("Print"),RibbonButton::ButtonSize::Large,t);
    pg->addButton(bp); connect(bp,&QToolButton::clicked,this,&MainWindow::printDocument);
}

void MainWindow::setupToolsTab()
{
    auto *t=m_ribbon->addTab(tr("Tools"));
    auto *lg=t->addGroup(tr("Language"));
    auto *bL=new RibbonButton(QStringLiteral("language"),tr("Language"),RibbonButton::ButtonSize::Large,t);
    lg->addButton(bL); connect(bL,&QToolButton::clicked,this,&MainWindow::showLanguageDialog);
    auto *sg=t->addGroup(tr("Settings"));
    auto *bS=new RibbonButton(QStringLiteral("settings"),tr("Preferences"),RibbonButton::ButtonSize::Large,t);
    sg->addButton(bS); connect(bS,&QToolButton::clicked,this,&MainWindow::showSettingsDialog);
    auto *tg=t->addGroup(tr("Theme"));
    auto *bT=new RibbonButton(QStringLiteral("palette"),tr("Colors"),RibbonButton::ButtonSize::Large,t);
    tg->addButton(bT); connect(bT,&QToolButton::clicked,this,&MainWindow::showThemeCustomizeDialog);
    auto *dg=t->addGroup(tr("Document"));
    auto *bW=new RibbonButton(QStringLiteral("word-count"),tr("Statistics"),RibbonButton::ButtonSize::Large,t);
    dg->addButton(bW); connect(bW,&QToolButton::clicked,this,&MainWindow::showWordCountDialog);
    auto *hg=t->addGroup(tr("Help"));
    auto *bA=new RibbonButton(QStringLiteral("about"),tr("About"),RibbonButton::ButtonSize::Large,t);
    hg->addButton(bA); connect(bA,&QToolButton::clicked,this,&MainWindow::showAboutDialog);
}

void MainWindow::setupCentralArea()
{
    // Region widths come from DesignTokens so the three panels agree on a
    // single min/preferred/max progression instead of three ad-hoc ranges.
    m_fileTree=new FileTreeView(this);
    m_fileTree->setMinimumWidth(tokens::SidebarMin);
    m_fileTree->setMaximumWidth(tokens::SidebarMax);
    m_editorTabs=new EditorTabWidget(this);
    m_preview=new PreviewPanel(this);
    m_preview->setPreviewTheme(AppConfig::instance().previewTheme());
    m_preview->setDarkMode(ThemeManager::instance().isDark());
    m_outline=new OutlineView(this);
    m_outline->setMinimumWidth(tokens::OutlineMin);
    m_outline->setMaximumWidth(tokens::OutlineMax);
    m_searchPanel=new SearchPanel(this); m_searchPanel->setVisible(false);
    m_searchPanel->setMinimumWidth(tokens::SearchMin);
    m_searchPanel->setMaximumWidth(tokens::SearchMax);
    m_centerSplitter=new QSplitter(Qt::Horizontal,this);
    m_centerSplitter->setHandleWidth(tokens::SplitterHandle);
    m_centerSplitter->addWidget(m_editorTabs); m_centerSplitter->addWidget(m_preview);
    m_centerSplitter->setStretchFactor(0,1); m_centerSplitter->setStretchFactor(1,1);
    m_centerSplitter->setSizes({1,1});
    auto *ls=new QSplitter(Qt::Vertical,this);
    ls->setHandleWidth(tokens::SplitterHandle);
    ls->addWidget(m_fileTree); ls->addWidget(m_searchPanel);
    ls->setStretchFactor(0,1); ls->setStretchFactor(1,1);
    m_mainSplitter=new QSplitter(Qt::Horizontal,this);
    m_mainSplitter->setHandleWidth(tokens::SplitterHandle);
    m_mainSplitter->addWidget(ls); m_mainSplitter->addWidget(m_centerSplitter); m_mainSplitter->addWidget(m_outline);
    m_mainSplitter->setStretchFactor(0,0); m_mainSplitter->setStretchFactor(1,1); m_mainSplitter->setStretchFactor(2,0);
    // Sidebars keep their preferred width; the centre takes the remainder.
    m_mainSplitter->setSizes({tokens::SidebarPreferred, tokens::CenterPreferred,
                              tokens::OutlinePreferred});
    setCentralWidget(m_mainSplitter);
}

void MainWindow::setupStatusBar()
{
    m_statusBar=new StatusBar(this); setStatusBar(m_statusBar);
    m_statusBar->setLanguage(TranslationManager::instance().currentLanguageInfo().nativeName);
    connect(m_statusBar,&StatusBar::languageButtonClicked,this,&MainWindow::showLanguageDialog);
    // Both chips were emitted and never wired up, so clicking them did nothing.
    connect(m_statusBar,&StatusBar::encodingButtonClicked,this,&MainWindow::showEncodingMenu);
    connect(m_statusBar,&StatusBar::viewModeButtonClicked,this,&MainWindow::cycleViewMode);
}

void MainWindow::setupShortcuts()
{
    new QShortcut(QKeySequence::New,this,[this](){newFile();});
    new QShortcut(QKeySequence::Open,this,[this](){openFileDialog();});
    new QShortcut(QKeySequence::Save,this,[this](){saveFile();});
    new QShortcut(QKeySequence("Ctrl+Shift+S"),this,[this](){saveFileAs();});
    new QShortcut(QKeySequence::Close,this,[this](){m_editorTabs->closeTab(m_editorTabs->currentIndex());});
    new QShortcut(QKeySequence("Ctrl+Shift+P"),this,[this](){setViewMode(m_preview->isVisible()?0:2);});
    new QShortcut(QKeySequence("Ctrl+Shift+E"),this,[this](){toggleFileTree();});
    new QShortcut(QKeySequence("Ctrl+Shift+L"),this,[this](){showLanguageDialog();});
    new QShortcut(QKeySequence::ZoomIn,this,[this](){m_preview->zoomIn();});
    new QShortcut(QKeySequence::ZoomOut,this,[this](){m_preview->zoomOut();});
    new QShortcut(QKeySequence::Find,this,[this](){toggleSearch();});
    new QShortcut(QKeySequence("Ctrl+Shift+F"),this,[this](){toggleGlobalSearch();});
    new QShortcut(QKeySequence("Ctrl+H"),this,[this](){toggleSearch();});
    new QShortcut(QKeySequence("F3"),this,[this](){onFindNext();});
    new QShortcut(QKeySequence("Shift+F3"),this,[this](){onFindPrev();});
    new QShortcut(QKeySequence("Escape"),this,[this](){
        if(m_searchPanel->isVisible()){m_searchPanel->setVisible(false);onSearchCleared();if(auto *e=m_editorTabs->currentEditor())e->setFocus();}
    });
    for(int i=1;i<=6;++i) new QShortcut(QKeySequence(QString("Ctrl+%1").arg(i)),this,[this,i](){if(auto *e=m_editorTabs->currentEditor())e->insertHeading(i);});
    new QShortcut(QKeySequence("Ctrl+P"),this,[this](){printDocument();});
    new QShortcut(QKeySequence("Ctrl+Shift+X"),this,[this](){showExportDialog();});
    new QShortcut(QKeySequence("F11"),this,[this](){isFullScreen()?showNormal():showFullScreen();});
}

void MainWindow::connectSignals()
{
    connect(m_editorTabs,&EditorTabWidget::editorContentChanged,this,&MainWindow::onEditorContentChanged);
    connect(m_editorTabs,&EditorTabWidget::currentEditorChanged,this,[this](MarkdownEditor *ed){
        if(!ed) return;
        connect(ed,&MarkdownEditor::cursorPositionInfo,this,&MainWindow::onCursorPositionChanged,Qt::UniqueConnection);
        connect(ed,&MarkdownEditor::wordCountChanged,this,&MainWindow::onWordCountChanged,Qt::UniqueConnection);
        m_statusBar->setEncoding(ed->detectedEncoding());
        const QString suffix=QFileInfo(ed->filePath()).suffix().toLower();
        QString fileType=tr("Markdown");
        if(suffix==QLatin1String("txt")) fileType=tr("Plain Text");
        else if(!ed->filePath().isEmpty() && suffix!=QLatin1String("md")
                && suffix!=QLatin1String("markdown") && suffix!=QLatin1String("mdown"))
            fileType=suffix.isEmpty()?tr("Text"):suffix.toUpper();
        m_statusBar->setFileType(fileType);
        m_preview->scrollToTop();
        onEditorContentChanged(ed->toPlainText());
        // Counters and the cursor cell belong to the document that is now in
        // front; without a recount they kept the previous tab's numbers.
        ed->refreshStatusInfo();
        if(m_syncScroll) delete m_syncScroll;
        m_syncScroll=new SyncScroll(ed,m_preview,this);
    });
    connect(m_fileTree,&FileTreeView::fileActivated,this,&MainWindow::openFile);
    connect(m_outline,&OutlineView::headingClicked,this,[this](int ln,const QString &anchorId){
        if(auto *e=m_editorTabs->currentEditor()){
            QTextBlock blk=e->document()->findBlockByLineNumber(ln-1);
            if(blk.isValid()){QTextCursor c(blk);e->setTextCursor(c);e->centerCursor();e->setFocus();}
        }
        // Bring the preview to the same heading (architecture plan: outline navigation)
        if(!anchorId.isEmpty()) m_preview->scrollToHeading(anchorId);
    });
    connect(&TranslationManager::instance(),&TranslationManager::languageChanged,this,[this](const QString&){retranslateUi();});
    connect(&ThemeManager::instance(),&ThemeManager::themeChanged,this,[this](ThemeManager::Theme){
        applyThemeIcons();
        bool dk=ThemeManager::instance().isDark();
        for(int i=0;i<m_editorTabs->count();++i) if(auto *e=m_editorTabs->editorAt(i)) e->setDarkMode(dk);
        m_preview->setDarkMode(dk);
    });
    connect(m_preview,&PreviewPanel::themeSelected,this,[](const QString &themeId){
        AppConfig::instance().setPreviewTheme(themeId);
    });
    connect(m_searchPanel,&SearchPanel::findRequested,this,&MainWindow::onSearchRequested);
    connect(m_searchPanel,&SearchPanel::findNextRequested,this,&MainWindow::onFindNext);
    connect(m_searchPanel,&SearchPanel::findPrevRequested,this,&MainWindow::onFindPrev);
    connect(m_searchPanel,&SearchPanel::replaceRequested,this,&MainWindow::onReplaceRequested);
    connect(m_searchPanel,&SearchPanel::replaceAllRequested,this,&MainWindow::onReplaceAllRequested);
    connect(m_searchPanel,&SearchPanel::searchCleared,this,&MainWindow::onSearchCleared);
    connect(m_searchPanel,&SearchPanel::globalResultActivated,this,&MainWindow::onGlobalResultActivated);
    connect(m_fileTree,&FileTreeView::rootPathChanged,m_searchPanel,&SearchPanel::setSearchRootDir);
    connect(m_ribbon->quickAccessToolbar(),&QuickAccessToolbar::openRecentFile,this,&MainWindow::openFile);
}

void MainWindow::newFile(){m_editorTabs->newTab();}

void MainWindow::openFileDialog()
{
    QString p=QFileDialog::getOpenFileName(this,tr("Open File"),AppConfig::instance().lastOpenDir(),
        tr("Markdown Files (*.md *.markdown *.mdown);;Text Files (*.txt);;All Files (*)"));
    if(!p.isEmpty()) openFile(p);
}

void MainWindow::openFile(const QString &path)
{
    auto *ed=m_editorTabs->openFile(path);
    if(ed){
        AppConfig::instance().setLastOpenDir(QFileInfo(path).absolutePath());
        RecentFiles::instance().addFile(path);
        setWindowTitle(QString("MDRead - %1").arg(QFileInfo(path).fileName()));
        m_statusBar->setEncoding(ed->detectedEncoding());
    }
}

void MainWindow::saveFile(){m_editorTabs->saveCurrentFile();}
void MainWindow::saveFileAs()
{
    QString p=QFileDialog::getSaveFileName(this,tr("Save File As"),{},tr("Markdown Files (*.md);;All Files (*)"));
    if(!p.isEmpty()) m_editorTabs->saveCurrentFileAs(p);
}

void MainWindow::onEditorContentChanged(const QString &md)
{
    auto r=m_parser->parse(md);
    // Relative images resolve against the current document's folder. An
    // unsaved buffer has no folder, so the base must be cleared rather than
    // left pointing at the previously opened document.
    auto *ed=m_editorTabs->currentEditor();
    const QString basePath = (ed && !ed->filePath().isEmpty())
                                 ? QFileInfo(ed->filePath()).absolutePath()+"/"
                                 : QString();
    m_preview->setBaseUrl(basePath.isEmpty() ? QString()
                                             : QUrl::fromLocalFile(basePath).toString());
    m_preview->updatePreview(r.html);
    QVector<OutlineView::HeadingInfo> oh;
    for(const auto &h:r.headings) oh.append({h.level,h.text,h.lineNumber,h.anchorId});
    m_outline->updateOutline(oh);
}

void MainWindow::onCursorPositionChanged(int l,int c)
{
    m_statusBar->setCursorPosition(l,c);
    // The outline tracks the caret so the panel shows the current section.
    m_outline->setCurrentLine(l);
}
void MainWindow::onWordCountChanged(int w,int c){m_statusBar->setWordCount(w,c);}
void MainWindow::toggleFileTree()
{
    // Keep the ribbon toggle honest even when the panel is hidden elsewhere.
    const bool visible=!m_fileTree->isVisible();
    m_fileTree->setVisible(visible);
    AppConfig::instance().setShowFileTree(visible);
    if(m_btnFiles) m_btnFiles->setChecked(visible);
}

void MainWindow::toggleOutline()
{
    const bool visible=!m_outline->isVisible();
    m_outline->setVisible(visible);
    AppConfig::instance().setShowOutline(visible);
    if(m_btnOutline) m_btnOutline->setChecked(visible);
}

void MainWindow::setViewMode(int m)
{
    m_viewMode = qBound(0, m, 3);
    if(m_viewMode==3){
        m_editorTabs->setVisible(true);m_preview->setVisible(true);
        m_centerSplitter->setOrientation(Qt::Vertical);
        m_centerSplitter->setSizes({1,1});
        m_statusBar->setViewMode(StatusBar::ViewMode::SplitVertical);
        AppConfig::instance().setViewMode(AppConfig::ViewMode::SplitVertical);
        return;
    }
    if(m_centerSplitter->orientation()!=Qt::Horizontal)
        m_centerSplitter->setOrientation(Qt::Horizontal);
    switch(m_viewMode){
    case 0:
        m_editorTabs->setVisible(true);m_preview->setVisible(false);
        m_statusBar->setViewMode(StatusBar::ViewMode::Editor);
        AppConfig::instance().setViewMode(AppConfig::ViewMode::EditorOnly);
        break;
    case 1:
        m_editorTabs->setVisible(false);m_preview->setVisible(true);
        m_statusBar->setViewMode(StatusBar::ViewMode::Preview);
        AppConfig::instance().setViewMode(AppConfig::ViewMode::PreviewOnly);
        break;
    default:
        m_editorTabs->setVisible(true);m_preview->setVisible(true);
        m_centerSplitter->setSizes({1,1});
        m_statusBar->setViewMode(StatusBar::ViewMode::SplitHorizontal);
        AppConfig::instance().setViewMode(AppConfig::ViewMode::SplitHorizontal);
        break;
    }
}

void MainWindow::cycleViewMode()
{
    // Editor -> Preview -> Split H -> Split V -> Editor
    setViewMode((m_viewMode + 1) % 4);
}

void MainWindow::showEncodingMenu()
{
    auto *ed=m_editorTabs->currentEditor();
    if(!ed) return;
    if(ed->filePath().isEmpty()){
        m_statusBar->showMessage(tr("Save the document before changing its encoding."),4000);
        return;
    }

    QMenu menu(this);
    const QString current=ed->detectedEncoding();
    const QStringList codecs{"UTF-8","GBK","UTF-16LE","UTF-16BE"};
    for(const QString &codec:codecs){
        auto *act=menu.addAction(codec);
        act->setCheckable(true);
        act->setChecked(codec==current);
        // Do not offer a conversion this build cannot perform: some Qt builds
        // ship without the GBK converter.
        const QByteArray name=codec.toLatin1();
        const bool available=QStringDecoder(name.constData()).isValid()
                             && QStringEncoder(name.constData()).isValid();
        act->setEnabled(available);
        if(!available)
            act->setToolTip(tr("%1 is not available in this build.").arg(codec));
        connect(act,&QAction::triggered,this,[this,codec](){
            auto *e=m_editorTabs->currentEditor();
            if(!e) return;
            QString err;
            if(e->reloadWithEncoding(codec,&err)){
                m_statusBar->setEncoding(e->detectedEncoding());
                onEditorContentChanged(e->toPlainText());
                m_statusBar->showMessage(tr("Reopened as %1").arg(codec),3000);
            } else {
                m_statusBar->showMessage(err,5000);
            }
        });
    }
    menu.addSeparator();
    auto *hint=menu.addAction(tr("Changing the encoding re-reads the file from disk."));
    hint->setEnabled(false);
    menu.exec(QCursor::pos());
}

void MainWindow::applyDocumentSettings()
{
    // Single place that pushes AppConfig into the live widgets, used by both
    // SettingsDialog::settingsApplied and by the current-document hookup.
    const auto &cfg=AppConfig::instance();
    for(int i=0;i<m_editorTabs->count();++i){
        if(auto *e=m_editorTabs->editorAt(i)){
            e->setEditorFont(cfg.editorFont());
            e->setShowLineNumbers(cfg.showLineNumbers());
            e->setShowMiniMap(cfg.showMiniMap());
            e->setWordWrapModeEnabled(cfg.wordWrap());
            e->setDarkMode(ThemeManager::instance().isDark());
        }
    }
    m_preview->setPreviewTheme(cfg.previewTheme());
}

void MainWindow::showExportDialog()
{
    auto *ed=m_editorTabs->currentEditor();
    if(!ed){m_statusBar->showMessage(tr("No document to export"),3000);return;}
    ExportDialog d(this,ed->filePath());
    if(d.exec()!=QDialog::Accepted) return;
    runExport(d.format(),d.outputPath(),d.pageSize(),d.themeId(),d.includeToc(),d.marginMm());
}

void MainWindow::runExport(const QString &format,const QString &outputPath,
                           const QString &pageSize,const QString &themeId,
                           bool includeToc,int marginMm)
{
    auto *ed=m_editorTabs->currentEditor();
    if(!ed){m_statusBar->showMessage(tr("No document to export"),3000);return;}

    auto pr=m_parser->parse(ed->toPlainText());

    ExportEngine::ExportOptions o;
    o.outputPath=outputPath;
    o.themeCss=PreviewTheme::instance().themeCSS(themeId);
    o.includeToc=includeToc;
    o.darkMode=ThemeManager::instance().isDark();
    o.pageSize=pageSize;
    o.marginMm=marginMm;

    if(format==QLatin1String("pdf"))  o.format=ExportEngine::Format::PDF;
    else if(format==QLatin1String("html")) o.format=ExportEngine::Format::HTML;
    else if(format==QLatin1String("docx")) o.format=ExportEngine::Format::DOCX;
    else o.format=ExportEngine::Format::PNG;

    m_statusBar->showMessage(tr("Exporting..."),0);
    // One-shot connection tracked explicitly: Qt::UniqueConnection is not
    // reliable when the receiver is a lambda.
    if (m_exportConnection) disconnect(m_exportConnection);
    m_exportConnection = connect(m_exportEngine,&ExportEngine::exportFinished,this,
            [this](bool ok,const QString &msg){
        if (m_exportConnection) disconnect(m_exportConnection);
        m_statusBar->showMessage(
            ok?tr("Exported to %1").arg(msg):tr("Export failed: %1").arg(msg),5000);
    });
    m_exportEngine->exportDocument(pr.html,o);
}

void MainWindow::printDocument()
{
    if(!m_preview->isVisible()) setViewMode(2);
    m_preview->print();
}

void MainWindow::showWordCountDialog()
{
    auto *ed=m_editorTabs->currentEditor();
    if(!ed) return;
    QString text=ed->toPlainText();

    int words=0; bool inWord=false;
    for(const QChar &ch:text){if(ch.isLetterOrNumber()){if(!inWord){++words;inWord=true;}}else inWord=false;}

    int lines=text.count('\n')+1;
    int paragraphs=0;
    const auto blocks=text.split('\n');
    for(const QString &b:blocks) if(!b.trimmed().isEmpty()) ++paragraphs;

    int readingSec=qRound(words/200.0*60.0);
    QString readingTime;
    if(readingSec<60) readingTime=tr("%1 sec").arg(readingSec);
    else if(readingSec<3600) readingTime=tr("%1 min").arg(readingSec/60);
    else readingTime=tr("%1 hr %2 min").arg(readingSec/3600).arg((readingSec%3600)/60);

    QDialog d(this);
    d.setWindowTitle(tr("Document Statistics"));
    d.setMinimumWidth(tokens::DialogMinWidth);

    // A real grid rather than an HTML table in a QLabel: the two columns line
    // up with the dialog's content margin and values are selectable.
    auto *outer = ui::dialogLayout(&d);
    auto *grid = new QGridLayout();
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(tokens::Space24);
    grid->setVerticalSpacing(tokens::DialogRowSpacing);
    grid->setColumnStretch(1, 1);

    int statRow = 0;
    auto addRow = [&](const QString &key, const QString &value) {
        auto *k = new QLabel(key, &d);
        k->setObjectName(QStringLiteral("hintLabel"));
        auto *v = new QLabel(value, &d);
        v->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        v->setTextInteractionFlags(Qt::TextSelectableByMouse);
        grid->addWidget(k, statRow, 0);
        grid->addWidget(v, statRow, 1);
        ++statRow;
    };
    addRow(tr("Words"), QString::number(words));
    addRow(tr("Characters"), QString::number(text.length()));
    addRow(tr("Lines"), QString::number(lines));
    addRow(tr("Paragraphs"), QString::number(paragraphs));
    addRow(tr("Reading Time"), readingTime);

    outer->addLayout(grid);

    auto *btns = ui::dialogButtons(&d, QDialogButtonBox::Ok);
    ui::connectDialogButtons(&d, btns);
    outer->addWidget(btns, 0, Qt::AlignRight);
    d.exec();
}
void MainWindow::showSettingsDialog()
{
    SettingsDialog d(this);
    // Apply is a live action: without this the new font, line numbers and
    // preview theme only appeared after a restart.
    connect(&d,&SettingsDialog::settingsApplied,this,&MainWindow::applyDocumentSettings);
    d.exec();
}
void MainWindow::showLanguageDialog(){LanguageDialog d(this);if(d.exec()==QDialog::Accepted&&!d.selectedLocale().isEmpty())TranslationManager::instance().switchLanguage(d.selectedLocale());}
void MainWindow::showAboutDialog(){AboutDialog d(this);d.exec();}
void MainWindow::showThemeCustomizeDialog(){ThemeCustomizeDialog d(this);d.exec();}

void MainWindow::toggleSearch()
{
    if(m_searchPanel->isVisible()){m_searchPanel->setVisible(false);onSearchCleared();}
    else{m_searchPanel->setVisible(true);m_searchPanel->activateFileSearch();}
}
void MainWindow::toggleGlobalSearch()
{
    m_searchPanel->setVisible(true);m_searchPanel->activateGlobalSearch();
    // Fall back to the current document's folder: with no workspace open the
    // search used to fail silently because the root was empty.
    QString root=m_fileTree->rootPath();
    if(root.isEmpty()){
        if(auto *ed=m_editorTabs->currentEditor(); ed && !ed->filePath().isEmpty())
            root=QFileInfo(ed->filePath()).absolutePath();
    }
    if(!root.isEmpty()) m_searchPanel->setSearchRootDir(root);
}

void MainWindow::onSearchRequested(const QString &kw,bool cs,bool ww,bool rx)
{
    m_currentSearchKeyword=kw;m_searchCaseSensitive=cs;m_searchWholeWord=ww;m_searchUseRegex=rx;
    auto *ed=m_editorTabs->currentEditor();if(!ed) return;
    MarkdownEditor::FindOptions o;o.caseSensitive=cs;o.wholeWord=ww;o.useRegex=rx;
    int cnt=ed->findAndHighlight(kw,o);m_searchPanel->setMatchInfo(ed->currentMatchIndex(),cnt);
}

void MainWindow::onFindNext()
{
    auto *ed=m_editorTabs->currentEditor();if(!ed||m_currentSearchKeyword.isEmpty()) return;
    MarkdownEditor::FindOptions o;o.caseSensitive=m_searchCaseSensitive;o.wholeWord=m_searchWholeWord;o.useRegex=m_searchUseRegex;
    ed->findNext(m_currentSearchKeyword,o);m_searchPanel->setMatchInfo(ed->currentMatchIndex(),ed->totalMatchCount());
}

void MainWindow::onFindPrev()
{
    auto *ed=m_editorTabs->currentEditor();if(!ed||m_currentSearchKeyword.isEmpty()) return;
    MarkdownEditor::FindOptions o;o.caseSensitive=m_searchCaseSensitive;o.wholeWord=m_searchWholeWord;o.useRegex=m_searchUseRegex;
    ed->findPrev(m_currentSearchKeyword,o);m_searchPanel->setMatchInfo(ed->currentMatchIndex(),ed->totalMatchCount());
}

void MainWindow::onReplaceRequested(const QString &f,const QString &r,bool cs,bool ww,bool rx)
{
    auto *ed=m_editorTabs->currentEditor();if(!ed) return;
    MarkdownEditor::FindOptions o;o.caseSensitive=cs;o.wholeWord=ww;o.useRegex=rx;
    ed->replaceCurrent(f,r,o);m_searchPanel->setMatchInfo(ed->currentMatchIndex(),ed->totalMatchCount());
}

void MainWindow::onReplaceAllRequested(const QString &f,const QString &r,bool cs,bool ww,bool rx)
{
    auto *ed=m_editorTabs->currentEditor();if(!ed) return;
    MarkdownEditor::FindOptions o;o.caseSensitive=cs;o.wholeWord=ww;o.useRegex=rx;
    int cnt=ed->replaceAll(f,r,o);m_searchPanel->setMatchInfo(-1,0);
    m_statusBar->showMessage(tr("Replaced %1 occurrences").arg(cnt),3000);
}

void MainWindow::onSearchCleared(){if(auto *e=m_editorTabs->currentEditor())e->clearSearchHighlights();m_currentSearchKeyword.clear();}

void MainWindow::onGlobalResultActivated(const QString &fp,int ln,int col)
{
    openFile(fp);
    auto *ed=m_editorTabs->currentEditor();if(!ed) return;
    QTextBlock blk=ed->document()->findBlockByLineNumber(ln-1);if(!blk.isValid()) return;
    QTextCursor c(blk);c.movePosition(QTextCursor::Right,QTextCursor::MoveAnchor,col);
    ed->setTextCursor(c);ed->centerCursor();ed->setFocus();
}

void MainWindow::applyThemeIcons()
{
    const bool dark = ThemeManager::instance().isDark();
    IconProvider::instance().setPalette(
        dark ? QColor("#d8d8d8") : QColor("#3b3a39"),
        dark ? QColor("#6fb2f2") : QColor("#2b579a"),
        dark);
}

void MainWindow::changeEvent(QEvent *e){if(e->type()==QEvent::LanguageChange) retranslateUi();QMainWindow::changeEvent(e);}

void MainWindow::retranslateUi()
{
    setWindowTitle("MDRead");m_ribbon->retranslateUi();m_statusBar->retranslateUi();
    m_fileTree->retranslateUi();m_outline->retranslateUi();m_searchPanel->retranslateUi();
    m_statusBar->setLanguage(TranslationManager::instance().currentLanguageInfo().nativeName);
    auto *tw=m_ribbon->tabWidget();
    if(tw->count()>=5){tw->setTabText(0,tr("Home"));tw->setTabText(1,tr("Insert"));tw->setTabText(2,tr("View"));tw->setTabText(3,tr("Export"));tw->setTabText(4,tr("Tools"));}

    // Command labels and group captions were created with tr() once. Re-run
    // translation from their stored source strings instead of rebuilding UI.
    const auto retr = [](const QString &src) -> QString {
        if (src.isEmpty()) return src;
        const QByteArray utf8 = src.toUtf8();
        return QCoreApplication::translate("mdread::MainWindow", utf8.constData());
    };
    const auto buttons = findChildren<RibbonButton *>();
    for (auto *b : buttons) {
        const QString src = b->property("trSource").toString();
        if (src.isEmpty()) continue;
        const QString text = retr(src);
        b->setText(text);
        b->setToolTip(text);
    }
    const auto groups = findChildren<RibbonGroup *>();
    for (auto *g : groups)
        g->setTitle(retr(g->property("trSource").toString()));
}

void MainWindow::closeEvent(QCloseEvent *e)
{
    AppConfig::instance().setWindowGeometry(saveGeometry());AppConfig::instance().setWindowState(saveState());
    if(m_editorTabs->closeAllTabs()) e->accept(); else e->ignore();
}

} // namespace mdread
