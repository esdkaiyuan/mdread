#pragma once
#include <QObject>
#include <QString>

namespace mdread {

/**
 * PreviewTheme - Manages CSS themes for the preview panel.
 */
class PreviewTheme : public QObject
{
    Q_OBJECT
public:
    struct ThemeInfo {
        QString id;
        QString name;
        QString description;
        QString cssPath;
    };

    static PreviewTheme &instance();
    QVector<ThemeInfo> availableThemes() const;
    QString themeCSS(const QString &themeId) const;

private:
    PreviewTheme() = default;
};

} // namespace mdread
