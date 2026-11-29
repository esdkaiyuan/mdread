#pragma once

#include <QFile>
#include <QString>

namespace mdread {

/**
 * documentStyleSheet - the shared document typography
 * (resources/themes/preview/document.css).
 *
 * The live preview and every export inline the very same sheet, so a
 * document is typeset identically on screen, in the rendered PDF and in
 * the exported standalone HTML. Skins (github / vue / academic / night)
 * only re-paint it through CSS custom properties.
 */
inline QString documentStyleSheet()
{
    // Read once: the preview rebuilds its page on every edit, and the sheet
    // is a compile-time resource that cannot change while the app runs.
    static const QString sheet = [] {
        QFile file(QStringLiteral(":/themes/preview/document.css"));
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
            return QString();
        return QString::fromUtf8(file.readAll());
    }();
    return sheet;
}

} // namespace mdread
