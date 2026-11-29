#pragma once
#include <QWidget>
#include <QTabWidget>
#include <QLineEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QProgressBar>

namespace mdread {

class SearchEngine;

class SearchPanel : public QWidget
{
    Q_OBJECT
public:
    explicit SearchPanel(QWidget *parent = nullptr);
    void activateFileSearch();
    void activateGlobalSearch();
    void setSearchRootDir(const QString &dir);
    void retranslateUi();

signals:
    void findRequested(const QString &text, bool caseSensitive, bool wholeWord, bool regex);
    void findNextRequested();
    void findPrevRequested();
    void replaceRequested(const QString &find, const QString &replace,
                          bool caseSensitive, bool wholeWord, bool regex);
    void replaceAllRequested(const QString &find, const QString &replace,
                             bool caseSensitive, bool wholeWord, bool regex);
    void searchCleared();
    void globalResultActivated(const QString &filePath, int lineNumber, int column);

public slots:
    void setMatchInfo(int currentIndex, int totalCount);

private:
    void setupUi();
    QWidget *createFileSearchPage();
    QWidget *createGlobalSearchPage();
    void onFileSearchTextChanged(const QString &text);
    void onGlobalSearchTriggered();
    void onGlobalResultDoubleClicked(QTreeWidgetItem *item, int column);

    QTabWidget *m_tabs;
    QLabel *m_titleLabel = nullptr;
    QLineEdit *m_fileFindEdit;
    QLineEdit *m_fileReplaceEdit;
    QCheckBox *m_fileCaseSensitive;
    QCheckBox *m_fileWholeWord;
    QCheckBox *m_fileUseRegex;
    QPushButton *m_btnFilePrev;
    QPushButton *m_btnFileNext;
    QPushButton *m_btnFileReplace;
    QPushButton *m_btnFileReplaceAll;
    QLabel *m_fileMatchLabel;
    QLineEdit *m_globalFindEdit;
    QLineEdit *m_globalFileFilter;
    QCheckBox *m_globalCaseSensitive;
    QCheckBox *m_globalWholeWord;
    QCheckBox *m_globalUseRegex;
    QPushButton *m_btnGlobalSearch;
    QPushButton *m_btnGlobalStop;
    QLabel *m_globalStatusLabel;
    QProgressBar *m_globalProgress;
    QTreeWidget *m_globalResultsTree;
    SearchEngine *m_searchEngine;
    QString m_searchRootDir;
    bool m_globalSearchRunning = false;
};

} // namespace mdread
