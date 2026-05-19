#include "RibbonGroup.h"
#include "RibbonButton.h"
#include <QFrame>

namespace mdread {

RibbonGroup::RibbonGroup(const QString &title, QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    setTitle(title);
}

void RibbonGroup::setupUi()
{
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(4, 2, 4, 0);
    m_mainLayout->setSpacing(1);

    // Content area for buttons
    auto *contentWidget = new QWidget(this);
    m_contentLayout = new QHBoxLayout(contentWidget);
    m_contentLayout->setContentsMargins(2, 2, 2, 2);
    m_contentLayout->setSpacing(2);
    m_contentLayout->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    m_mainLayout->addWidget(contentWidget, 1);

    // Title label at bottom, centered
    m_titleLabel = new QLabel(this);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setStyleSheet(
        "QLabel { color: #666; font-size: 10px; padding: 0 4px; }");
    m_mainLayout->addWidget(m_titleLabel, 0);
}

void RibbonGroup::addButton(RibbonButton *button)
{
    m_contentLayout->addWidget(button);
    m_buttons.append(button);
}

void RibbonGroup::addWidget(QWidget *widget)
{
    m_contentLayout->addWidget(widget);
}

void RibbonGroup::addSeparator()
{
    auto *sep = new QFrame(this);
    sep->setFrameShape(QFrame::VLine);
    sep->setFrameShadow(QFrame::Sunken);
    sep->setFixedWidth(1);
    sep->setStyleSheet("QFrame { color: #ccc; }");
    m_contentLayout->addWidget(sep);
}

void RibbonGroup::setTitle(const QString &title)
{
    m_titleLabel->setText(title);
}

QString RibbonGroup::title() const
{
    return m_titleLabel->text();
}

} // namespace mdread
