/**
 * MDRead - offscreen page renderer.
 *
 * Grabs every screen to a PNG so the layout can be looked at without starting
 * the app. QtWebEngine is not available everywhere the rest of the code is, so
 * the preview pane is out of scope here; everything else is rendered in both
 * themes.
 *
 * Build and run via tools/build_tests.sh --pages, output goes to the directory
 * given by the first argument (default: /tmp/mdshots).
 */
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHash>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QPixmap>
#include <QVector>
#include <QTemporaryDir>
#include <QTextStream>

#include "app/AppConfig.h"
#include "app/Application.h"
#include "core/theme/ThemeManager.h"
#include "ui/dialogs/AboutDialog.h"
#include "ui/dialogs/ExportDialog.h"
#include "ui/dialogs/ImageDialog.h"
#include "ui/dialogs/LanguageDialog.h"
#include "ui/dialogs/SettingsDialog.h"
#include "ui/dialogs/TableDialog.h"
#include "ui/dialogs/ThemeCustomizeDialog.h"
#include "ui/editor/EditorTabWidget.h"
#include "ui/editor/MarkdownEditor.h"
#include "ui/ribbon/RibbonBar.h"
#include "ui/ribbon/RibbonButton.h"
#include "ui/ribbon/RibbonGroup.h"
#include "ui/ribbon/RibbonTab.h"
#include "ui/sidebar/FileTreeView.h"
#include "ui/sidebar/OutlineView.h"
#include "ui/sidebar/SearchPanel.h"
#include "ui/statusbar/StatusBar.h"

using namespace mdread;

