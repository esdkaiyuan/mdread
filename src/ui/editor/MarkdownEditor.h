#pragma once
#include <QPlainTextEdit>
#include <QString>
#include <QVector>
#include <QColor>
#include <QTextDocument>
#include <QRegularExpression>

class QPaintEvent;
class QResizeEvent;
class QTimer;

namespace mdread {

class SyntaxHighlighter;
class LineNumberArea;
class MiniMap;
class AutoCompleter;

struct MarkdownFindOptions {
    bool caseSensitive = false;
    bool wholeWord = false;
    bool useRegex = false;
};

class MarkdownEditor : public QPlainTextEdit
{
    Q_OBJECT
public:
    using FindOptions = MarkdownFindOptions;
    explicit MarkdownEditor(QWidget *parent = nullptr);
    ~MarkdownEditor() override;

    bool openFile(const QString &path);
    bool saveFile(const QString &path = {});
    bool saveFileAs(const QString &path);
    QString filePath() const { return m_filePath; }
    void setFilePath(const QString &path) { m_filePath = path; }
    bool isFileModified() const;
    QString fileName() const;

    void insertFormatting(const QString &prefix, const QString &suffix);
    void insertHeading(int level);
    void insertLink(const QString &url = {}, const QString &text = {});
    void insertImage(const QString &path = {}, const QString &alt = {});
    void insertTable(int rows, int cols);
    void insertCodeBlock(const QString &language = {});
    void insertMathBlock();
    void insertHorizontalRule();
    void toggleBold();
    void toggleItalic();
    void toggleStrikethrough();
    void toggleInlineCode();
    void toggleBlockquote();
    void toggleBulletList();
    void toggleNumberedList();
    void toggleTaskList();

    int lineNumberAreaWidth() const;
    void lineNumberAreaPaintEvent(QPaintEvent *event);

    int findAndHighlight(const QString &keyword, const FindOptions &opts = {});
    bool findNext(const QString &keyword, const FindOptions &opts = {});
    bool findPrev(const QString &keyword, const FindOptions &opts = {});
    bool replaceCurrent(const QString &keyword, const QString &replacement, const FindOptions &opts = {});
    int replaceAll(const QString &keyword, const QString &replacement, const FindOptions &opts = {});
    void clearSearchHighlights();
    int currentMatchIndex() const { return m_currentMatchIndex; }
    int totalMatchCount() const { return m_searchPositions.size(); }

    void setEditorFont(const QFont &font);
    void setDarkMode(bool dark);
    void setShowLineNumbers(bool show);
    void setShowMiniMap(bool show);
    void setWordWrapModeEnabled(bool wrap);

    QString detectedEncoding() const;

signals:
    void contentChanged(const QString &markdown);
    void cursorPositionInfo(int line, int col);
    void wordCountChanged(int wordCount, int charCount);
    void filePathChanged(const QString &path);
    void searchMatchesChanged(int currentIndex, int totalCount);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void updateLineNumberAreaWidth(int newBlockCount);
    void updateLineNumberArea(const QRect &rect, int dy);
    void highlightCurrentLine();
    void onTextChanged();
    void onCursorPositionChanged();

private:
    void setupEditor();
    void setupConnections();
    void handleTabKey();
    void handleReturnKey();
    void maybeShowCompleter();
    void insertCompletion(const QString &completion);
    void applyThemeColors();
    int updateViewportWidth() const;
    int countWords() const;
    QRegularExpression buildSearchRegex(const QString &keyword, const FindOptions &opts) const;
    QTextDocument::FindFlags buildSearchFlags(const FindOptions &opts, bool backward = false) const;

    SyntaxHighlighter *m_highlighter;
    LineNumberArea *m_lineNumberArea;
    MiniMap *m_miniMap = nullptr;
    AutoCompleter *m_completer = nullptr;
    QString m_filePath;
    QString m_encoding;
    bool m_showLineNumbers = true;
    bool m_showMiniMap = false;
    QColor m_currentLineBg;
    QColor m_searchBg;
    QColor m_searchCurrentBg;
    QColor m_lineNumberBg;
    QColor m_lineNumberFg;
    QColor m_lineNumberActiveFg;
    QColor m_searchFg;
    QTimer *m_contentChangeTimer;
    QVector<int> m_searchPositions;
    QVector<int> m_searchLengths;
    int m_currentMatchIndex = -1;
    QString m_lastSearchKeyword;
};

} // namespace mdread
