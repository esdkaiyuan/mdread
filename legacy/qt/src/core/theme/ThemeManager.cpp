#include "ThemeManager.h"
#include "app/AppConfig.h"
#include <QFile>
#include <QPalette>
#include <QStyleHints>
#include <QSettings>

namespace mdread {

ThemeManager &ThemeManager::instance() { static ThemeManager s; return s; }

void ThemeManager::initialize(QApplication *app)
{
    m_app = app;
    QString saved = AppConfig::instance().theme();
    if (saved == "custom") { m_colorScheme = loadCustomScheme(); setTheme(Theme::Custom); }
    else setTheme(saved);
}

bool ThemeManager::isDark() const
{
    int luma = m_colorScheme.editorBg.red()*299 + m_colorScheme.editorBg.green()*587 + m_colorScheme.editorBg.blue()*114;
    return (luma / 1000) < 128;
}

void ThemeManager::setTheme(Theme theme)
{
    if (theme == Theme::System) {
        // initialize() normally sets m_app, but guard standalone/unit-test use.
        const bool systemDark = m_app
            && m_app->styleHints()->colorScheme() == Qt::ColorScheme::Dark;
        theme = systemDark ? Theme::Dark : Theme::Light;
    }
    m_current = theme;
    if (theme == Theme::Custom) {
        applyColorScheme(m_colorScheme);
        AppConfig::instance().setTheme("custom");
    } else {
        m_colorScheme = presetScheme(theme);
        QString n = (theme == Theme::Dark) ? "dark" : "light";
        if (m_app) m_app->setStyleSheet(loadStyleSheet(n));
        applyPalette(m_colorScheme);
        AppConfig::instance().setTheme(n);
    }
    emit themeChanged(theme);
    emit colorSchemeChanged(m_colorScheme);
}

void ThemeManager::setTheme(const QString &n)
{
    if (n == "dark") setTheme(Theme::Dark);
    else if (n == "system") setTheme(Theme::System);
    else if (n == "custom") setTheme(Theme::Custom);
    else setTheme(Theme::Light);
}

ThemeManager::ColorScheme ThemeManager::presetScheme(Theme theme)
{
    ColorScheme cs;
    if (theme == Theme::Dark) {
        // Mirrors the tokens in tools/generate_themes.py (dark.qss).
        cs.accentColor=QColor("#6fb2f2"); cs.editorBg=QColor("#1b1b1b"); cs.editorText=QColor("#dcdcdc");
        cs.editorLineHighlight=QColor("#262626"); cs.sidebarBg=QColor("#252525"); cs.sidebarText=QColor("#e8e8e8");
        cs.ribbonBg=QColor("#2b2b2b"); cs.ribbonQatBg=QColor("#2b2b2b"); cs.previewBg=QColor("#1b1b1b");
        cs.statusBarBg=QColor("#2b2b2b"); cs.borderColor=QColor("#3e3e3e"); cs.selectionBg=QColor("#2c4a6b");
        cs.searchHighlight=QColor("#5a4a1e"); cs.searchCurrent=QColor("#9e6a03");
        cs.tabActiveBg=QColor("#1b1b1b"); cs.tabInactiveBg=QColor("#2b2b2b");
    } else {
        // Mirrors the tokens in tools/generate_themes.py (light.qss).
        cs.accentColor=QColor("#2b579a"); cs.editorBg=QColor("#ffffff"); cs.editorText=QColor("#242424");
        cs.editorLineHighlight=QColor("#f0f4ff"); cs.sidebarBg=QColor("#fafafa"); cs.sidebarText=QColor("#242424");
        cs.ribbonBg=QColor("#f5f6f7"); cs.ribbonQatBg=QColor("#f5f6f7"); cs.previewBg=QColor("#ffffff");
        cs.statusBarBg=QColor("#f5f6f7"); cs.borderColor=QColor("#e1e3e5"); cs.selectionBg=QColor("#cde3f8");
        cs.searchHighlight=QColor("#fff3a8"); cs.searchCurrent=QColor("#ff9632");
        cs.tabActiveBg=QColor("#ffffff"); cs.tabInactiveBg=QColor("#f5f6f7");
    }
    return cs;
}

void ThemeManager::setCustomColorScheme(const ColorScheme &s)
{
    m_colorScheme = s; saveCustomScheme(s); m_current = Theme::Custom;
    applyColorScheme(s); AppConfig::instance().setTheme("custom");
    emit themeChanged(Theme::Custom); emit colorSchemeChanged(s);
}

void ThemeManager::applyColorScheme(const ColorScheme &s)
{
    if (m_app) m_app->setStyleSheet(generateStyleSheet(s));
    applyPalette(s);
}

void ThemeManager::applyPalette(const ColorScheme &s)
{
    if (!m_app)
        return;

    QPalette palette;
    palette.setColor(QPalette::Window, s.tabActiveBg);
    palette.setColor(QPalette::WindowText, s.editorText);
    palette.setColor(QPalette::Base, s.editorBg);
    palette.setColor(QPalette::AlternateBase, s.sidebarBg);
    palette.setColor(QPalette::Text, s.editorText);
    palette.setColor(QPalette::Button, s.ribbonBg);
    palette.setColor(QPalette::ButtonText, s.editorText);
    palette.setColor(QPalette::BrightText, s.editorText);
    palette.setColor(QPalette::Highlight, s.selectionBg);
    palette.setColor(QPalette::HighlightedText, s.editorText);
    palette.setColor(QPalette::ToolTipBase, s.ribbonBg);
    palette.setColor(QPalette::ToolTipText, s.editorText);
    palette.setColor(QPalette::PlaceholderText, s.borderColor);
    palette.setColor(QPalette::Link, s.accentColor);
    // Frame shadows: Qt derives bevels from these five, and the system default
    // produces near-black lines on a light surface.
    palette.setColor(QPalette::Light, s.tabActiveBg);
    palette.setColor(QPalette::Midlight, s.sidebarBg);
    palette.setColor(QPalette::Mid, s.borderColor);
    palette.setColor(QPalette::Dark, s.borderColor);
    palette.setColor(QPalette::Shadow, s.borderColor);

    // Disabled text has to stay legible without competing with live text.
    QColor disabled = s.editorText;
    disabled.setAlpha(110);
    palette.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
    palette.setColor(QPalette::Disabled, QPalette::Text, disabled);
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);

