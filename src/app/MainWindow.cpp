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
#include "core/markdown/MarkdownParser.h"
#include "core/search/SearchEngine.h"
#include "core/i18n/TranslationManager.h"
#include "core/theme/ThemeManager.h"
#include "core/io/RecentFiles.h"
#include <QFileDialog>
#include <QShortcut>
#include <QEvent>
#include <QCloseEvent>
#include <QApplication>
#include <QStyle>
#include <QFileInfo>
#include <QTextBlock>

namespace mdread {

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    m_parser=new MarkdownParser(this); m_searchEngine=new SearchEngine(this); m_syncScroll=nullptr;
    setupUi(); setupShortcuts(); connectSignals();
    auto &cfg=AppConfig::instance();
    if(!cfg.windowGeometry().isEmpty()) restoreGeometry(cfg.windowGeometry()); else resize(1280,800);
    if(!cfg.windowState().isEmpty()) restoreState(cfg.windowState());
    m_editorTabs->newTab();
}
MainWindow::~MainWindow()=default;

void MainWindow::setupUi() { setWindowTitle("MDRead"); setMinimumSize(900,600); setupRibbon(); setupCentralArea(); setupStatusBar(); }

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
    auto *t=m_ribbon->addTab(tr("Home")); auto sty=QApplication::style();
    auto *cg=t->addGroup(tr("Clipboard"));
    auto *bX=new RibbonButton(sty->standardIcon(QStyle::SP_CommandLink),tr("Cut"),RibbonButton::ButtonSize::Small,t);
    auto *bC=new RibbonButton(sty->standardIcon(QStyle::SP_FileDialogInfoView),tr("Copy"),RibbonButton::ButtonSize::Small,t);
    auto *bV=new RibbonButton(sty->standardIcon(QStyle::SP_FileDialogContentsView),tr("Paste"),RibbonButton::ButtonSize::Small,t);
    cg->addButton(bX);cg->addButton(bC);cg->addButton(bV);
    connect(bX,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->cut();});
    connect(bC,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->copy();});
    connect(bV,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->paste();});

    auto *fg=t->addGroup(tr("Formatting"));
    auto *bB=new RibbonButton(QIcon(),tr("Bold"),RibbonButton::ButtonSize::Small,t);
    auto *bI=new RibbonButton(QIcon(),tr("Italic"),RibbonButton::ButtonSize::Small,t);
    auto *bS=new RibbonButton(QIcon(),tr("Strike"),RibbonButton::ButtonSize::Small,t);
    auto *bCd=new RibbonButton(QIcon(),tr("Code"),RibbonButton::ButtonSize::Small,t);
    fg->addButton(bB);fg->addButton(bI);fg->addButton(bS);fg->addButton(bCd);
    connect(bB,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->toggleBold();});
    connect(bI,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->toggleItalic();});
    connect(bS,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->toggleStrikethrough();});
    connect(bCd,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->toggleInlineCode();});

    auto *hg=t->addGroup(tr("Headings"));
    for(int i=1;i<=4;++i){auto *b=new RibbonButton(QIcon(),QString("H%1").arg(i),RibbonButton::ButtonSize::Small,t);hg->addButton(b);
        connect(b,&QToolButton::clicked,this,[this,i](){if(auto *e=m_editorTabs->currentEditor())e->insertHeading(i);});}

    auto *lg=t->addGroup(tr("Lists"));
    auto *bBl=new RibbonButton(QIcon(),tr("Bullet"),RibbonButton::ButtonSize::Small,t);
    auto *bNm=new RibbonButton(QIcon(),tr("Number"),RibbonButton::ButtonSize::Small,t);
    auto *bTk=new RibbonButton(QIcon(),tr("Task"),RibbonButton::ButtonSize::Small,t);
    auto *bQt=new RibbonButton(QIcon(),tr("Quote"),RibbonButton::ButtonSize::Small,t);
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
    auto *bL=new RibbonButton(QIcon(),tr("Link"),RibbonButton::ButtonSize::Small,t);
    auto *bI=new RibbonButton(QIcon(),tr("Image"),RibbonButton::ButtonSize::Small,t);
    auto *bT=new RibbonButton(QIcon(),tr("Table"),RibbonButton::ButtonSize::Small,t);
    auto *bH=new RibbonButton(QIcon(),tr("Line"),RibbonButton::ButtonSize::Small,t);
    eg->addButton(bL);eg->addButton(bI);eg->addButton(bT);eg->addButton(bH);
    connect(bL,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->insertLink();});
    connect(bI,&QToolButton::clicked,this,[this](){ImageDialog d(this);if(d.exec()==QDialog::Accepted)if(auto *e=m_editorTabs->currentEditor())e->insertImage(d.imagePath(),d.altText());});
    connect(bT,&QToolButton::clicked,this,[this](){TableDialog d(this);if(d.exec()==QDialog::Accepted)if(auto *e=m_editorTabs->currentEditor())e->insertTable(d.rows(),d.cols());});
    connect(bH,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->insertHorizontalRule();});
    auto *cg=t->addGroup(tr("Code"));
    auto *bCB=new RibbonButton(QIcon(),tr("Code Block"),RibbonButton::ButtonSize::Small,t);
    auto *bM=new RibbonButton(QIcon(),tr("Math"),RibbonButton::ButtonSize::Small,t);
    cg->addButton(bCB);cg->addButton(bM);
    connect(bCB,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->insertCodeBlock();});
    connect(bM,&QToolButton::clicked,this,[this](){if(auto *e=m_editorTabs->currentEditor())e->insertMathBlock();});
}

