/**
 * MDRead - editor, tab and panel behaviour tests.
 *
 * These cover the parts of the UI that broke silently: the save path rewriting
 * a file into another codec, the tab caption losing its number, closing the
 * last tab leaving a dead window, and controls that reset themselves on a
 * language switch. They need Qt Widgets but neither WebEngine nor cmark, so
 * they run anywhere the app's Qt modules are present.
 */
#include <QtTest/QtTest>

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QPushButton>
#include <QStringConverter>
#include <QTabBar>
#include <QTemporaryDir>
#include <QTextStream>
#include <QTreeWidget>

#include "app/AppConfig.h"
#include "ui/DesignTokens.h"
#include "ui/dialogs/ExportDialog.h"
#include "ui/editor/EditorTabWidget.h"
#include "ui/editor/MarkdownEditor.h"
#include "ui/ribbon/RibbonBar.h"
#include "ui/ribbon/RibbonButton.h"
#include "ui/ribbon/RibbonGroup.h"
#include "ui/ribbon/RibbonTab.h"
#include "ui/sidebar/FileTreeView.h"
#include "ui/sidebar/OutlineView.h"
#include "ui/statusbar/StatusBar.h"

using namespace mdread;

namespace {

QByteArray encodeGbk(const QString &text)
{
    QStringEncoder encoder("GBK");
    return encoder.isValid() ? encoder.encode(text) : text.toUtf8();
}

void writeFile(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(bytes);
    file.close();
}

QByteArray readFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return file.readAll();
}

} // namespace

class TestEditor : public QObject
{
    Q_OBJECT

private slots:
    void saveKeepsCrlf();
    void saveKeepsGbkAndCrlf();
    void insertImageUsesRelativePath();
    void untitledTabKeepsItsNumber();
    void closingTheLastTabReopensAnEmptyBuffer();
    void outlineTracksTheCaret();
    void viewModeSurvivesRetranslate();
    void ribbonCollapsesToTheTabStrip();
    void exportSuggestsAPathNextToTheDocument();
    void fileTreeStartsWithAnEmptyState();
};

void TestEditor::saveKeepsCrlf()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("crlf.md"));

    const QByteArray original = QStringLiteral("# Title\r\n\r\nBody\r\n").toUtf8();
    writeFile(path, original);

    MarkdownEditor editor;
    QVERIFY(editor.openFile(path));
    QCOMPARE(editor.detectedEncoding(), QStringLiteral("UTF-8"));
    QVERIFY(editor.saveFile());
    QCOMPARE(readFile(path), original);
}

void TestEditor::saveKeepsGbkAndCrlf()
{
    // MinGW builds of Qt can ship without the GBK converter; the app falls back
    // to the system code page there, which cannot be asserted portably.
    QStringEncoder probe("GBK");
    if (!probe.isValid())
        QSKIP("This Qt build has no GBK converter.");

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("gbk.md"));

    const QString body = QStringLiteral("标题\r\n\r\n正文\r\n");
    const QByteArray original = encodeGbk(body);
    writeFile(path, original);

    MarkdownEditor editor;
    QVERIFY(editor.openFile(path));
    QCOMPARE(editor.detectedEncoding(), QStringLiteral("GBK"));
    QCOMPARE(editor.toPlainText(), QStringLiteral("标题\n\n正文\n"));

    // A plain save must be byte-identical: no silent re-encode to UTF-8 and no
    // rewrite of every CRLF into LF.
    QVERIFY(editor.saveFile());
    QCOMPARE(readFile(path), original);

    // An edit keeps the codec and the line ending as well.
    editor.moveCursor(QTextCursor::End);
    editor.insertPlainText(QStringLiteral("尾"));
    QVERIFY(editor.saveFile());
    QCOMPARE(readFile(path), encodeGbk(QStringLiteral("标题\r\n\r\n正文\r\n尾")));
}

void TestEditor::insertImageUsesRelativePath()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("img")));

    const QString docPath = dir.filePath(QStringLiteral("doc.md"));
    writeFile(docPath, QByteArray("# doc\n"));
    const QString imagePath = dir.filePath(QStringLiteral("img/pic one.png"));
    writeFile(imagePath, QByteArray("\x89PNG\r\n\x1a\n", 8));

    MarkdownEditor editor;
    QVERIFY(editor.openFile(docPath));
    editor.moveCursor(QTextCursor::End);
    editor.insertImage(imagePath, QStringLiteral("alt"));

    const QString text = editor.toPlainText();
    QVERIFY2(text.contains(QStringLiteral("![alt](<img/pic one.png>)")),
             qPrintable(text));
    // An absolute path renders as a broken image in the preview.
    QVERIFY(!text.contains(QDir::toNativeSeparators(imagePath)));
}

