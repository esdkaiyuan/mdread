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
    /// Re-read the file from disk forcing a specific codec ("UTF-8", "GBK",
    /// "UTF-16LE", "UTF-16BE"). Refuses while the buffer has unsaved edits.
    bool reloadWithEncoding(const QString &encoding, QString *error = nullptr);
    bool saveFile(const QString &path = {});
    bool saveFileAs(const QString &path);
    QString filePath() const { return m_filePath; }
    void setFilePath(const QString &path) { m_filePath = path; }
    bool isFileModified() const;
    /// Tab caption for a buffer that has no path yet ("Untitled 2").
    void setDisplayName(const QString &name) { m_displayName = name; }
    QString displayName() const { return m_displayName; }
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
    /// Re-emit the cursor and word-count signals for the current buffer. Used
    //  when the tab becomes active again and no edit occurred.
    void refreshStatusInfo();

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
    QString m_displayName;
    QString m_encoding;
    QString m_lineEnding = QStringLiteral("\n");
    bool m_utf8Bom = false;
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
