#pragma once

#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <QRegularExpression>
#include <QVector>

namespace mdread {

/**
 * SyntaxHighlighter - Markdown-aware syntax highlighter for the editor.
 * Highlights headings, bold, italic, code, links, images, lists, etc.
 */
class SyntaxHighlighter : public QSyntaxHighlighter
{
    Q_OBJECT

public:
    explicit SyntaxHighlighter(QTextDocument *parent = nullptr);

    void setDarkMode(bool dark);

protected:
    void highlightBlock(const QString &text) override;

private:
    struct HighlightRule {
        QRegularExpression pattern;
        QTextCharFormat format;
        int captureGroup = 0;
    };

    void setupRules();
    void setupLightFormats();
    void setupDarkFormats();

    QVector<HighlightRule> m_rules;
    bool m_darkMode = false;

    // Multi-line states
    enum BlockState { None = -1, InFencedCode = 1, InMathBlock = 2 };

    QTextCharFormat m_headingFormat;
    QTextCharFormat m_boldFormat;
    QTextCharFormat m_italicFormat;
    QTextCharFormat m_strikeFormat;
    QTextCharFormat m_codeInlineFormat;
    QTextCharFormat m_codeBlockFormat;
    QTextCharFormat m_linkFormat;
    QTextCharFormat m_imageFormat;
    QTextCharFormat m_listFormat;
    QTextCharFormat m_blockquoteFormat;
    QTextCharFormat m_hrFormat;
    QTextCharFormat m_htmlTagFormat;
    QTextCharFormat m_mathFormat;
    QTextCharFormat m_frontMatterFormat;

    QRegularExpression m_fenceStartPattern;
    QRegularExpression m_fenceEndPattern;
    QRegularExpression m_mathBlockStartPattern;
    QRegularExpression m_mathBlockEndPattern;
};

} // namespace mdread
