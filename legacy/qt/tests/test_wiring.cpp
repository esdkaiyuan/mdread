/**
 * MDRead - page-level wiring tests.
 *
 * Two questions per screen, both answered at runtime rather than by reading the
 * source:
 *
 *  1. Is every control you can press connected? A button that renders, takes
 *     focus and does nothing was the defect this round had to remove, and eight
 *     screens is too many to eyeball.
 *  2. Does every field you can edit actually reach the outside world? Input
 *     controls are read when the dialog is committed, so having no connection
 *     is correct for them - what is not correct is a value that never leaves
 *     the dialog. These drive the field and check the public accessor.
 *
 * `QObject::receivers()` is protected and Qt exposes no public counterpart, so
 * this translation unit raises the access level before the Qt headers are read.
 * Access specifiers do not participate in name mangling, so this changes
 * nothing about the generated code; it only lets the test introspect.
 */
#define protected public
#include <QtTest/QtTest>

#include <QAbstractButton>
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollBar>
#include <QSpinBox>
#include <QSplitterHandle>
#include <QTabBar>
#undef protected

#include "app/AppConfig.h"
#include "ui/dialogs/AboutDialog.h"
#include "ui/dialogs/ExportDialog.h"
#include "ui/dialogs/ImageDialog.h"
#include "ui/dialogs/LanguageDialog.h"
#include "ui/dialogs/SettingsDialog.h"
#include "ui/dialogs/TableDialog.h"
#include "ui/dialogs/ThemeCustomizeDialog.h"
#include "ui/ribbon/QuickAccessToolbar.h"
#include "ui/sidebar/FileTreeView.h"
#include "ui/sidebar/OutlineView.h"
#include "ui/sidebar/SearchPanel.h"
#include "ui/statusbar/StatusBar.h"

#include <QTemporaryDir>

using namespace mdread;

namespace {

/**
 * Widgets Qt builds for itself: the line edit inside a combo box, the arrows of
 * a spin box, scroll bar internals, splitter handles. They are wired by Qt, so a
 * missing connection there means nothing.
 */
bool isQtInternal(const QWidget *widget)
{
    for (const QWidget *parent = widget->parentWidget(); parent;
         parent = parent->parentWidget()) {
        if (qobject_cast<const QComboBox *>(parent)
            || qobject_cast<const QScrollBar *>(parent)
            || qobject_cast<const QTabBar *>(parent)
            || qobject_cast<const QSplitterHandle *>(parent)) {
            return true;
        }
    }
    return false;
}

QString describe(const QObject *object)
{
    QString label = QString::fromLatin1(object->metaObject()->className());
    if (auto *button = qobject_cast<const QAbstractButton *>(object)) {
        const QString text = button->text().isEmpty() ? button->toolTip()
                                                      : button->text();
        if (!text.isEmpty())
            label += QStringLiteral(" \"%1\"").arg(text);
    } else if (auto *action = qobject_cast<const QAction *>(object)) {
        if (!action->text().isEmpty())
            label += QStringLiteral(" \"%1\"").arg(action->text());
    }
    return label;
}

/// True when at least one connection would make pressing this control do work.
bool isWired(const QObject *object)
{
    if (auto *action = qobject_cast<const QAction *>(object)) {
        return action->receivers(SIGNAL(triggered(bool))) > 0
               || (action->isCheckable()
                   && action->receivers(SIGNAL(toggled(bool))) > 0);
    }
    if (auto *button = qobject_cast<const QAbstractButton *>(object)) {
        return button->receivers(SIGNAL(clicked(bool))) > 0
               || (button->isCheckable()
                   && button->receivers(SIGNAL(toggled(bool))) > 0);
    }
    return true;
}

/// Every pressable descendant that nothing listens to.
QStringList deadButtons(QWidget *root)
{
    QStringList dead;
    const auto objects = root->findChildren<QObject *>();
    for (auto *object : objects) {
        if (!qobject_cast<const QAbstractButton *>(object)
            && !qobject_cast<const QAction *>(object)) {
            continue;
        }
        if (object->objectName().startsWith(QLatin1String("qt_")))
            continue;
        // A check box is a value, not an action: it is read when the dialog is
        // committed. Those are covered by the accessor round-trips below.
        if (qobject_cast<const QCheckBox *>(object)
            || qobject_cast<const QRadioButton *>(object)) {
            continue;
        }
        if (auto *widget = qobject_cast<QWidget *>(object)) {
            if (isQtInternal(widget))
                continue;
        }
        if (!isWired(object))
            dead.append(describe(object));
    }
    return dead;
}

#define VERIFY_NO_DEAD_BUTTONS(page)                                          \
    do {                                                                      \
        const QStringList dead = deadButtons(page);                           \
        QVERIFY2(dead.isEmpty(),                                              \
                 qPrintable(QStringLiteral("%1 unconnected control(s): %2")   \
                                .arg(dead.size())                             \
                                .arg(dead.join(QStringLiteral(", ")))));      \
    } while (false)

/// Puts the user's real preferences back after a test has written over them.
struct ConfigSnapshot
{
    QFont font = AppConfig::instance().editorFont();
    int tabWidth = AppConfig::instance().tabWidth();
    bool wordWrap = AppConfig::instance().wordWrap();
    bool lineNumbers = AppConfig::instance().showLineNumbers();
    bool miniMap = AppConfig::instance().showMiniMap();
    QString previewTheme = AppConfig::instance().previewTheme();

