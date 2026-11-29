#include "SearchEngine.h"

#include <QFile>
#include <QTextStream>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QTextBlock>
#include <QTextCursor>
#include <QtConcurrent/QtConcurrent>

namespace mdread {

SearchEngine::SearchEngine(QObject *parent)
    : QObject(parent)
{
}

// ─── Regex builder ──────────────────────────────────────────────

QRegularExpression SearchEngine::buildRegex(const SearchOptions &opts) const
{
    QString pattern;
    if (opts.useRegex) {
        pattern = opts.keyword;
    } else {
        pattern = QRegularExpression::escape(opts.keyword);
    }

    if (opts.wholeWord) {
        pattern = "\\b" + pattern + "\\b";
    }

    QRegularExpression::PatternOptions rxOpts = QRegularExpression::NoPatternOption;
    if (!opts.caseSensitive) {
        rxOpts |= QRegularExpression::CaseInsensitiveOption;
    }

    return QRegularExpression(pattern, rxOpts);
}

QTextDocument::FindFlags SearchEngine::buildFindFlags(const SearchOptions &opts) const
{
    QTextDocument::FindFlags flags;
    if (opts.caseSensitive)
        flags |= QTextDocument::FindCaseSensitively;
    if (opts.wholeWord)
        flags |= QTextDocument::FindWholeWords;
    return flags;
}

// ─── Single-file operations ─────────────────────────────────────

QVector<SearchEngine::MatchResult> SearchEngine::findAll(
    QTextDocument *doc, const SearchOptions &opts)
{
    QVector<MatchResult> results;
    if (!doc || opts.keyword.isEmpty())
        return results;

    QRegularExpression regex = buildRegex(opts);
    if (!regex.isValid())
        return results;

    QString text = doc->toPlainText();
    auto it = regex.globalMatch(text);

    while (it.hasNext()) {
        auto match = it.next();

        MatchResult mr;
        mr.column = match.capturedStart();
        mr.length = match.capturedLength();
        mr.matchedText = match.captured();

        // Calculate line number
        QTextBlock block = doc->findBlock(mr.column);
        mr.lineNumber = block.blockNumber() + 1;
        mr.lineText = block.text();
        mr.column = mr.column - block.position(); // column within line

        results.append(mr);
    }

    return results;
}

int SearchEngine::findNext(QTextDocument *doc, const SearchOptions &opts,
                           int fromPosition, bool wrapAround)
{
    if (!doc || opts.keyword.isEmpty())
        return -1;

    QTextDocument::FindFlags flags = buildFindFlags(opts);

    QTextCursor cursor;
    if (opts.useRegex) {
        QRegularExpression regex = buildRegex(opts);
        cursor = doc->find(regex, fromPosition, flags);
    } else {
        cursor = doc->find(opts.keyword, fromPosition, flags);
    }

    if (cursor.isNull() && wrapAround) {
        // Wrap around to beginning
        if (opts.useRegex) {
            QRegularExpression regex = buildRegex(opts);
            cursor = doc->find(regex, 0, flags);
        } else {
            cursor = doc->find(opts.keyword, 0, flags);
        }
    }

    return cursor.isNull() ? -1 : cursor.selectionStart();
}

int SearchEngine::findPrev(QTextDocument *doc, const SearchOptions &opts,
                           int fromPosition, bool wrapAround)
{
    if (!doc || opts.keyword.isEmpty())
        return -1;

    QTextDocument::FindFlags flags = buildFindFlags(opts) | QTextDocument::FindBackward;

    if (fromPosition < 0)
        fromPosition = doc->characterCount() - 1;

    QTextCursor cursor;
    if (opts.useRegex) {
        QRegularExpression regex = buildRegex(opts);
        cursor = doc->find(regex, fromPosition, flags);
    } else {
        cursor = doc->find(opts.keyword, fromPosition, flags);
    }

    if (cursor.isNull() && wrapAround) {
        // Wrap to end
        int endPos = doc->characterCount() - 1;
        if (opts.useRegex) {
            QRegularExpression regex = buildRegex(opts);
            cursor = doc->find(regex, endPos, flags);
        } else {
            cursor = doc->find(opts.keyword, endPos, flags);
        }
    }

    return cursor.isNull() ? -1 : cursor.selectionStart();
}

bool SearchEngine::replaceCurrent(QTextDocument *doc, const SearchOptions &opts,
                                  const QString &replacement, int cursorPos)
{
    if (!doc || opts.keyword.isEmpty())
        return false;

    QRegularExpression regex = buildRegex(opts);
    QTextCursor cursor(doc);
    cursor.setPosition(cursorPos);

    // Select the match at this position
    QTextDocument::FindFlags flags = buildFindFlags(opts);
    QTextCursor found;
    if (opts.useRegex)
        found = doc->find(regex, cursorPos, flags);
    else
        found = doc->find(opts.keyword, cursorPos, flags);

    if (found.isNull() || found.selectionStart() != cursorPos)
        return false;

    // Perform replacement
    found.beginEditBlock();
    if (opts.useRegex) {
        // Support backreferences in replacement
        QString replaced = found.selectedText();
        replaced = replaced.replace(regex, replacement);
        found.insertText(replaced);
    } else {
        found.insertText(replacement);
    }
    found.endEditBlock();

    return true;
}

int SearchEngine::replaceAll(QTextDocument *doc, const SearchOptions &opts,
                             const QString &replacement)
{
    if (!doc || opts.keyword.isEmpty())
        return 0;

    QRegularExpression regex = buildRegex(opts);
    if (!regex.isValid())
        return 0;

    QString text = doc->toPlainText();
    int count = 0;

    // Count matches first
    auto it = regex.globalMatch(text);
    while (it.hasNext()) {
        it.next();
        ++count;
    }

    if (count == 0)
        return 0;

    // Perform replacement
    QString newText = text.replace(regex, replacement);

    // Apply to document preserving undo history
    QTextCursor cursor(doc);
    cursor.beginEditBlock();
    cursor.select(QTextCursor::Document);
    cursor.insertText(newText);
    cursor.endEditBlock();

    return count;
}

// ─── Multi-file operations ──────────────────────────────────────

QStringList SearchEngine::collectFiles(const QString &rootDir,
                                        const QString &fileFilter) const
{
    QStringList files;
    QStringList filters = fileFilter.split(' ', Qt::SkipEmptyParts);

    QDirIterator dirIt(rootDir, filters,
                       QDir::Files | QDir::Readable,
                       QDirIterator::Subdirectories);

    while (dirIt.hasNext()) {
        files.append(dirIt.next());
    }

    return files;
}

QVector<SearchEngine::MatchResult> SearchEngine::searchSingleFile(
    const QString &filePath, const QRegularExpression &regex)
{
    QVector<MatchResult> results;

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return results;

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);

