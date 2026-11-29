#pragma once

#include <QObject>
#include <QString>
#include <QVector>
#include <QFuture>

namespace mdread {

/**
 * MarkdownParser - Wrapper around cmark-gfm for parsing Markdown to HTML.
 */
class MarkdownParser : public QObject
{
    Q_OBJECT

public:
    struct HeadingInfo {
        int level;
        QString text;
        int lineNumber;
        QString anchorId;
    };

    struct ParseResult {
        QString html;
        QVector<HeadingInfo> headings;
        int wordCount = 0;
        int charCount = 0;
    };

    explicit MarkdownParser(QObject *parent = nullptr);
    ~MarkdownParser() override;

    /// Synchronous parse (for small documents)
    ParseResult parse(const QString &markdown);

    /// Asynchronous parse (for large documents)
    QFuture<ParseResult> parseAsync(const QString &markdown);

    /// Extract headings only (fast)
    QVector<HeadingInfo> extractHeadings(const QString &markdown);

private:
    QString renderToHtml(const QString &markdown);
    QVector<HeadingInfo> extractHeadingsFromText(const QString &markdown);
    int countWords(const QString &text);
    QString generateAnchorId(const QString &text);
};

} // namespace mdread
