#include "RibbonTab.h"
#include "RibbonGroup.h"
#include <QFrame>

namespace mdread {

RibbonTab::RibbonTab(const QString &name, QWidget *parent)
    : QWidget(parent), m_name(name)
{
    setupUi();
}

void RibbonTab::setupUi()
{
    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(4, 2, 4, 2);
    m_layout->setSpacing(2);
    m_layout->setAlignment(Qt::AlignLeft);

    // Stretch at the end to push groups to left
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
    // Insert before the stretch
    int insertPos = m_layout->count() - 1;
    if (insertPos < 0) insertPos = 0;

    // Add separator between groups
    if (!m_groups.isEmpty()) {
        auto *sep = new QFrame(this);
        sep->setFrameShape(QFrame::VLine);
        sep->setFrameShadow(QFrame::Sunken);
        sep->setStyleSheet("QFrame { color: #d0d0d0; }");
        m_layout->insertWidget(insertPos, sep);
        insertPos++;
    }

    m_layout->insertWidget(insertPos, group);
    m_groups.append(group);
}

void RibbonTab::retranslateUi()
{
    // Subclasses or MainWindow will handle specific retranslation
}

} // namespace mdread
