#include "AppConfig.h"
#include <QStandardPaths>

namespace mdread {

AppConfig &AppConfig::instance()
{
    static AppConfig s_instance;
    return s_instance;
}

AppConfig::AppConfig()
    : QObject(nullptr)
    , m_settings(QSettings::IniFormat, QSettings::UserScope, "MDRead", "MDRead")
{
}

// ─── General ────────────────────────────────────────────────────

QString AppConfig::language() const
{
    return m_settings.value("General/Language", "en_US").toString();
}

void AppConfig::setLanguage(const QString &locale)
{
    m_settings.setValue("General/Language", locale);
    emit languageChanged(locale);
}

QString AppConfig::theme() const
{
    return m_settings.value("General/Theme", "light").toString();
}

void AppConfig::setTheme(const QString &theme)
{
    m_settings.setValue("General/Theme", theme);
    emit themeChanged(theme);
}

QString AppConfig::previewTheme() const
{
    return m_settings.value("General/PreviewTheme", "github").toString();
}

void AppConfig::setPreviewTheme(const QString &name)
{
    m_settings.setValue("General/PreviewTheme", name);
    emit previewThemeChanged(name);
}

// ─── Editor ─────────────────────────────────────────────────────

QFont AppConfig::editorFont() const
{
    QFont defaultFont("Consolas", 12);
#ifdef Q_OS_MAC
    defaultFont = QFont("Menlo", 13);
#elif defined(Q_OS_LINUX)
    defaultFont = QFont("DejaVu Sans Mono", 11);
#endif
    return m_settings.value("Editor/Font", defaultFont).value<QFont>();
}

void AppConfig::setEditorFont(const QFont &font)
{
    m_settings.setValue("Editor/Font", font);
    emit editorFontChanged(font);
}

int AppConfig::tabWidth() const
{
    return m_settings.value("Editor/TabWidth", 4).toInt();
}

void AppConfig::setTabWidth(int width)
{
    m_settings.setValue("Editor/TabWidth", width);
}

bool AppConfig::wordWrap() const
{
    return m_settings.value("Editor/WordWrap", true).toBool();
}

void AppConfig::setWordWrap(bool wrap)
{
    m_settings.setValue("Editor/WordWrap", wrap);
}

bool AppConfig::showLineNumbers() const
{
    return m_settings.value("Editor/ShowLineNumbers", true).toBool();
}

void AppConfig::setShowLineNumbers(bool show)
{
    m_settings.setValue("Editor/ShowLineNumbers", show);
}

bool AppConfig::showMiniMap() const
{
    return m_settings.value("Editor/ShowMiniMap", false).toBool();
}

void AppConfig::setShowMiniMap(bool show)
{
    m_settings.setValue("Editor/ShowMiniMap", show);
}

// ─── View ───────────────────────────────────────────────────────

AppConfig::ViewMode AppConfig::viewMode() const
{
    return static_cast<ViewMode>(
        m_settings.value("View/Mode", static_cast<int>(ViewMode::SplitHorizontal)).toInt());
}

void AppConfig::setViewMode(ViewMode mode)
{
    m_settings.setValue("View/Mode", static_cast<int>(mode));
    emit viewModeChanged(mode);
}

bool AppConfig::showFileTree() const
{
    return m_settings.value("View/ShowFileTree", true).toBool();
}

void AppConfig::setShowFileTree(bool show)
{
    m_settings.setValue("View/ShowFileTree", show);
}

bool AppConfig::showOutline() const
{
    return m_settings.value("View/ShowOutline", true).toBool();
}

void AppConfig::setShowOutline(bool show)
{
    m_settings.setValue("View/ShowOutline", show);
}

// ─── File ───────────────────────────────────────────────────────

QStringList AppConfig::recentFiles() const
{
    return m_settings.value("File/RecentFiles").toStringList();
}

void AppConfig::addRecentFile(const QString &filePath)
{
    QStringList files = recentFiles();
    files.removeAll(filePath);
    files.prepend(filePath);
    while (files.size() > maxRecentFiles())
        files.removeLast();
    m_settings.setValue("File/RecentFiles", files);
}

void AppConfig::clearRecentFiles()
{
    m_settings.setValue("File/RecentFiles", QStringList());
}

int AppConfig::maxRecentFiles() const
{
    return 15;
}

QString AppConfig::lastOpenDir() const
{
    return m_settings.value("File/LastOpenDir",
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).toString();
}

void AppConfig::setLastOpenDir(const QString &dir)
{
    m_settings.setValue("File/LastOpenDir", dir);
}

QString AppConfig::workspaceDir() const
{
    return m_settings.value("File/WorkspaceDir").toString();
}

void AppConfig::setWorkspaceDir(const QString &dir)
{
    m_settings.setValue("File/WorkspaceDir", dir);
}

// ─── Window State ───────────────────────────────────────────────

QByteArray AppConfig::windowGeometry() const
{
    return m_settings.value("Window/Geometry").toByteArray();
}

void AppConfig::setWindowGeometry(const QByteArray &geometry)
{
    m_settings.setValue("Window/Geometry", geometry);
}

QByteArray AppConfig::windowState() const
{
    return m_settings.value("Window/State").toByteArray();
}

void AppConfig::setWindowState(const QByteArray &state)
{
    m_settings.setValue("Window/State", state);
}

// ─── Export ─────────────────────────────────────────────────────

QString AppConfig::lastExportDir() const
{
    return m_settings.value("Export/LastDir",
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).toString();
}

void AppConfig::setLastExportDir(const QString &dir)
{
    m_settings.setValue("Export/LastDir", dir);
}

QString AppConfig::lastExportFormat() const
{
    return m_settings.value("Export/LastFormat", "pdf").toString();
}

void AppConfig::setLastExportFormat(const QString &format)
{
    m_settings.setValue("Export/LastFormat", format);
}

} // namespace mdread