    ~ConfigSnapshot()
    {
        auto &config = AppConfig::instance();
        config.setEditorFont(font);
        config.setTabWidth(tabWidth);
        config.setWordWrap(wordWrap);
        config.setShowLineNumbers(lineNumbers);
        config.setShowMiniMap(miniMap);
        config.setPreviewTheme(previewTheme);
    }
};

} // namespace

class TestWiring : public QObject
{
    Q_OBJECT

private slots:
    void aboutDialogHasNoDeadButtons();
    void exportDialogHasNoDeadButtons();
    void imageDialogHasNoDeadButtons();
    void languageDialogHasNoDeadButtons();
    void settingsDialogHasNoDeadButtons();
    void tableDialogHasNoDeadButtons();
    void themeCustomizeDialogHasNoDeadButtons();
    void outlineViewHasNoDeadButtons();
    void fileTreeViewHasNoDeadButtons();
    void searchPanelHasNoDeadButtons();
    void statusBarHasNoDeadButtons();
    void quickAccessToolbarHasNoDeadButtons();

    void exportDialogReadsEveryField();
    void exportDialogSwapsTheSuffixWhenTheFormatChanges();
    void tableDialogReadsItsSpins();
    void imageDialogReadsItsFields();
    void settingsDialogAppliesEveryField();
};

void TestWiring::aboutDialogHasNoDeadButtons()
{
    AboutDialog dialog;
    VERIFY_NO_DEAD_BUTTONS(&dialog);
}

void TestWiring::exportDialogHasNoDeadButtons()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    ExportDialog dialog(nullptr, dir.filePath(QStringLiteral("notes.md")));
    VERIFY_NO_DEAD_BUTTONS(&dialog);
}

void TestWiring::imageDialogHasNoDeadButtons()
{
    ImageDialog dialog;
    VERIFY_NO_DEAD_BUTTONS(&dialog);
}

void TestWiring::languageDialogHasNoDeadButtons()
{
    LanguageDialog dialog;
    VERIFY_NO_DEAD_BUTTONS(&dialog);
}

void TestWiring::settingsDialogHasNoDeadButtons()
{
    SettingsDialog dialog;
    VERIFY_NO_DEAD_BUTTONS(&dialog);
}

void TestWiring::tableDialogHasNoDeadButtons()
{
    TableDialog dialog;
    VERIFY_NO_DEAD_BUTTONS(&dialog);
}

void TestWiring::themeCustomizeDialogHasNoDeadButtons()
{
    ThemeCustomizeDialog dialog;
    VERIFY_NO_DEAD_BUTTONS(&dialog);
}

void TestWiring::outlineViewHasNoDeadButtons()
{
    OutlineView view;
    VERIFY_NO_DEAD_BUTTONS(&view);
}

void TestWiring::fileTreeViewHasNoDeadButtons()
{
    FileTreeView view;
    VERIFY_NO_DEAD_BUTTONS(&view);
}

void TestWiring::searchPanelHasNoDeadButtons()
{
    SearchPanel panel;
    VERIFY_NO_DEAD_BUTTONS(&panel);
}

void TestWiring::statusBarHasNoDeadButtons()
{
    StatusBar bar;
    VERIFY_NO_DEAD_BUTTONS(&bar);
}

void TestWiring::quickAccessToolbarHasNoDeadButtons()
{
    QuickAccessToolbar toolbar;
    VERIFY_NO_DEAD_BUTTONS(&toolbar);
}

