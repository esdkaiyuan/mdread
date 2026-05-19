#include "RibbonBar.h"
#include "RibbonTab.h"
#include "QuickAccessToolbar.h"
#include <QMouseEvent>

namespace mdread {

RibbonBar::RibbonBar(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

void RibbonBar::setupUi()
{
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);

    // Quick Access Toolbar at top
    m_qat = new QuickAccessToolbar(this);
    m_qat->setStyleSheet(
        "QuickAccessToolbar { background-color: #2b579a; }"
        "QToolButton { color: white; border: none; border-radius: 2px; }"
        "QToolButton:hover { background-color: rgba(255,255,255,0.2); }");
    m_mainLayout->addWidget(m_qat);

    // Tab widget for ribbon pages
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setDocumentMode(false);
    m_tabWidget->setTabPosition(QTabWidget::North);
    m_tabWidget->setMinimumHeight(90);
    m_tabWidget->setMaximumHeight(110);

    m_tabWidget->setStyleSheet(R"(
        QTabWidget::pane {
            border: 1px solid #d0d0d0;
            background: #f5f6f7;
        }
        QTabBar::tab {
            padding: 6px 16px;
            margin-right: 2px;
            border: none;
            background: transparent;
            color: #444;
            font-weight: 500;
        }
        QTabBar::tab:selected {
            background: #f5f6f7;
            border-top: 3px solid #2b579a;
            color: #2b579a;
        }
        QTabBar::tab:hover:!selected {
            background: #e8e8e8;
        }
    )");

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
