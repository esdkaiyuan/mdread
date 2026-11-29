#include "RibbonBar.h"
#include "RibbonTab.h"
#include "QuickAccessToolbar.h"
#include "ui/DesignTokens.h"
#include <QTabBar>
#include <QFrame>
#include <QMouseEvent>

namespace mdread {

RibbonBar::RibbonBar(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

void RibbonBar::setupUi()
{
    setObjectName(QStringLiteral("ribbonBar"));

    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);

    // Title strip / quick access toolbar
    m_qat = new QuickAccessToolbar(this);
    m_mainLayout->addWidget(m_qat);

    // Thin brand rule separating the title strip from the command area
    auto *accent = new QFrame(this);
    accent->setObjectName(QStringLiteral("ribbonAccentLine"));
    accent->setFrameShape(QFrame::NoFrame);
    accent->setFixedHeight(tokens::RibbonAccentLine);
    m_mainLayout->addWidget(accent);

    // Ribbon pages. All colours live in light.qss / dark.qss so a theme
    // switch restyles the whole chrome without re-creating widgets.
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setObjectName(QStringLiteral("ribbonTabWidget"));
    // Resolve the internal tab bar by object lookup (portable across Qt versions).
    if (auto *bar = m_tabWidget->findChild<QTabBar *>())
        bar->setObjectName(QStringLiteral("ribbonTabBar"));
    m_tabWidget->setDocumentMode(false);
    m_tabWidget->setTabPosition(QTabWidget::North);
    // Deterministic ribbon height: a 30px tab strip above a 100px command
    // pane (72px command height + 16px caption + padding). A minimum rather
    // than a fixed height, so a theme with a taller tab strip can never clip
    // the command area.
    m_tabWidget->setMinimumHeight(tokens::RibbonTabBarHeight + tokens::RibbonPaneHeight);

    m_mainLayout->addWidget(m_tabWidget);
}

RibbonTab *RibbonBar::addTab(const QString &label)
{
    auto *tab = new RibbonTab(label, this);
    addTab(label, tab);
    return tab;
}

void RibbonBar::addTab(const QString &label, RibbonTab *tab)
{
    m_tabWidget->addTab(tab, label);
    m_tabs.insert(label, tab);
}

RibbonTab *RibbonBar::tab(const QString &label) const
{
    return m_tabs.value(label, nullptr);
}

void RibbonBar::setMinimized(bool minimized)
{
    if (m_minimized == minimized)
        return;

    m_minimized = minimized;
    m_tabWidget->setVisible(!minimized);
    emit minimizedChanged(minimized);
}

void RibbonBar::mouseDoubleClickEvent(QMouseEvent *event)
{
    // Double-click on tab bar to toggle minimize
    setMinimized(!m_minimized);
    QWidget::mouseDoubleClickEvent(event);
}

void RibbonBar::retranslateUi()
{
    m_qat->retranslateUi();
    for (auto it = m_tabs.begin(); it != m_tabs.end(); ++it) {
        it.value()->retranslateUi();
    }
}

} // namespace mdread