    m_app->setPalette(palette);
}

QString ThemeManager::generateStyleSheet(const ColorScheme &c) const
{
    // Custom themes must cover the same chrome selectors as light.qss /
    // dark.qss, otherwise the ribbon would fall back to unstyled Qt widgets.
    const QString bg      = c.ribbonBg.name();
    const QString surface = c.editorBg.name();
    const QString panel   = c.sidebarBg.name();
    const QString text    = c.editorText.name();
    const QString accent  = c.accentColor.name();
    const QString border  = c.borderColor.name();
    const QString sel     = c.selectionBg.name();
    const QString hover   = c.ribbonBg.lighter(115).name();

    QString s;
    s += QStringLiteral("QWidget{font-family:'Segoe UI','Microsoft YaHei',sans-serif;font-size:12px;color:%1;}").arg(text);
    s += QStringLiteral("QMainWindow,QDialog{background:%1;}").arg(surface);
    s += QStringLiteral("QLabel{color:%1;}").arg(text);
    s += QStringLiteral("#hintLabel{color:%1;font-size:11px;}").arg(text);
    s += QStringLiteral("#sidePanel{background:%1;}").arg(panel);
    s += QStringLiteral("#ribbonBar,#quickAccessToolbar,#mdStatusBar{background:%1;color:%2;border-color:%3;}")
            .arg(bg, text, border);
    s += QStringLiteral("#ribbonAccentLine{background:%1;border:none;}").arg(accent);
    s += QStringLiteral("#qatSeparator,#ribbonTabSeparator,#ribbonGroupSeparator{background:%1;border:none;}").arg(border);
    s += QStringLiteral("#ribbonGroupTitle,#statusLabel,#statusButton{color:%1;}").arg(text);
    s += QStringLiteral("QTabWidget#ribbonTabWidget::pane{border:none;border-top:1px solid %1;background:%2;top:-1px;}")
            .arg(border, bg);
    s += QStringLiteral("QTabBar#ribbonTabBar::tab{background:transparent;color:%1;border:none;border-bottom:2px solid transparent;padding:7px 18px;}")
            .arg(text);
    s += QStringLiteral("QTabBar#ribbonTabBar::tab:selected{color:%1;border-bottom:2px solid %2;}").arg(accent, accent);
    s += QStringLiteral("QTabBar#ribbonTabBar::tab:hover:!selected{background:%1;}").arg(hover);
    s += QStringLiteral("#ribbonTab{background:%1;}#ribbonButton{color:%2;background:transparent;border:1px solid transparent;border-radius:4px;padding:2px 8px;}")
            .arg(bg, text);
    s += QStringLiteral("#ribbonButton:hover{background:%1;border:1px solid %2;}").arg(hover, border);
    s += QStringLiteral("#ribbonButton:pressed,#ribbonButton:checked{background:%1;}").arg(sel);
    s += QStringLiteral("QPlainTextEdit,QTextEdit{background:%1;color:%2;selection-background-color:%3;border:none;font-family:Consolas,monospace;font-size:14px;}")
            .arg(surface, text, sel);
    s += QStringLiteral("QTabWidget#editorTabWidget::pane{border:none;background:%1;}").arg(surface);
    s += QStringLiteral("QTabBar#editorTabBar::tab{background:%1;color:%2;border:1px solid %3;border-top:2px solid transparent;padding:6px 14px;}")
            .arg(bg, text, border);
    s += QStringLiteral("QTabBar#editorTabBar::tab:selected{background:%1;border-top:2px solid %2;}").arg(surface, accent);
    s += QStringLiteral("QTreeView,QTreeWidget,QListWidget{background:%1;color:%2;border:none;outline:none;}").arg(panel, text);
    s += QStringLiteral("QTreeView::item:selected,QTreeWidget::item:selected,QListWidget::item:selected{background:%1;color:%2;}").arg(sel, text);
    s += QStringLiteral("QPushButton{background:%1;color:%2;border:1px solid %3;border-radius:4px;padding:6px 16px;}")
            .arg(surface, text, border);
    s += QStringLiteral("QPushButton:hover{background:%1;}QPushButton:default,#primaryButton{background:%2;color:#ffffff;border:1px solid %3;}")
            .arg(hover, accent, accent);
    s += QStringLiteral("QLineEdit,QSpinBox,QComboBox,QTextBrowser{background:%1;color:%2;border:1px solid %3;border-radius:4px;padding:5px 8px;}")
            .arg(surface, text, border);
    s += QStringLiteral("QLineEdit:focus,QSpinBox:focus,QComboBox:focus{border:1px solid %1;}").arg(accent);
    s += QStringLiteral("QCheckBox,QRadioButton{color:%1;}QGroupBox{border:1px solid %2;border-radius:6px;margin-top:12px;padding-top:12px;}")
            .arg(text, border);
    s += QStringLiteral("QMenu{background:%1;color:%2;border:1px solid %3;border-radius:6px;padding:4px;}")
            .arg(surface, text, border);
    s += QStringLiteral("QMenu::item:selected{background:%1;}").arg(sel);
    s += QStringLiteral("QToolTip{background:%1;color:%2;border:1px solid %3;border-radius:4px;padding:5px 8px;}")
            .arg(surface, text, border);
    s += QStringLiteral("QSplitter::handle{background:%1;}QScrollBar:vertical,QScrollBar:horizontal{background:transparent;border:none;}")
            .arg(border);
    s += QStringLiteral("QScrollBar::handle:vertical,QScrollBar::handle:horizontal{background:%1;border-radius:5px;min-height:32px;min-width:32px;}")
            .arg(border);
    s += QStringLiteral("QStatusBar::item,#statusButton,#statusLabel{border:none;background:transparent;}");
    return s;
}

