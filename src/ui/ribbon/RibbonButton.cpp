#include "RibbonButton.h"
#include "ui/DesignTokens.h"
#include "ui/IconProvider.h"
#include <QSizePolicy>

namespace mdread {

RibbonButton::RibbonButton(QWidget *parent)
    : QToolButton(parent)
{
    applyStyle();
    ensureConnections();
}

RibbonButton::RibbonButton(const QIcon &icon, const QString &text,
                           ButtonSize size, QWidget *parent)
    : QToolButton(parent), m_size(size)
{
    setIcon(icon);
    setText(text);
    setToolTip(text);
    // Keep the untranslated source so MainWindow can re-run tr() on a
    // language switch without rebuilding every ribbon button.
    setProperty("trSource", text);
    applyStyle();
    ensureConnections();
}

RibbonButton::RibbonButton(const QString &iconName, const QString &text,
                           ButtonSize size, QWidget *parent)
    : QToolButton(parent), m_size(size), m_iconName(iconName)
{
    setText(text);
    setToolTip(text);
    setProperty("trSource", text);
    applyStyle();
    applyIcon();
    ensureConnections();
}

void RibbonButton::setIconName(const QString &name)
{
    m_iconName = name;
    applyIcon();
}

void RibbonButton::setButtonSize(ButtonSize size)
{
    m_size = size;
    applyStyle();
}

void RibbonButton::applyStyle()
{
    setObjectName(QStringLiteral("ribbonButton"));

    if (m_size == ButtonSize::Large) {
        setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        setIconSize(QSize(tokens::IconLarge, tokens::IconLarge));
        setFixedSize(tokens::RibbonLargeWidth, tokens::RibbonLargeHeight);
        setProperty("ribbonSize", "large");
    } else {
        setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        setIconSize(QSize(tokens::IconSmall, tokens::IconSmall));
        // Three small rows must total one large button (3 x 24 = 72) so the
        // two button classes share the same command height.
        setFixedHeight(tokens::RibbonSmallHeight);
        setMinimumWidth(tokens::RibbonSmallMinWidth);
        setProperty("ribbonSize", "small");
    }

    setAutoRaise(true);
    setFocusPolicy(Qt::NoFocus);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
}

void RibbonButton::applyIcon()
{
    if (!m_iconName.isEmpty())
        setIcon(IconProvider::instance().icon(m_iconName));
}

void RibbonButton::ensureConnections()
{
    // Qt::UniqueConnection is unreliable with functor slots, so track the
    // handle explicitly instead of relying on Qt's de-duplication.
    if (m_iconConnection)
        return;
    m_iconConnection = connect(&IconProvider::instance(), &IconProvider::iconsChanged,
                                this, [this]() { applyIcon(); });
}

void RibbonButton::enterEvent(QEnterEvent *event)
{
    QToolButton::enterEvent(event);
}

void RibbonButton::leaveEvent(QEvent *event)
{
    QToolButton::leaveEvent(event);
}

} // namespace mdread
