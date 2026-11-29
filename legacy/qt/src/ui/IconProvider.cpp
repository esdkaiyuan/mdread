#include "IconProvider.h"

#include <QFile>
#include <QImage>
#include <QPainter>
#include <QPixmap>
#include <QSvgRenderer>

namespace mdread {

IconProvider &IconProvider::instance()
{
    static IconProvider s;
    return s;
}

IconProvider::IconProvider(QObject *parent)
    : QObject(parent)
    , m_foreground(QColor("#3b3a39"))
    , m_accent(QColor("#2b579a"))
{
}

QPixmap IconProvider::render(const QString &name, const QColor &color, int size)
{
    QFile file(QStringLiteral(":/icons/%1.svg").arg(name));
    if (!file.open(QIODevice::ReadOnly))
        return {};

    QByteArray svg = file.readAll();
    svg.replace(QByteArrayLiteral("%%COLOR%%"), color.name(QColor::HexRgb).toUtf8());

    QSvgRenderer renderer(svg);
    if (!renderer.isValid())
        return {};

    QImage image(size, size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);

    QPainter painter(&image);
    renderer.render(&painter);
    painter.end();

    return QPixmap::fromImage(image);
}

QIcon IconProvider::icon(const QString &name) const
{
    if (name.isEmpty())
        return {};

    auto it = m_cache.constFind(name);
    if (it != m_cache.constEnd())
        return it.value();

    QIcon result;
    const QPixmap normal = render(name, m_foreground, 32);
    const QPixmap active = render(name, m_accent, 32);
    if (!normal.isNull())
        result.addPixmap(normal, QIcon::Normal, QIcon::Off);
    if (!active.isNull())
        result.addPixmap(active, QIcon::Active, QIcon::Off);
    // Qt derives a suitable disabled pixmap from the normal one automatically.

    m_cache.insert(name, result);
    return result;
}

void IconProvider::setPalette(const QColor &foreground, const QColor &accent, bool dark)
{
    if (m_foreground == foreground && m_accent == accent && m_dark == dark)
        return;

    m_foreground = foreground;
    m_accent = accent;
    m_dark = dark;
    m_cache.clear();
    emit iconsChanged();
}

} // namespace mdread
