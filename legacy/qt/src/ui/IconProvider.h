#pragma once

#include <QObject>
#include <QIcon>
#include <QColor>
#include <QHash>

namespace mdread {

/**
 * IconProvider - Theme-aware vector icon service.
 *
 * Ribbon SVGs are stored in the Qt resource system with a %%COLOR%% marker.
 * Here they are rasterised with the current theme's foreground colour, so one
 * icon set serves both light and dark themes. Widgets that cache a QIcon should
 * connect to iconsChanged() to refresh themselves after a theme switch.
 */
class IconProvider : public QObject
{
    Q_OBJECT

public:
    static IconProvider &instance();

    /// Rasterise and return the icon for a resource name such as "bold".
    QIcon icon(const QString &name) const;

    /// Update the active palette and invalidate all cached icons.
    void setPalette(const QColor &foreground, const QColor &accent, bool dark);

    bool isDark() const { return m_dark; }
    QColor foreground() const { return m_foreground; }
    QColor accent() const { return m_accent; }

signals:
    void iconsChanged();

private:
    explicit IconProvider(QObject *parent = nullptr);

    static QPixmap render(const QString &name, const QColor &color, int size);

    QColor m_foreground;
    QColor m_accent;
    bool m_dark = false;
    mutable QHash<QString, QIcon> m_cache;
};

} // namespace mdread