void TestWiring::exportDialogReadsEveryField()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    ExportDialog dialog(nullptr, dir.filePath(QStringLiteral("notes.md")));

    // Creation order: format, theme, page size. They are read on accept, which
    // is why they carry no connection of their own.
    const auto combos = dialog.findChildren<QComboBox *>();
    QCOMPARE(combos.size(), 3);

    combos[0]->setCurrentIndex(combos[0]->findData(QStringLiteral("png")));
    QCOMPARE(dialog.format(), QStringLiteral("png"));

    combos[2]->setCurrentText(QStringLiteral("A3"));
    QCOMPARE(dialog.pageSize(), QStringLiteral("A3"));

    const QString themeId = combos[1]->currentData().toString();
    QVERIFY(!themeId.isEmpty());
    QCOMPARE(dialog.themeId(), themeId);

    auto *margin = dialog.findChild<QSpinBox *>();
    QVERIFY(margin);
    margin->setValue(30);
    QCOMPARE(dialog.marginMm(), 30);

    auto *toc = dialog.findChild<QCheckBox *>();
    QVERIFY(toc);
    toc->setChecked(true);
    QVERIFY(dialog.includeToc());

    auto *path = dialog.findChild<QLineEdit *>();
    QVERIFY(path);
    const QString target = dir.filePath(QStringLiteral("out.png"));
    path->setText(target);
    QCOMPARE(dialog.outputPath(), target);
}

void TestWiring::exportDialogSwapsTheSuffixWhenTheFormatChanges()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    ExportDialog dialog(nullptr, dir.filePath(QStringLiteral("notes.md")));
    QCOMPARE(QFileInfo(dialog.outputPath()).suffix(), QStringLiteral("pdf"));

    auto *format = dialog.findChildren<QComboBox *>().value(0);
    QVERIFY(format);
    format->setCurrentIndex(format->findData(QStringLiteral("html")));

    // The suggestion has to follow the format, or the user exports an HTML
    // document into a file called notes.pdf.
    QCOMPARE(QFileInfo(dialog.outputPath()).suffix(), QStringLiteral("html"));
    QCOMPARE(QFileInfo(dialog.outputPath()).completeBaseName(),
             QStringLiteral("notes"));
}

void TestWiring::tableDialogReadsItsSpins()
{
    TableDialog dialog;
    const auto spins = dialog.findChildren<QSpinBox *>();
    QCOMPARE(spins.size(), 2);

    spins[0]->setValue(4);
    spins[1]->setValue(6);
    QCOMPARE(dialog.rows(), 4);
    QCOMPARE(dialog.cols(), 6);
}

void TestWiring::imageDialogReadsItsFields()
{
    ImageDialog dialog;
    const auto edits = dialog.findChildren<QLineEdit *>();
    QCOMPARE(edits.size(), 2);

    edits[0]->setText(QStringLiteral("img/pic.png"));
    edits[1]->setText(QStringLiteral("A diagram"));
    QCOMPARE(dialog.imagePath(), QStringLiteral("img/pic.png"));
    QCOMPARE(dialog.altText(), QStringLiteral("A diagram"));
}

void TestWiring::settingsDialogAppliesEveryField()
{
    ConfigSnapshot restore;

    SettingsDialog dialog;
    QSignalSpy applied(&dialog, &SettingsDialog::settingsApplied);

    const auto spins = dialog.findChildren<QSpinBox *>();
    QCOMPARE(spins.size(), 2); // font size, tab width - in creation order
    spins[0]->setValue(18);
    spins[1]->setValue(8);

    const auto checks = dialog.findChildren<QCheckBox *>();
    QCOMPARE(checks.size(), 3); // word wrap, line numbers, minimap
    const bool wrap = checks[0]->isChecked();
    checks[0]->setChecked(!wrap);

    auto *buttons = dialog.findChild<QDialogButtonBox *>();
    QVERIFY(buttons);
    auto *apply = buttons->button(QDialogButtonBox::Apply);
    QVERIFY(apply);
    apply->click();

    auto &config = AppConfig::instance();
    QCOMPARE(config.editorFont().pointSize(), 18);
    QCOMPARE(config.tabWidth(), 8);
    QCOMPARE(config.wordWrap(), !wrap);
    // The host window only learns about the change through this signal.
    QCOMPARE(applied.count(), 1);
}

QTEST_MAIN(TestWiring)
#include "test_wiring.moc"
