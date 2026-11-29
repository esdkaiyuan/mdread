#pragma once

#include <QObject>
#include <QString>
#include <QVector>
#include <QFuture>
#include <QTextDocument>
#include <QRegularExpression>
#include <atomic>

namespace mdread {

/**
 * SearchEngine - Core search/replace engine for single-file and multi-file operations.
 *
 * Single-file: find/findNext/findPrev/replace/replaceAll within a QTextDocument.
 * Multi-file:  grep-like search across all files under a root directory,
 *              returning file paths, line numbers, and context.
 */
class SearchEngine : public QObject
{
    Q_OBJECT

public:
    /// Options for search operations
    struct SearchOptions {
        QString keyword;
        bool caseSensitive  = false;
        bool wholeWord      = false;
        bool useRegex       = false;
        QString fileFilter  = "*.md *.markdown *.txt"; // for multi-file
    };

    /// A single match within a file
    struct MatchResult {
        QString filePath;
        int lineNumber  = 0;   // 1-based
        int column      = 0;   // 0-based
        int length      = 0;
        QString lineText;      // full line content for display
        QString matchedText;   // the actual matched substring
    };

    /// Summary of multi-file search
    struct GlobalSearchResult {
        QVector<MatchResult> matches;
        int filesSearched = 0;
        int filesMatched  = 0;
        int totalMatches  = 0;
        qint64 durationMs = 0;
    };

    explicit SearchEngine(QObject *parent = nullptr);

    // ─── Single-file search (within a QTextDocument) ────────────

    /// Find all matches in the document, returns list of cursor positions
    QVector<MatchResult> findAll(QTextDocument *doc, const SearchOptions &opts);

    /// Find next match from a given cursor position; returns cursor position or -1
    int findNext(QTextDocument *doc, const SearchOptions &opts,
                 int fromPosition = 0, bool wrapAround = true);

    /// Find previous match
    int findPrev(QTextDocument *doc, const SearchOptions &opts,
                 int fromPosition = -1, bool wrapAround = true);

    /// Replace current selection if it matches, then find next
    bool replaceCurrent(QTextDocument *doc, const SearchOptions &opts,
                        const QString &replacement, int cursorPos);

    /// Replace all matches in document, returns count
    int replaceAll(QTextDocument *doc, const SearchOptions &opts,
                   const QString &replacement);

    // ─── Multi-file search (across directory) ───────────────────

    /// Search all files under rootDir matching fileFilter
    GlobalSearchResult searchInFiles(const QString &rootDir, const SearchOptions &opts);

    /// Async version of searchInFiles
    QFuture<GlobalSearchResult> searchInFilesAsync(const QString &rootDir,
                                                    const SearchOptions &opts);

    /// Cooperative cancellation for a running multi-file search.
    void requestCancel();
    bool isCancelRequested() const { return m_cancelRequested.load(); }

signals:
    void searchProgress(int filesProcessed, int totalFiles);
    void matchFound(const MatchResult &match);

private:
    QRegularExpression buildRegex(const SearchOptions &opts) const;
    QTextDocument::FindFlags buildFindFlags(const SearchOptions &opts) const;
    QVector<MatchResult> searchSingleFile(const QString &filePath,
                                           const QRegularExpression &regex);
    QStringList collectFiles(const QString &rootDir, const QString &fileFilter) const;
    std::atomic<bool> m_cancelRequested{false};
};

} // namespace mdread
