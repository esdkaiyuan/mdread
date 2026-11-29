#pragma once
#include <QObject>
#include <QApplication>
#include <QColor>

namespace mdread {

class ThemeManager : public QObject
{
    Q_OBJECT
public:
    enum class Theme { Light, Dark, System, Custom };

    struct ColorScheme {
        QColor accentColor       = QColor("#2b579a");
        QColor editorBg          = QColor("#ffffff");
        QColor editorText        = QColor("#333333");
        QColor editorLineHighlight = QColor("#f0f4ff");
        QColor sidebarBg         = QColor("#f8f9fa");
        QColor sidebarText       = QColor("#333333");
        QColor ribbonBg          = QColor("#f5f6f7");
        QColor ribbonQatBg       = QColor("#2b579a");
        QColor previewBg         = QColor("#ffffff");
        QColor statusBarBg       = QColor("#f5f6f7");
        QColor borderColor       = QColor("#d0d0d0");
        QColor selectionBg       = QColor("#b3d4fc");
        QColor searchHighlight   = QColor("#fff3a8");
        QColor searchCurrent     = QColor("#ff9632");
        QColor tabActiveBg       = QColor("#ffffff");
        QColor tabInactiveBg     = QColor("#f0f0f0");
    };

    static ThemeManager &instance();
    void initialize(QApplication *app);
    Theme currentTheme() const { return m_current; }
    void setTheme(Theme theme);
    void setTheme(const QString &themeName);
    bool isDark() const;
    ColorScheme colorScheme() const { return m_colorScheme; }
    void setCustomColorScheme(const ColorScheme &scheme);
    static ColorScheme presetScheme(Theme theme);
    void saveCustomScheme(const ColorScheme &scheme);
    ColorScheme loadCustomScheme() const;
    QString generateStyleSheet(const ColorScheme &scheme) const;
    QString loadStyleSheet(const QString &name) const;

signals:
    void themeChanged(Theme theme);
    void colorSchemeChanged(const ColorScheme &scheme);

private:
    ThemeManager() = default;
    void applyColorScheme(const ColorScheme &scheme);
    /// Push the scheme into the application palette as well as the stylesheet.
    /// A stylesheet only covers the selectors it names; Qt paints the parts it
    /// does not name - the base of a tab bar, the viewport of a scroll area,
    /// tool tips - from the palette. Leaving the palette at the system default
    /// meant a light theme inherited dark chrome whenever the OS was in dark
    /// mode.
    void applyPalette(const ColorScheme &scheme);
    QApplication *m_app = nullptr;
    Theme m_current = Theme::Light;
    ColorScheme m_colorScheme;
};

} // namespace mdread
