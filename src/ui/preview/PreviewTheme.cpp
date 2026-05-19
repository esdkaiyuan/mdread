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
        {"github", tr("GitHub"), tr("Clean GitHub README style"), ":/themes/preview/github.css"},
        {"vue",    tr("Vue"),    tr("Vue documentation style"),   ":/themes/preview/vue.css"},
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