void MainWindow::setupViewTab()
{
    auto *t=m_ribbon->addTab(tr("View"));
    auto *lg=t->addGroup(tr("Layout"));
    auto *bE=new RibbonButton(QIcon(),tr("Editor"),RibbonButton::ButtonSize::Small,t);
    auto *bP=new RibbonButton(QIcon(),tr("Preview"),RibbonButton::ButtonSize::Small,t);
    auto *bS=new RibbonButton(QIcon(),tr("Split"),RibbonButton::ButtonSize::Small,t);
    lg->addButton(bE);lg->addButton(bP);lg->addButton(bS);
    connect(bE,&QToolButton::clicked,this,[this](){setViewMode(0);});
    connect(bP,&QToolButton::clicked,this,[this](){setViewMode(1);});
    connect(bS,&QToolButton::clicked,this,[this](){setViewMode(2);});
    auto *pg=t->addGroup(tr("Panels"));
    auto *bF=new RibbonButton(QIcon(),tr("Files"),RibbonButton::ButtonSize::Small,t);
    auto *bO=new RibbonButton(QIcon(),tr("Outline"),RibbonButton::ButtonSize::Small,t);
    pg->addButton(bF);pg->addButton(bO);
    connect(bF,&QToolButton::clicked,this,&MainWindow::toggleFileTree);
    connect(bO,&QToolButton::clicked,this,&MainWindow::toggleOutline);
    auto *sg=t->addGroup(tr("Search"));
    auto *bSr=new RibbonButton(QIcon(),tr("Find"),RibbonButton::ButtonSize::Small,t);
    auto *bGS=new RibbonButton(QIcon(),tr("Find All"),RibbonButton::ButtonSize::Small,t);
    sg->addButton(bSr);sg->addButton(bGS);
    connect(bSr,&QToolButton::clicked,this,&MainWindow::toggleSearch);
    connect(bGS,&QToolButton::clicked,this,&MainWindow::toggleGlobalSearch);
    auto *zg=t->addGroup(tr("Zoom"));
    auto *bZI=new RibbonButton(QIcon(),tr("Zoom +"),RibbonButton::ButtonSize::Small,t);
    auto *bZO=new RibbonButton(QIcon(),tr("Zoom -"),RibbonButton::ButtonSize::Small,t);
    auto *bZR=new RibbonButton(QIcon(),tr("Reset"),RibbonButton::ButtonSize::Small,t);
    zg->addButton(bZI);zg->addButton(bZO);zg->addButton(bZR);
    connect(bZI,&QToolButton::clicked,this,[this](){m_preview->zoomIn();});
    connect(bZO,&QToolButton::clicked,this,[this](){m_preview->zoomOut();});
    connect(bZR,&QToolButton::clicked,this,[this](){m_preview->resetZoom();});
}

void MainWindow::setupExportTab()
{
    auto *t=m_ribbon->addTab(tr("Export"));
    auto *g=t->addGroup(tr("Export As"));
    auto *b=new RibbonButton(QIcon(),tr("Export..."),RibbonButton::ButtonSize::Large,t);
    g->addButton(b); connect(b,&QToolButton::clicked,this,&MainWindow::showExportDialog);
}

