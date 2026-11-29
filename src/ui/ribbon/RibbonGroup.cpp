#include "RibbonGroup.h"
#include "RibbonButton.h"
#include "ui/DesignTokens.h"
#include <QFrame>

namespace mdread {

RibbonGroup::RibbonGroup(const QString &title, QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    // Store the untranslated caption once; setTitle() must not overwrite it.
    setProperty("trSource", title);
    setTitle(title);
}

void RibbonGroup::setupUi()
{
    setObjectName(QStringLiteral("ribbonGroup"));

    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(tokens::RibbonGroupMarginH,
                                     tokens::RibbonGroupMarginTop,
                                     tokens::RibbonGroupMarginH,
                                     tokens::RibbonGroupMarginBottom);
    m_mainLayout->setSpacing(tokens::Space2);

    // Content area: columns of stacked small buttons, exactly like Office.
    auto *contentWidget = new QWidget(this);
    contentWidget->setObjectName(QStringLiteral("ribbonGroupContent"));
    m_contentLayout = new QHBoxLayout(contentWidget);
    m_contentLayout->setContentsMargins(0, 0, 0, 0);
    m_contentLayout->setSpacing(tokens::Space4);
    m_contentLayout->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    m_mainLayout->addWidget(contentWidget, 1);

    // Group caption at the bottom, centred
    m_titleLabel = new QLabel(this);
    m_titleLabel->setObjectName(QStringLiteral("ribbonGroupTitle"));
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setFixedHeight(tokens::RibbonGroupCaption);
    m_mainLayout->addWidget(m_titleLabel, 0);
}

void RibbonGroup::newColumn()
{
    m_currentColumn = new QVBoxLayout();
    m_currentColumn->setContentsMargins(0, 0, 0, 0);
    // Rows must total exactly RibbonLargeHeight, so no gap between them.
    m_currentColumn->setSpacing(tokens::RibbonColumnSpacing);
    // Top-aligned so a short column starts on the same baseline as a
    // full three-row column instead of floating in the middle.
    m_currentColumn->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_contentLayout->addLayout(m_currentColumn);
    m_smallCount = 0;
}

void RibbonGroup::addButton(RibbonButton *button)
{
    if (!button)
        return;

    if (button->buttonSize() == RibbonButton::ButtonSize::Large) {
        newColumn();
        m_currentColumn->addWidget(button, 0, Qt::AlignCenter);
        m_currentColumn = nullptr; // large buttons never share a column
        m_buttons.append(button);
        return;
    }

    if (!m_currentColumn || m_smallCount >= 3)
        newColumn();

    m_currentColumn->addWidget(button, 0, Qt::AlignLeft);
    ++m_smallCount;
    m_buttons.append(button);
}

void RibbonGroup::addWidget(QWidget *widget)
{
    if (!m_currentColumn)
        newColumn();
    m_currentColumn->addWidget(widget, 0, Qt::AlignLeft);
}

void RibbonGroup::addSeparator()
{
    auto *sep = new QFrame(this);
    sep->setObjectName(QStringLiteral("ribbonGroupSeparator"));
    sep->setFrameShape(QFrame::NoFrame);
    sep->setFixedWidth(tokens::RibbonDividerWidth);
    sep->setFixedHeight(tokens::RibbonDividerHeight);
    m_contentLayout->addWidget(sep);
    // A divider ends the current run: the next button must start a new column
    // instead of stacking below the line.
    m_currentColumn = nullptr;
    m_smallCount = 0;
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
