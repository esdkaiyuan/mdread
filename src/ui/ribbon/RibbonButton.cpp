#include "RibbonButton.h"

namespace mdread {

RibbonButton::RibbonButton(QWidget *parent)
    : QToolButton(parent)
{
    applyStyle();
}

RibbonButton::RibbonButton(const QIcon &icon, const QString &text,
                           ButtonSize size, QWidget *parent)
    : QToolButton(parent), m_size(size)
{
    setIcon(icon);
    setText(text);
    applyStyle();
}

void RibbonButton::setButtonSize(ButtonSize size)
{
    m_size = size;
    applyStyle();
}

void RibbonButton::applyStyle()
{
    if (m_size == ButtonSize::Large) {
        setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        setIconSize(QSize(32, 32));
        setFixedSize(64, 64);
    } else {
        setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        setIconSize(QSize(16, 16));
        setMinimumHeight(28);
    }

    setAutoRaise(true);
    setFocusPolicy(Qt::NoFocus);
    setCursor(Qt::PointingHandCursor);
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