namespace {

QString g_outputDir;

void save(QWidget *widget, const QString &name)
{
    widget->show();
    QApplication::processEvents();
    // Dialogs size themselves from their layout; a widget without a layout
    // keeps whatever geometry it was given.
    if (widget->size().isEmpty())
        widget->adjustSize();
    QApplication::processEvents();

    const QPixmap shot = widget->grab();
    const QString path = QDir(g_outputDir).filePath(name + QStringLiteral(".png"));
    if (!shot.save(path))
        qWarning("could not write %s", qPrintable(path));
    else
        qInfo("%-32s %dx%d", qPrintable(name), shot.width(), shot.height());
    widget->hide();
}

/// Mirrors the groups MainWindow puts on each ribbon tab, so the shot shows the
/// heights and paddings the real window uses rather than an empty strip.
void fillRibbon(RibbonBar &ribbon)
{
    struct GroupSpec {
        const char *tab;
        const char *group;
        QStringList buttons;
    };
    const QVector<GroupSpec> spec = {
        {"Home", "Clipboard", {"cut", "copy", "paste"}},
        {"Home", "Formatting", {"bold", "italic", "strikethrough", "code"}},
        {"Home", "Headings", {"heading", "heading", "heading", "heading"}},
        {"Home", "Lists", {"bullet-list", "numbered-list", "task-list", "quote"}},
        {"Insert", "Elements", {"link", "image", "table", "horizontal-rule"}},
        {"Insert", "Code", {"code-block", "math"}},
        {"View", "Layout", {"editor", "preview", "split-horizontal", "split-vertical"}},
        {"View", "Panels", {"folder", "outline"}},
        {"View", "Search", {"find", "find-all"}},
        {"View", "Zoom", {"zoom-in", "zoom-out", "zoom-reset"}},
        {"Export", "Export As", {"export"}},
        {"Export", "Print", {"print"}},
        {"Tools", "Language", {"language"}},
        {"Tools", "Settings", {"settings"}},
        {"Tools", "Theme", {"palette"}},
        {"Tools", "Document", {"word-count"}},
        {"Tools", "Help", {"about"}},
    };

    QHash<QString, RibbonTab *> tabs;
    for (const auto &entry : spec) {
        const QString tabName = QString::fromLatin1(entry.tab);
        RibbonTab *tab = tabs.value(tabName);
        if (!tab) {
            tab = ribbon.addTab(tabName);
            tabs.insert(tabName, tab);
        }
        RibbonGroup *group = tab->addGroup(QString::fromLatin1(entry.group));
        const bool large = entry.buttons.size() <= 2;
        for (const QString &icon : entry.buttons) {
            const QString label = icon.left(1).toUpper() + icon.mid(1);
            group->addButton(new RibbonButton(
                icon, label,
                large ? RibbonButton::ButtonSize::Large
                      : RibbonButton::ButtonSize::Small,
                tab));
        }
    }
}

QString sampleMarkdown()
{
    return QStringLiteral(
        "# MDRead\n"
        "\n"
        "A Markdown editor with **live preview**, `inline code` and tables.\n"
        "\n"
        "## Features\n"
        "\n"
        "- Split view with synchronised scrolling\n"
        "- Outline that follows the caret\n"
        "- Export to PDF, HTML, DOCX and PNG\n"
        "\n"
        "> The quick brown fox jumps over the lazy dog.\n"
        "\n"
        "```cpp\n"
        "int main() { return 0; }\n"
        "```\n"
        "\n"
        "| Format | Requires |\n"
        "| ------ | -------- |\n"
        "| PDF    | -        |\n"
        "| DOCX   | Pandoc   |\n");
}

void renderDialogs()
{
    AboutDialog about;
    save(&about, QStringLiteral("dialog-about"));

    QTemporaryDir docs;
    ExportDialog exportDialog(nullptr, docs.filePath(QStringLiteral("notes.md")));
    save(&exportDialog, QStringLiteral("dialog-export"));

    ImageDialog image;
    save(&image, QStringLiteral("dialog-image"));

    LanguageDialog language;
    save(&language, QStringLiteral("dialog-language"));

    SettingsDialog settings;
    save(&settings, QStringLiteral("dialog-settings"));

    TableDialog table;
    save(&table, QStringLiteral("dialog-table"));

    ThemeCustomizeDialog theme;
    save(&theme, QStringLiteral("dialog-theme"));
}

/// One of every control the stylesheet covers, so their heights and indicators
/// can be compared at a glance.
void renderControls()
{
    QWidget page;
    page.setObjectName(QStringLiteral("controlsPage"));
    auto *layout = new QFormLayout(&page);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(10);

    auto *edit = new QLineEdit(QStringLiteral("A line edit"));
    layout->addRow(QStringLiteral("Line edit:"), edit);

    auto *spin = new QSpinBox();
    spin->setRange(0, 99);
    spin->setValue(15);
    spin->setSuffix(QStringLiteral(" mm"));
    layout->addRow(QStringLiteral("Spin box:"), spin);

    auto *combo = new QComboBox();
    combo->addItems({QStringLiteral("A4"), QStringLiteral("Letter")});
    layout->addRow(QStringLiteral("Combo:"), combo);

    auto *check = new QCheckBox(QStringLiteral("Checked box"));
    check->setChecked(true);
    layout->addRow(QStringLiteral("Check box:"), check);

    auto *unchecked = new QCheckBox(QStringLiteral("Unchecked box"));
    layout->addRow(QString(), unchecked);

    auto *radio = new QRadioButton(QStringLiteral("Radio button"));
    radio->setChecked(true);
    layout->addRow(QStringLiteral("Radio:"), radio);

    auto *buttons = new QHBoxLayout();
    auto *primary = new QPushButton(QStringLiteral("Primary"));
    primary->setObjectName(QStringLiteral("primaryButton"));
    buttons->addWidget(primary);
    buttons->addWidget(new QPushButton(QStringLiteral("Secondary")));
    auto *disabled = new QPushButton(QStringLiteral("Disabled"));
    disabled->setEnabled(false);
    buttons->addWidget(disabled);
    layout->addRow(QStringLiteral("Buttons:"), buttons);

    page.adjustSize();
    save(&page, QStringLiteral("controls"));
}

void renderPanels()
{
    RibbonBar ribbon;
    fillRibbon(ribbon);
    ribbon.resize(1180, ribbon.sizeHint().height());
    save(&ribbon, QStringLiteral("ribbon"));

    RibbonBar collapsed;
    fillRibbon(collapsed);
    collapsed.resize(1180, collapsed.sizeHint().height());
    collapsed.setMinimized(true);
    save(&collapsed, QStringLiteral("ribbon-collapsed"));

    EditorTabWidget tabs;
    MarkdownEditor *editor = tabs.newTab();
    editor->setPlainText(sampleMarkdown());
    tabs.resize(900, 620);
    save(&tabs, QStringLiteral("editor"));

    // No folder open: the state a first launch shows.
    FileTreeView emptyTree;
    emptyTree.resize(280, 420);
    save(&emptyTree, QStringLiteral("panel-filetree-empty"));

    QTemporaryDir project;
    QFile readme(project.filePath(QStringLiteral("README.md")));
    if (readme.open(QIODevice::WriteOnly))
        readme.write("# readme\n");
    readme.close();
    QFile notes(project.filePath(QStringLiteral("notes.md")));
    if (notes.open(QIODevice::WriteOnly))
        notes.write("# notes\n");
    notes.close();
    QDir(project.path()).mkpath(QStringLiteral("docs"));
    QFile intro(project.filePath(QStringLiteral("docs/intro.md")));
    if (intro.open(QIODevice::WriteOnly))
        intro.write("# intro\n");

    FileTreeView tree;
    tree.setRootPath(project.path());
    tree.resize(280, 420);
    save(&tree, QStringLiteral("panel-filetree"));

    OutlineView outline;
    outline.resize(280, 420);
    save(&outline, QStringLiteral("panel-outline-empty"));

    QVector<OutlineView::HeadingInfo> headings;
    headings.append({1, QStringLiteral("MDRead"), 1, QStringLiteral("mdread")});
    headings.append({2, QStringLiteral("Features"), 5, QStringLiteral("features")});
    headings.append({2, QStringLiteral("Formatting"), 12, QStringLiteral("formatting")});
    headings.append({3, QStringLiteral("Tables"), 18, QStringLiteral("tables")});
    headings.append({2, QStringLiteral("Export"), 24, QStringLiteral("export")});
    outline.updateOutline(headings);
    outline.resize(280, 420);
    save(&outline, QStringLiteral("panel-outline"));

    SearchPanel search;
    search.resize(340, 420);
    save(&search, QStringLiteral("panel-search"));

    StatusBar bar;
    bar.resize(900, bar.sizeHint().height());
    save(&bar, QStringLiteral("statusbar"));
}

} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    // The About dialog reads the version off the application, which Application
    // normally sets at startup.
    QApplication::setApplicationName(QStringLiteral("MDRead"));
    QApplication::setApplicationVersion(QString::fromLatin1(Application::APP_VERSION));

    const QStringList args = QApplication::arguments();
    g_outputDir = args.value(1, QStringLiteral("/tmp/mdshots"));
    QDir().mkpath(g_outputDir);

    const QString theme = args.value(2, QStringLiteral("light"));
    // Go through ThemeManager rather than setting a stylesheet directly: the
    // theme is a palette plus a stylesheet, and rendering only half of it hides
    // exactly the defects these shots are meant to catch.
    const QString savedTheme = AppConfig::instance().theme();
    ThemeManager::instance().initialize(&app);
    ThemeManager::instance().setTheme(theme);

    // Third argument: a QSS fragment appended on top, for trying a fix before
    // touching the theme generator.
    const QString extra = args.value(3);
    if (!extra.isEmpty()) {
        QFile fragment(extra);
        if (fragment.open(QIODevice::ReadOnly))
            app.setStyleSheet(app.styleSheet() + QString::fromUtf8(fragment.readAll()));
    }

    renderDialogs();
    renderControls();
    renderPanels();

    // setTheme() persists the choice; put the user's own back.
    AppConfig::instance().setTheme(savedTheme);
    return 0;
}
