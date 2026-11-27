#include "PreviewTheme.h"
#include <QFile>

namespace mdread {

PreviewTheme &PreviewTheme::instance()
{
    static PreviewTheme s;
    return s;
}

QVector<PreviewTheme::ThemeInfo> PreviewTheme::availableThemes() const
{
    return {
        {QLatin1String("github"),   tr("GitHub"),   QLatin1String(":/themes/preview/github.css")},
        {QLatin1String("vue"),      tr("Vue"),      QLatin1String(":/themes/preview/vue.css")},
        {QLatin1String("academic"), tr("Academic"), QLatin1String(":/themes/preview/academic.css")},
        {QLatin1String("night"),    tr("Night Owl"), QLatin1String(":/themes/preview/night.css")},
    };
}

QString PreviewTheme::themeCSS(const QString &themeId) const
{
    for (const auto &t : availableThemes()) {
        if (t.id == themeId) {
            QFile f(t.cssPath);
            if (f.open(QIODevice::ReadOnly))
                return f.readAll();
        }
    }
    return {};
}

} // namespace mdread