void MainWindow::setupToolsTab()
{
    auto *t=m_ribbon->addTab(tr("Tools"));
    auto *lg=t->addGroup(tr("Language"));
    auto *bL=new RibbonButton(QIcon(),tr("Language"),RibbonButton::ButtonSize::Large,t);
    lg->addButton(bL); connect(bL,&QToolButton::clicked,this,&MainWindow::showLanguageDialog);
    auto *sg=t->addGroup(tr("Settings"));
    auto *bS=new RibbonButton(QIcon(),tr("Preferences"),RibbonButton::ButtonSize::Large,t);
    sg->addButton(bS); connect(bS,&QToolButton::clicked,this,&MainWindow::showSettingsDialog);
    auto *tg=t->addGroup(tr("Theme"));
    auto *bT=new RibbonButton(QIcon(),tr("Customize\nColors"),RibbonButton::ButtonSize::Large,t);
    tg->addButton(bT); connect(bT,&QToolButton::clicked,this,&MainWindow::showThemeCustomizeDialog);
    auto *hg=t->addGroup(tr("Help"));
    auto *bA=new RibbonButton(QIcon(),tr("About"),RibbonButton::ButtonSize::Small,t);
    hg->addButton(bA); connect(bA,&QToolButton::clicked,this,&MainWindow::showAboutDialog);
}

void MainWindow::setupCentralArea()
{
    m_fileTree=new FileTreeView(this); m_fileTree->setMinimumWidth(180); m_fileTree->setMaximumWidth(320);
    m_editorTabs=new EditorTabWidget(this);
    m_preview=new PreviewPanel(this);
    m_outline=new OutlineView(this); m_outline->setMinimumWidth(160); m_outline->setMaximumWidth(280);
    m_searchPanel=new SearchPanel(this); m_searchPanel->setVisible(false);
    m_searchPanel->setMinimumWidth(260); m_searchPanel->setMaximumWidth(400);
    m_centerSplitter=new QSplitter(Qt::Horizontal,this);
    m_centerSplitter->addWidget(m_editorTabs); m_centerSplitter->addWidget(m_preview);
    m_centerSplitter->setStretchFactor(0,1); m_centerSplitter->setStretchFactor(1,1);
    m_centerSplitter->setSizes({500,500});
    auto *ls=new QSplitter(Qt::Vertical,this);
    ls->addWidget(m_fileTree); ls->addWidget(m_searchPanel);
    ls->setStretchFactor(0,1); ls->setStretchFactor(1,1);
    m_mainSplitter=new QSplitter(Qt::Horizontal,this);
    m_mainSplitter->addWidget(ls); m_mainSplitter->addWidget(m_centerSplitter); m_mainSplitter->addWidget(m_outline);
    m_mainSplitter->setStretchFactor(0,0); m_mainSplitter->setStretchFactor(1,1); m_mainSplitter->setStretchFactor(2,0);
    m_mainSplitter->setSizes({220,800,200});
    setCentralWidget(m_mainSplitter);
}

void MainWindow::setupStatusBar()
{
    m_statusBar=new StatusBar(this); setStatusBar(m_statusBar);
    m_statusBar->setLanguage(TranslationManager::instance().currentLanguageInfo().nativeName);
    connect(m_statusBar,&StatusBar::languageButtonClicked,this,&MainWindow::showLanguageDialog);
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
}

void MainWindow::connectSignals()
{
    connect(m_editorTabs,&EditorTabWidget::editorContentChanged,this,&MainWindow::onEditorContentChanged);
    connect(m_editorTabs,&EditorTabWidget::currentEditorChanged,this,[this](MarkdownEditor *ed){
        if(!ed) return;
        connect(ed,&MarkdownEditor::cursorPositionInfo,this,&MainWindow::onCursorPositionChanged,Qt::UniqueConnection);
        connect(ed,&MarkdownEditor::wordCountChanged,this,&MainWindow::onWordCountChanged,Qt::UniqueConnection);
        onEditorContentChanged(ed->toPlainText());
        if(m_syncScroll) delete m_syncScroll;
        m_syncScroll=new SyncScroll(ed,m_preview,this);
    });
    connect(m_fileTree,&FileTreeView::fileActivated,this,&MainWindow::openFile);
    connect(m_outline,&OutlineView::headingClicked,this,[this](int ln,const QString&){
        if(auto *e=m_editorTabs->currentEditor()){QTextCursor c(e->document()->findBlockByLineNumber(ln-1));e->setTextCursor(c);e->centerCursor();e->setFocus();}
    });
    connect(&TranslationManager::instance(),&TranslationManager::languageChanged,this,[this](const QString&){retranslateUi();});
    connect(&ThemeManager::instance(),&ThemeManager::themeChanged,this,[this](ThemeManager::Theme){
        bool dk=ThemeManager::instance().isDark();
        for(int i=0;i<m_editorTabs->count();++i) if(auto *e=m_editorTabs->editorAt(i)) e->setDarkMode(dk);
    });
    connect(m_searchPanel,&SearchPanel::findRequested,this,&MainWindow::onSearchRequested);
    connect(m_searchPanel,&SearchPanel::findNextRequested,this,&MainWindow::onFindNext);
    connect(m_searchPanel,&SearchPanel::findPrevRequested,this,&MainWindow::onFindPrev);
    connect(m_searchPanel,&SearchPanel::replaceRequested,this,&MainWindow::onReplaceRequested);
    connect(m_searchPanel,&SearchPanel::replaceAllRequested,this,&MainWindow::onReplaceAllRequested);
    connect(m_searchPanel,&SearchPanel::searchCleared,this,&MainWindow::onSearchCleared);
    connect(m_searchPanel,&SearchPanel::globalResultActivated,this,&MainWindow::onGlobalResultActivated);
    connect(m_fileTree,&FileTreeView::rootPathChanged,m_searchPanel,&SearchPanel::setSearchRootDir);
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
    if(ed){AppConfig::instance().setLastOpenDir(QFileInfo(path).absolutePath());RecentFiles::instance().addFile(path);setWindowTitle(QString("MDRead - %1").arg(QFileInfo(path).fileName()));}
}