void TestEditor::untitledTabKeepsItsNumber()
{
    EditorTabWidget tabs;
    MarkdownEditor *editor = tabs.newTab();
    QVERIFY(editor);
    QCOMPARE(tabs.tabText(0), QStringLiteral("Untitled 1"));

    editor->document()->setModified(true);
    QCOMPARE(tabs.tabText(0), QStringLiteral("Untitled 1 *"));

    tabs.newTab();
    QCOMPARE(tabs.tabText(1), QStringLiteral("Untitled 2"));
}

void TestEditor::closingTheLastTabReopensAnEmptyBuffer()
{
    EditorTabWidget tabs;
    tabs.newTab();
    QCOMPARE(tabs.count(), 1);

    QVERIFY(tabs.closeTab(0));
    QCOMPARE(tabs.count(), 1); // a window without a document cannot accept input
    QVERIFY(tabs.currentEditor() != nullptr);
}

void TestEditor::outlineTracksTheCaret()
{
    OutlineView view;
    QVector<OutlineView::HeadingInfo> headings;
    headings.append({1, QStringLiteral("Intro"), 1, QStringLiteral("intro")});
    headings.append({2, QStringLiteral("Detail"), 10, QStringLiteral("detail")});
    headings.append({2, QStringLiteral("Closing"), 20, QStringLiteral("closing")});
    view.updateOutline(headings);

    auto *tree = view.findChild<QTreeWidget *>(QStringLiteral("outlineTree"));
    QVERIFY(tree);
    QCOMPARE(tree->topLevelItemCount(), 1);

    view.setCurrentLine(3);
    QVERIFY(tree->currentItem());
    QCOMPARE(tree->currentItem()->text(0), QStringLiteral("Intro"));

    view.setCurrentLine(12);
    QCOMPARE(tree->currentItem()->text(0), QStringLiteral("Detail"));

    view.setCurrentLine(99);
    QCOMPARE(tree->currentItem()->text(0), QStringLiteral("Closing"));
}

void TestEditor::viewModeSurvivesRetranslate()
{
    StatusBar bar;
    bar.setViewMode(StatusBar::ViewMode::Preview);

    const auto countPreview = [&bar]() {
        int matches = 0;
        const auto buttons = bar.findChildren<QPushButton *>(QStringLiteral("statusButton"));
        for (auto *button : buttons) {
            if (button->text() == QLatin1String("Preview"))
                ++matches;
        }
        return matches;
    };

    QCOMPARE(countPreview(), 1);
    // retranslateUi() used to slam the label back to "Split View" whatever the
    // actual layout was.
    bar.retranslateUi();
    QCOMPARE(countPreview(), 1);
}

void TestEditor::ribbonCollapsesToTheTabStrip()
{
    RibbonBar ribbon;
    auto *tab = ribbon.addTab(QStringLiteral("Home"));
    auto *group = tab->addGroup(QStringLiteral("Clipboard"));
    group->addButton(new RibbonButton(QStringLiteral("copy"), QStringLiteral("Copy"),
                                      RibbonButton::ButtonSize::Small, tab));

    ribbon.show();
    QApplication::processEvents();
    const int expanded = ribbon.tabWidget()->height();
    QVERIFY2(expanded >= tokens::RibbonTabBarHeight + tokens::RibbonPaneHeight,
             qPrintable(QStringLiteral("expanded height %1").arg(expanded)));

    // Collapsing used to hide the widget outright, leaving no way to restore it.
    ribbon.setMinimized(true);
    QApplication::processEvents();
    QVERIFY(ribbon.tabWidget()->isVisible());
    QVERIFY(ribbon.tabWidget()->height() <= tokens::RibbonTabBarHeight + 2);

    ribbon.setMinimized(false);
    QApplication::processEvents();
    QCOMPARE(ribbon.tabWidget()->height(), expanded);
}

void TestEditor::exportSuggestsAPathNextToTheDocument()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString docPath = dir.filePath(QStringLiteral("notes.md"));

    ExportDialog dialog(nullptr, docPath);
    QVERIFY(!dialog.outputPath().isEmpty());
    QCOMPARE(QFileInfo(dialog.outputPath()).completeBaseName(), QStringLiteral("notes"));
    QCOMPARE(QFileInfo(dialog.outputPath()).suffix(), QStringLiteral("pdf"));
    QCOMPARE(QFileInfo(dialog.outputPath()).absolutePath(),
             QFileInfo(docPath).absolutePath());
}

void TestEditor::fileTreeStartsWithAnEmptyState()
{
    FileTreeView tree;
    // QFileSystemModel answers with the process working directory otherwise,
    // which made the panel look like it had a project open.
    QVERIFY(tree.rootPath().isEmpty());

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    tree.setRootPath(dir.path());
    QCOMPARE(tree.rootPath(), dir.path());
    QCOMPARE(AppConfig::instance().workspaceDir(), dir.path());
}

QTEST_MAIN(TestEditor)
#include "test_editor.moc"
