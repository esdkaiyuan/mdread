#pragma once

#include <QObject>
#include <QVector>
#include <QString>

namespace mdread {

/**
 * PreviewTheme - Registry of available preview (rendered HTML) CSS themes.
 */
class PreviewTheme : public QObject
{
    Q_OBJECT
public:
    struct ThemeInfo {
        QString id;        // "github"
        QString name;      // display name (translated)
        QString cssPath;   // resource path
    };

    static PreviewTheme &instance();

    QVector<ThemeInfo> availableThemes() const;
    QString themeCSS(const QString &themeId) const;
};

} // namespace mdread
