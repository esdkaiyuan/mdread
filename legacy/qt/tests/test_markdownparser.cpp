#include <QtTest/QtTest>
#include "core/markdown/MarkdownParser.h"

using mdread::MarkdownParser;

class TestMarkdownParser : public QObject
{
    Q_OBJECT

private slots:
    void extractsHeadingsWithLevelsAndLineNumbers();
    void rendersGfmExtensions();
    void keepsCjkHeadingAnchors();
    void handlesEmptyDocument();
};

void TestMarkdownParser::extractsHeadingsWithLevelsAndLineNumbers()
{
    MarkdownParser parser;
    const QString md = QStringLiteral("# Title\n\nSome text\n\n## Details\n\n### Third");

    const auto headings = parser.extractHeadings(md);
    QCOMPARE(static_cast<int>(headings.size()), 3);

    QCOMPARE(headings.at(0).level, 1);
    QCOMPARE(headings.at(0).text, QStringLiteral("Title"));
    QCOMPARE(headings.at(0).lineNumber, 1);
    QCOMPARE(headings.at(0).anchorId, QStringLiteral("title"));

    QCOMPARE(headings.at(1).level, 2);
    QCOMPARE(headings.at(1).text, QStringLiteral("Details"));
    QCOMPARE(headings.at(1).lineNumber, 5);

    QCOMPARE(headings.at(2).level, 3);
    QCOMPARE(headings.at(2).lineNumber, 7);
}

void TestMarkdownParser::rendersGfmExtensions()
{
    MarkdownParser parser;
    const QString md = QStringLiteral(
        "# Hello\n\n"
        "| A | B |\n|---|---|\n| 1 | 2 |\n\n"
        "~~gone~~ and - [ ] task\n");

    const auto result = parser.parse(md);
    QVERIFY(result.html.contains(QStringLiteral("<h1")));
    QVERIFY(result.html.contains(QStringLiteral("id=\"hello\"")));
    QVERIFY(result.html.contains(QStringLiteral("<table")));
    QVERIFY(result.html.contains(QStringLiteral("<del")));
    QVERIFY(result.html.contains(QStringLiteral("task")));
    QVERIFY(result.wordCount > 0);
    QCOMPARE(result.charCount, static_cast<int>(md.length()));
    QCOMPARE(static_cast<int>(result.headings.size()), 1);
}

void TestMarkdownParser::keepsCjkHeadingAnchors()
{
    MarkdownParser parser;
    const auto result = parser.parse(QStringLiteral("## 中文标题 Overview\n"));
    QVERIFY(result.html.contains(QStringLiteral("id=\"中文标题-overview\"")));
    QCOMPARE(result.headings.at(0).anchorId, QStringLiteral("中文标题-overview"));
}

void TestMarkdownParser::handlesEmptyDocument()
{
    MarkdownParser parser;
    const auto result = parser.parse(QString());
    QVERIFY(result.html.isEmpty() || result.html.trimmed().isEmpty());
    QCOMPARE(result.wordCount, 0);
    QCOMPARE(result.charCount, 0);
    QVERIFY(result.headings.isEmpty());
}

QTEST_MAIN(TestMarkdownParser)
#include "test_markdownparser.moc"
