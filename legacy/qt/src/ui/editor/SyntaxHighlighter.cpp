#include "SyntaxHighlighter.h"
#include <QTextDocument>

namespace mdread {

namespace {

/// Consolas only ships on Windows; the rest of the list keeps inline and block
/// code monospaced instead of silently falling back to the body font.
QStringList monospaceFamilies()
{
    return {QStringLiteral("Consolas"), QStringLiteral("Menlo"),
            QStringLiteral("DejaVu Sans Mono"), QStringLiteral("monospace")};
}

} // namespace

SyntaxHighlighter::SyntaxHighlighter(QTextDocument *parent)
    : QSyntaxHighlighter(parent)
{
    setupLightFormats();
    setupRules();
}

void SyntaxHighlighter::setDarkMode(bool dark)
{
    m_darkMode = dark;
    if (dark)
        setupDarkFormats();
    else
        setupLightFormats();
    setupRules();
    rehighlight();
}

void SyntaxHighlighter::setupLightFormats()
{
    // Headings: blue, bold, larger
    m_headingFormat.setForeground(QColor("#2b579a"));
    m_headingFormat.setFontWeight(QFont::Bold);

    // Bold
    m_boldFormat.setFontWeight(QFont::Bold);
    m_boldFormat.setForeground(QColor("#333"));

    // Italic
    m_italicFormat.setFontItalic(true);
    m_italicFormat.setForeground(QColor("#555"));

    // Strikethrough
    m_strikeFormat.setFontStrikeOut(true);
    m_strikeFormat.setForeground(QColor("#888"));

    // Inline code
    m_codeInlineFormat.setFontFamilies(monospaceFamilies());
    m_codeInlineFormat.setForeground(QColor("#c7254e"));
    m_codeInlineFormat.setBackground(QColor("#f9f2f4"));

    // Code block
    m_codeBlockFormat.setFontFamilies(monospaceFamilies());
    m_codeBlockFormat.setForeground(QColor("#333"));
    m_codeBlockFormat.setBackground(QColor("#f5f5f5"));

    // Links
    m_linkFormat.setForeground(QColor("#0366d6"));
    m_linkFormat.setFontUnderline(true);

    // Images
    m_imageFormat.setForeground(QColor("#6f42c1"));

    // Lists
    m_listFormat.setForeground(QColor("#e36209"));

    // Blockquote
    m_blockquoteFormat.setForeground(QColor("#6a737d"));
    m_blockquoteFormat.setFontItalic(true);

    // Horizontal rule
    m_hrFormat.setForeground(QColor("#ccc"));

    // HTML tags
    m_htmlTagFormat.setForeground(QColor("#22863a"));

    // Math
    m_mathFormat.setForeground(QColor("#6f42c1"));
    m_mathFormat.setBackground(QColor("#f5f0ff"));

    // Front matter
    m_frontMatterFormat.setForeground(QColor("#6a737d"));
    m_frontMatterFormat.setBackground(QColor("#fafbfc"));
}

void SyntaxHighlighter::setupDarkFormats()
{
    m_headingFormat.setForeground(QColor("#569cd6"));
    m_headingFormat.setFontWeight(QFont::Bold);

    m_boldFormat.setFontWeight(QFont::Bold);
    m_boldFormat.setForeground(QColor("#d4d4d4"));

    m_italicFormat.setFontItalic(true);
    m_italicFormat.setForeground(QColor("#9cdcfe"));

    m_strikeFormat.setFontStrikeOut(true);
    m_strikeFormat.setForeground(QColor("#808080"));

    m_codeInlineFormat.setFontFamilies(monospaceFamilies());
    m_codeInlineFormat.setForeground(QColor("#ce9178"));
    m_codeInlineFormat.setBackground(QColor("#2d2d2d"));

    m_codeBlockFormat.setFontFamilies(monospaceFamilies());
    m_codeBlockFormat.setForeground(QColor("#d4d4d4"));
    m_codeBlockFormat.setBackground(QColor("#1e1e1e"));

    m_linkFormat.setForeground(QColor("#4fc1ff"));
    m_linkFormat.setFontUnderline(true);

    m_imageFormat.setForeground(QColor("#c586c0"));

    m_listFormat.setForeground(QColor("#dcdcaa"));

    m_blockquoteFormat.setForeground(QColor("#608b4e"));
    m_blockquoteFormat.setFontItalic(true);

    m_hrFormat.setForeground(QColor("#555"));

    m_htmlTagFormat.setForeground(QColor("#4ec9b0"));

    m_mathFormat.setForeground(QColor("#c586c0"));
    m_mathFormat.setBackground(QColor("#2d2d3d"));

    m_frontMatterFormat.setForeground(QColor("#808080"));
    m_frontMatterFormat.setBackground(QColor("#1e1e1e"));
}

void SyntaxHighlighter::setupRules()
{
    m_rules.clear();

    // Fenced code delimiters
    m_fenceStartPattern = QRegularExpression("^```.*$");
    m_fenceEndPattern = QRegularExpression("^```\\s*$");

    // Math block delimiters
    m_mathBlockStartPattern = QRegularExpression("^\\$\\$\\s*$");
    m_mathBlockEndPattern = QRegularExpression("^\\$\\$\\s*$");

    // ── Single-line rules (order matters: later rules can override earlier) ──

    // Headings: # to ######
    m_rules.append({QRegularExpression("^#{1,6}\\s+.*$"), m_headingFormat});

    // Blockquote
    m_rules.append({QRegularExpression("^>\\s+.*$"), m_blockquoteFormat});

    // Horizontal rule
    m_rules.append({QRegularExpression("^(---+|\\*\\*\\*+|___+)\\s*$"), m_hrFormat});

    // Unordered list items
    m_rules.append({QRegularExpression("^\\s*[\\*\\-\\+]\\s"), m_listFormat});

    // Ordered list items
    m_rules.append({QRegularExpression("^\\s*\\d+\\.\\s"), m_listFormat});

    // Task list items
    m_rules.append({QRegularExpression("^\\s*[\\*\\-]\\s+\\[[ xX]\\]"), m_listFormat});

    // Bold **text** or __text__
    m_rules.append({QRegularExpression("\\*\\*(.+?)\\*\\*"), m_boldFormat});
    m_rules.append({QRegularExpression("__(.+?)__"), m_boldFormat});

    // Italic *text* or _text_
    m_rules.append({QRegularExpression("(?<!\\*)\\*(?!\\*)(.+?)(?<!\\*)\\*(?!\\*)"), m_italicFormat});
    m_rules.append({QRegularExpression("(?<!_)_(?!_)(.+?)(?<!_)_(?!_)"), m_italicFormat});

    // Strikethrough ~~text~~
    m_rules.append({QRegularExpression("~~(.+?)~~"), m_strikeFormat});

    // Inline code `text`
    m_rules.append({QRegularExpression("`[^`]+`"), m_codeInlineFormat});

    // Images ![alt](url)
    m_rules.append({QRegularExpression("!\\[.*?\\]\\(.*?\\)"), m_imageFormat});

    // Links [text](url)
    m_rules.append({QRegularExpression("\\[.*?\\]\\(.*?\\)"), m_linkFormat});

    // Reference links [text][ref]
    m_rules.append({QRegularExpression("\\[.*?\\]\\[.*?\\]"), m_linkFormat});

    // Inline math $...$
    m_rules.append({QRegularExpression("(?<!\\$)\\$(?!\\$)(.+?)(?<!\\$)\\$(?!\\$)"), m_mathFormat});

    // HTML tags
    m_rules.append({QRegularExpression("<[^>]+>"), m_htmlTagFormat});
}

void SyntaxHighlighter::highlightBlock(const QString &text)
{
    // Handle multi-line fenced code blocks
    int prevState = previousBlockState();

    if (prevState == InFencedCode) {
        // We're inside a fenced code block
        setFormat(0, text.length(), m_codeBlockFormat);
        if (m_fenceEndPattern.match(text).hasMatch()) {
            setCurrentBlockState(None);
        } else {
            setCurrentBlockState(InFencedCode);
        }
        return;
    }

    if (prevState == InMathBlock) {
        setFormat(0, text.length(), m_mathFormat);
        if (m_mathBlockEndPattern.match(text).hasMatch()) {
            setCurrentBlockState(None);
        } else {
            setCurrentBlockState(InMathBlock);
        }
        return;
    }

    // Check for fenced code block start
    if (m_fenceStartPattern.match(text).hasMatch() && !m_fenceEndPattern.match(text).hasMatch()) {
        setFormat(0, text.length(), m_codeBlockFormat);
        setCurrentBlockState(InFencedCode);
        return;
    }

    // Check for math block start $$
    if (m_mathBlockStartPattern.match(text).hasMatch()) {
        setFormat(0, text.length(), m_mathFormat);
        setCurrentBlockState(InMathBlock);
        return;
    }

    // Apply single-line rules
    setCurrentBlockState(None);

    for (const auto &rule : m_rules) {
        auto matchIterator = rule.pattern.globalMatch(text);
        while (matchIterator.hasNext()) {
            auto match = matchIterator.next();
            int start = match.capturedStart(rule.captureGroup);
            int length = match.capturedLength(rule.captureGroup);
            setFormat(start, length, rule.format);
        }
    }
}

} // namespace mdread
