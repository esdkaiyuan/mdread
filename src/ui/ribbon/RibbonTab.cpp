#include "RibbonTab.h"
#include "RibbonGroup.h"
#include "ui/DesignTokens.h"
#include <QFrame>

namespace mdread {

RibbonTab::RibbonTab(const QString &name, QWidget *parent)
    : QWidget(parent), m_name(name)
{
    setupUi();
}

void RibbonTab::setupUi()
{
    setObjectName(QStringLiteral("ribbonTab"));

    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(tokens::Space6, 0, tokens::Space6, 0);
    m_layout->setSpacing(0);
    m_layout->setAlignment(Qt::AlignLeft);

    // Stretch at the end to push groups to the left
    m_layout->addStretch(1);
}

RibbonGroup *RibbonTab::addGroup(const QString &title)
{
    auto *group = new RibbonGroup(title, this);
    addGroup(group);
    return group;
}

void RibbonTab::addGroup(RibbonGroup *group)
{
    // Insert before the trailing stretch
    int insertPos = m_layout->count() - 1;
    if (insertPos < 0) insertPos = 0;

    // Vertical hairline between groups
    if (!m_groups.isEmpty()) {
        auto *sep = new QFrame(this);
        sep->setObjectName(QStringLiteral("ribbonTabSeparator"));
        sep->setFrameShape(QFrame::NoFrame);
        sep->setFixedWidth(tokens::RibbonDividerWidth);
        // Keep the hairline shorter than the group so it reads as a divider
        // between commands rather than a full-height border.
        sep->setFixedHeight(tokens::RibbonDividerHeight);
        m_layout->insertWidget(insertPos, sep, 0, Qt::AlignVCenter);
        insertPos++;
    }

    m_layout->insertWidget(insertPos, group);
    m_groups.append(group);
}

void RibbonTab::retranslateUi()
{
    // MainWindow re-creates the tab labels; subclasses may override.
}

} // namespace mdread
