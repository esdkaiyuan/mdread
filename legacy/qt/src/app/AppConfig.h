#pragma once

#include <QObject>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QFont>

namespace mdread {

/**
 * AppConfig - Centralized settings manager wrapping QSettings.
 * Singleton pattern for global access.
 */
class AppConfig : public QObject
{
    Q_OBJECT

public:
    static AppConfig &instance();

    // ── General ─────────────────────────────────────
    QString language() const;
    void setLanguage(const QString &locale);

    QString theme() const;           // "light", "dark", "system"
    void setTheme(const QString &theme);

    QString previewTheme() const;    // "github", "vue", "academic"
    void setPreviewTheme(const QString &name);

    // ── Editor ──────────────────────────────────────
    QFont editorFont() const;
    void setEditorFont(const QFont &font);

    int tabWidth() const;
    void setTabWidth(int width);

    bool wordWrap() const;
    void setWordWrap(bool wrap);

    bool showLineNumbers() const;
    void setShowLineNumbers(bool show);

    bool showMiniMap() const;
    void setShowMiniMap(bool show);

    // ── View ────────────────────────────────────────
    enum class ViewMode { EditorOnly, PreviewOnly, SplitHorizontal, SplitVertical };
    ViewMode viewMode() const;
    void setViewMode(ViewMode mode);

    bool showFileTree() const;
    void setShowFileTree(bool show);

    bool showOutline() const;
    void setShowOutline(bool show);

    // ── File ────────────────────────────────────────
    QStringList recentFiles() const;
    void addRecentFile(const QString &filePath);
    void clearRecentFiles();
    int maxRecentFiles() const;

    QString lastOpenDir() const;
    void setLastOpenDir(const QString &dir);

    /// Last folder opened in the file tree, restored on the next launch.
    QString workspaceDir() const;
    void setWorkspaceDir(const QString &dir);

    // ── Window State ────────────────────────────────
    QByteArray windowGeometry() const;
    void setWindowGeometry(const QByteArray &geometry);

    QByteArray windowState() const;
    void setWindowState(const QByteArray &state);

    // ── Export ──────────────────────────────────────
    QString lastExportDir() const;
    void setLastExportDir(const QString &dir);

    QString lastExportFormat() const;
    void setLastExportFormat(const QString &format);

signals:
    void languageChanged(const QString &locale);
    void themeChanged(const QString &theme);
    void previewThemeChanged(const QString &name);
    void editorFontChanged(const QFont &font);
    void viewModeChanged(ViewMode mode);

private:
    AppConfig();
    ~AppConfig() override = default;

    QSettings m_settings;
};

} // namespace mdread