void MainWindow::saveFile(){m_editorTabs->saveCurrentFile();}
void MainWindow::saveFileAs()
{
    QString p=QFileDialog::getSaveFileName(this,tr("Save File As"),{},tr("Markdown Files (*.md);;All Files (*)"));
    if(!p.isEmpty()) m_editorTabs->saveCurrentFileAs(p);
}

void MainWindow::onEditorContentChanged(const QString &md)
{
    auto r=m_parser->parse(md); m_preview->updatePreview(r.html);
    QVector<OutlineView::HeadingInfo> oh;
    for(const auto &h:r.headings) oh.append({h.level,h.text,h.lineNumber,h.anchorId});
    m_outline->updateOutline(oh);
}

void MainWindow::onCursorPositionChanged(int l,int c){m_statusBar->setCursorPosition(l,c);}
void MainWindow::onWordCountChanged(int w,int c){m_statusBar->setWordCount(w,c);}
void MainWindow::toggleFileTree(){m_fileTree->setVisible(!m_fileTree->isVisible());}
void MainWindow::toggleOutline(){m_outline->setVisible(!m_outline->isVisible());}

void MainWindow::setViewMode(int m)
{
    switch(m){
    case 0:m_editorTabs->setVisible(true);m_preview->setVisible(false);m_statusBar->setViewMode(tr("Editor"));break;
    case 1:m_editorTabs->setVisible(false);m_preview->setVisible(true);m_statusBar->setViewMode(tr("Preview"));break;
    default:m_editorTabs->setVisible(true);m_preview->setVisible(true);m_centerSplitter->setSizes({500,500});m_statusBar->setViewMode(tr("Split View"));break;
    }
}

void MainWindow::showExportDialog(){ExportDialog d(this);d.exec();}
void MainWindow::showSettingsDialog(){SettingsDialog d(this);d.exec();}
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
    if(!m_fileTree->rootPath().isEmpty()) m_searchPanel->setSearchRootDir(m_fileTree->rootPath());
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

void MainWindow::changeEvent(QEvent *e){if(e->type()==QEvent::LanguageChange) retranslateUi();QMainWindow::changeEvent(e);}

void MainWindow::retranslateUi()
{
    setWindowTitle("MDRead");m_ribbon->retranslateUi();m_statusBar->retranslateUi();
    m_fileTree->retranslateUi();m_outline->retranslateUi();m_searchPanel->retranslateUi();
    m_statusBar->setLanguage(TranslationManager::instance().currentLanguageInfo().nativeName);
    auto *tw=m_ribbon->tabWidget();
    if(tw->count()>=5){tw->setTabText(0,tr("Home"));tw->setTabText(1,tr("Insert"));tw->setTabText(2,tr("View"));tw->setTabText(3,tr("Export"));tw->setTabText(4,tr("Tools"));}
}

void MainWindow::closeEvent(QCloseEvent *e)
{
    AppConfig::instance().setWindowGeometry(saveGeometry());AppConfig::instance().setWindowState(saveState());
    if(m_editorTabs->closeAllTabs()) e->accept(); else e->ignore();
}

} // namespace mdread