void ThemeManager::saveCustomScheme(const ColorScheme &c)
{
    QSettings s(QSettings::IniFormat, QSettings::UserScope, "MDRead", "MDRead");
    s.beginGroup("CustomTheme");
    s.setValue("accentColor",c.accentColor.name()); s.setValue("editorBg",c.editorBg.name());
    s.setValue("editorText",c.editorText.name()); s.setValue("editorLineHighlight",c.editorLineHighlight.name());
    s.setValue("sidebarBg",c.sidebarBg.name()); s.setValue("sidebarText",c.sidebarText.name());
    s.setValue("ribbonBg",c.ribbonBg.name()); s.setValue("ribbonQatBg",c.ribbonQatBg.name());
    s.setValue("previewBg",c.previewBg.name()); s.setValue("statusBarBg",c.statusBarBg.name());
    s.setValue("borderColor",c.borderColor.name()); s.setValue("selectionBg",c.selectionBg.name());
    s.setValue("searchHighlight",c.searchHighlight.name()); s.setValue("searchCurrent",c.searchCurrent.name());
    s.setValue("tabActiveBg",c.tabActiveBg.name()); s.setValue("tabInactiveBg",c.tabInactiveBg.name());
    s.endGroup();
}

ThemeManager::ColorScheme ThemeManager::loadCustomScheme() const
{
    ColorScheme c;
    QSettings s(QSettings::IniFormat, QSettings::UserScope, "MDRead", "MDRead");
    s.beginGroup("CustomTheme");
    auto ld = [&](const QString &k, QColor &v){ QString x=s.value(k).toString(); if(!x.isEmpty()) v=QColor(x); };
    ld("accentColor",c.accentColor); ld("editorBg",c.editorBg); ld("editorText",c.editorText);
    ld("editorLineHighlight",c.editorLineHighlight); ld("sidebarBg",c.sidebarBg); ld("sidebarText",c.sidebarText);
    ld("ribbonBg",c.ribbonBg); ld("ribbonQatBg",c.ribbonQatBg); ld("previewBg",c.previewBg);
    ld("statusBarBg",c.statusBarBg); ld("borderColor",c.borderColor); ld("selectionBg",c.selectionBg);
    ld("searchHighlight",c.searchHighlight); ld("searchCurrent",c.searchCurrent);
    ld("tabActiveBg",c.tabActiveBg); ld("tabInactiveBg",c.tabInactiveBg);
    s.endGroup();
    return c;
}

QString ThemeManager::loadStyleSheet(const QString &name) const
{
    QFile f(QString(":/themes/%1.qss").arg(name));
    if (!f.open(QIODevice::ReadOnly|QIODevice::Text)) {
        f.setFileName(QCoreApplication::applicationDirPath()+QString("/themes/%1.qss").arg(name));
        if (!f.open(QIODevice::ReadOnly|QIODevice::Text)) return {};
    }
    return f.readAll();
}

} // namespace mdread
