#pragma once
#include <QMainWindow>
#include <QSplitter>
#include <QAction>
#include <QMap>
#include <QObject>

namespace mdread {

class RibbonBar;
class RibbonButton;
class EditorTabWidget;
class PreviewPanel;
class FileTreeView;
class OutlineView;
class SearchPanel;
class StatusBar;
class SyncScroll;
class MarkdownParser;
class MarkdownEditor;
class SearchEngine;
class ExportEngine;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    void openFile(const QString &path);

protected:
    void changeEvent(QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    void setupUi();
    void setupRibbon();
    void setupHomeTab();
    void setupInsertTab();
    void setupViewTab();
    void setupExportTab();
    void setupToolsTab();
    void setupCentralArea();
    void setupStatusBar();
    void setupShortcuts();
    void connectSignals();
    void applyThemeIcons();
    void retranslateUi();

    void newFile();
    void openFileDialog();
    void saveFile();
    void saveFileAs();
    void onEditorContentChanged(const QString &markdown);
    void onCursorPositionChanged(int line, int col);
    void onWordCountChanged(int words, int chars);
    void toggleFileTree();
    void toggleOutline();
    void setViewMode(int mode);
    void cycleViewMode();
    void showEncodingMenu();
    void applyDocumentSettings();
    void showExportDialog();
    void showSettingsDialog();
    void showLanguageDialog();
    void showAboutDialog();
    void showThemeCustomizeDialog();
    void showWordCountDialog();
    void printDocument();
    void runExport(const QString &format, const QString &outputPath,
                   const QString &pageSize, const QString &themeId,
                   bool includeToc, int marginMm);

    void onSearchRequested(const QString &kw, bool cs, bool ww, bool rx);
    void onFindNext();
    void onFindPrev();
    void onReplaceRequested(const QString &f, const QString &r, bool cs, bool ww, bool rx);
    void onReplaceAllRequested(const QString &f, const QString &r, bool cs, bool ww, bool rx);
    void onSearchCleared();
    void onGlobalResultActivated(const QString &fp, int ln, int col);
    void toggleSearch();
    void toggleGlobalSearch();

    RibbonBar *m_ribbon;
    EditorTabWidget *m_editorTabs;
    PreviewPanel *m_preview;
    FileTreeView *m_fileTree;
    OutlineView *m_outline;
    SearchPanel *m_searchPanel;
    StatusBar *m_statusBar;
    SyncScroll *m_syncScroll;
    MarkdownParser *m_parser;
    SearchEngine *m_searchEngine;
    ExportEngine *m_exportEngine;
    QSplitter *m_mainSplitter;
    QSplitter *m_centerSplitter;
    RibbonButton *m_btnFiles = nullptr;
    RibbonButton *m_btnOutline = nullptr;
    int m_viewMode = 2;
    QMap<QString, RibbonButton *> m_ribbonButtons;
    QStringList m_tabLabels;
    QString m_currentSearchKeyword;
    QMetaObject::Connection m_exportConnection;
    bool m_searchCaseSensitive = false;
    bool m_searchWholeWord = false;
    bool m_searchUseRegex = false;
};

} // namespace mdread