    int lineNum = 0;
    while (!in.atEnd()) {
        QString line = in.readLine();
        ++lineNum;

        auto it = regex.globalMatch(line);
        while (it.hasNext()) {
            auto match = it.next();
            MatchResult mr;
            mr.filePath = filePath;
            mr.lineNumber = lineNum;
            mr.column = match.capturedStart();
            mr.length = match.capturedLength();
            mr.lineText = line;
            mr.matchedText = match.captured();
            results.append(mr);
        }
    }

    return results;
}

SearchEngine::GlobalSearchResult SearchEngine::searchInFiles(
    const QString &rootDir, const SearchOptions &opts)
{
    GlobalSearchResult result;
    if (opts.keyword.isEmpty())
        return result;

    QElapsedTimer timer;
    timer.start();

    QRegularExpression regex = buildRegex(opts);
    if (!regex.isValid())
        return result;

    QStringList files = collectFiles(rootDir, opts.fileFilter);
    result.filesSearched = files.size();

    for (int i = 0; i < files.size(); ++i) {
        if (m_cancelRequested.load()) {
            result.filesSearched = i;
            break;
        }
        auto matches = searchSingleFile(files[i], regex);
        if (!matches.isEmpty()) {
            result.filesMatched++;
            result.totalMatches += matches.size();
            result.matches.append(matches);

            for (const auto &m : matches)
                emit matchFound(m);
        }
        emit searchProgress(i + 1, files.size());
    }

    result.durationMs = timer.elapsed();
    return result;
}

void SearchEngine::requestCancel()
{
    m_cancelRequested.store(true);
}

QFuture<SearchEngine::GlobalSearchResult> SearchEngine::searchInFilesAsync(
    const QString &rootDir, const SearchOptions &opts)
{
    // Reset on the calling (main) thread before the worker starts.
    m_cancelRequested.store(false);
    return QtConcurrent::run([this, rootDir, opts]() {
        return searchInFiles(rootDir, opts);
    });
}

} // namespace mdread
