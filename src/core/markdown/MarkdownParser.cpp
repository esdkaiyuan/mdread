#include "MarkdownParser.h"

#include <QRegularExpression>
#include <QtConcurrent/QtConcurrent>

// cmark-gfm headers
extern "C" {
#include <cmark-gfm.h>
#include <cmark-gfm-core-extensions.h>
}

namespace mdread {

MarkdownParser::MarkdownParser(QObject *parent)
    : QObject(parent)
{
    // Register cmark-gfm extensions
    cmark_gfm_core_extensions_ensure_registered();
}

MarkdownParser::~MarkdownParser() = default;

MarkdownParser::ParseResult MarkdownParser::parse(const QString &markdown)
{
    ParseResult result;
    result.html = renderToHtml(markdown);
    result.headings = extractHeadingsFromText(markdown);
    result.wordCount = countWords(markdown);
    result.charCount = markdown.length();
    return result;
}

QFuture<MarkdownParser::ParseResult> MarkdownParser::parseAsync(const QString &markdown)
{
    return QtConcurrent::run([this, markdown]() {
        return parse(markdown);
    });
}

QVector<MarkdownParser::HeadingInfo> MarkdownParser::extractHeadings(const QString &markdown)
{
    return extractHeadingsFromText(markdown);
}

QString MarkdownParser::renderToHtml(const QString &markdown)
{
    QByteArray utf8 = markdown.toUtf8();

    // Create parser with extensions
    int options = CMARK_OPT_DEFAULT | CMARK_OPT_UNSAFE | CMARK_OPT_SMART;

    cmark_parser *parser = cmark_parser_new(options);

    // Attach extensions: table, strikethrough, autolink, tasklist
    const char *extensions[] = {"table", "strikethrough", "autolink", "tasklist"};
    for (const char *ext_name : extensions) {
        cmark_syntax_extension *ext = cmark_find_syntax_extension(ext_name);
        if (ext) {
            cmark_parser_attach_syntax_extension(parser, ext);
        }
    }

    cmark_parser_feed(parser, utf8.constData(), utf8.size());
    cmark_node *doc = cmark_parser_finish(parser);

    // Render to HTML
    char *html_cstr = cmark_render_html(doc, options, cmark_parser_get_syntax_extensions(parser));
    QString html = QString::fromUtf8(html_cstr);

    // Cleanup
    free(html_cstr);
    cmark_node_free(doc);
    cmark_parser_free(parser);

    // Post-process: add heading anchors
    QRegularExpression headingRe("<h([1-6])>(.*?)</h[1-6]>");
    html.replace(headingRe, [this](const QRegularExpressionMatch &match) -> QString {
        QString level = match.captured(1);
        QString text = match.captured(2);
        QString id = generateAnchorId(text);
        return QString("<h%1 id=\"%2\">%3</h%1>").arg(level, id, text);
    });

    return html;
}

QVector<MarkdownParser::HeadingInfo> MarkdownParser::extractHeadingsFromText(const QString &markdown)
{
    QVector<HeadingInfo> headings;
    QRegularExpression re("^(#{1,6})\\s+(.+)$", QRegularExpression::MultilineOption);

    auto it = re.globalMatch(markdown);
    int lineNumber = 0;
    int searchFrom = 0;

    while (it.hasNext()) {
        auto match = it.next();
        // Count lines up to this match
        int pos = match.capturedStart();
        while (searchFrom < pos) {
            if (markdown[searchFrom] == '\n')
                ++lineNumber;
            ++searchFrom;
        }

        HeadingInfo info;
        info.level = match.captured(1).length();
        info.text = match.captured(2).trimmed();
        info.lineNumber = lineNumber + 1;
        info.anchorId = generateAnchorId(info.text);
        headings.append(info);
    }

    return headings;
}

int MarkdownParser::countWords(const QString &text)
{
    int count = 0;
    bool inWord = false;
    for (const QChar &ch : text) {
        if (ch.isLetterOrNumber()) {
            if (!inWord) {
                ++count;
                inWord = true;
            }
        } else {
            inWord = false;
        }
    }
    return count;
}

QString MarkdownParser::generateAnchorId(const QString &text)
{
    // Strip HTML tags
    QString clean = text;
    clean.remove(QRegularExpression("<[^>]+>"));
    clean = clean.toLower().trimmed();
    clean.replace(QRegularExpression("[^a-z0-9\\u4e00-\\u9fff\\-_ ]"), "");
    clean.replace(QRegularExpression("\\s+"), "-");
    return clean;
}

} // namespace mdread
