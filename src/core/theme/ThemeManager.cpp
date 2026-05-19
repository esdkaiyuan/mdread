#include "ThemeManager.h"
#include "app/AppConfig.h"
#include <QFile>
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
        auto sc = m_app->styleHints()->colorScheme();
        theme = (sc == Qt::ColorScheme::Dark) ? Theme::Dark : Theme::Light;
    }
    m_current = theme;
    if (theme == Theme::Custom) {
        applyColorScheme(m_colorScheme);
        AppConfig::instance().setTheme("custom");
    } else {
        m_colorScheme = presetScheme(theme);
        QString n = (theme == Theme::Dark) ? "dark" : "light";
        if (m_app) m_app->setStyleSheet(loadStyleSheet(n));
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
        cs.accentColor=QColor("#569cd6"); cs.editorBg=QColor("#1e1e1e"); cs.editorText=QColor("#d4d4d4");
        cs.editorLineHighlight=QColor("#2a2d2e"); cs.sidebarBg=QColor("#252526"); cs.sidebarText=QColor("#cccccc");
        cs.ribbonBg=QColor("#333333"); cs.ribbonQatBg=QColor("#1e1e1e"); cs.previewBg=QColor("#1e1e1e");
        cs.statusBarBg=QColor("#007acc"); cs.borderColor=QColor("#404040"); cs.selectionBg=QColor("#264f78");
        cs.searchHighlight=QColor("#623a16"); cs.searchCurrent=QColor("#9e6a03");
        cs.tabActiveBg=QColor("#1e1e1e"); cs.tabInactiveBg=QColor("#2d2d2d");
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
}

QString ThemeManager::generateStyleSheet(const ColorScheme &c) const
{
    QString s;
    s += QString("QMainWindow{background:%1;}").arg(c.ribbonBg.name());
    s += QString("QSplitter::handle{background:%1;width:1px;}").arg(c.borderColor.name());
    s += QString("QPlainTextEdit{background:%1;color:%2;selection-background-color:%3;border:none;font-family:Consolas,monospace;font-size:14px;}")
        .arg(c.editorBg.name(), c.editorText.name(), c.selectionBg.name());
    s += QString("QTabWidget::pane{border:1px solid %1;background:%2;}").arg(c.borderColor.name(), c.tabActiveBg.name());
    s += QString("QTabBar::tab{padding:6px 14px;border:1px solid %1;border-bottom:none;background:%2;color:%3;}")
        .arg(c.borderColor.name(), c.tabInactiveBg.name(), c.editorText.name());
    s += QString("QTabBar::tab:selected{background:%1;border-top:2px solid %2;color:%2;}")
        .arg(c.tabActiveBg.name(), c.accentColor.name());
    s += QString("QTreeView,QTreeWidget,QListWidget{background:%1;color:%2;border:none;}")
        .arg(c.sidebarBg.name(), c.sidebarText.name());
    s += QString("QTreeView::item:selected,QTreeWidget::item:selected{background:%1;}").arg(c.selectionBg.name());
    s += QString("QScrollBar:vertical{background:%1;width:10px;border:none;}").arg(c.ribbonBg.name());
    s += QString("QScrollBar::handle:vertical{background:%1;min-height:30px;border-radius:5px;}").arg(c.borderColor.name());
    s += "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;}";
    s += QString("QStatusBar{background:%1;border-top:1px solid %2;color:%3;font-size:12px;}QStatusBar::item{border:none;}")
        .arg(c.statusBarBg.name(), c.borderColor.name(), c.editorText.name());
    s += QString("QDialog{background:%1;color:%2;}").arg(c.ribbonBg.name(), c.editorText.name());
    s += QString("QLabel{color:%1;}QCheckBox{color:%1;}").arg(c.editorText.name());
    s += QString("QPushButton{background:%1;border:1px solid %2;border-radius:4px;padding:6px 16px;color:%3;}")
        .arg(c.tabInactiveBg.name(), c.borderColor.name(), c.editorText.name());
    s += QString("QPushButton:hover{background:%1;}").arg(c.borderColor.name());
    s += QString("QPushButton:default{background:%1;color:white;border:1px solid %1;}").arg(c.accentColor.name());
    s += QString("QLineEdit,QSpinBox,QComboBox{border:1px solid %1;border-radius:3px;padding:4px 8px;background:%2;color:%3;}")
        .arg(c.borderColor.name(), c.editorBg.name(), c.editorText.name());
    s += QString("QLineEdit:focus,QSpinBox:focus,QComboBox:focus{border:1px solid %1;}").arg(c.accentColor.name());
    s += QString("QGroupBox{border:1px solid %1;border-radius:4px;margin-top:8px;padding-top:16px;color:%2;}")
        .arg(c.borderColor.name(), c.editorText.name());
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
