#pragma once

#include <QWidget>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QMap>

class QToolButton;

namespace mdread {

class RibbonTab;
class QuickAccessToolbar;

/**
 * RibbonBar - The main Office-like ribbon bar.
 * Contains QuickAccessToolbar on top and a QTabWidget for ribbon pages.
 */
class RibbonBar : public QWidget
{
    Q_OBJECT

public:
    explicit RibbonBar(QWidget *parent = nullptr);

    /// Add a tab to the ribbon
    RibbonTab *addTab(const QString &label);
    void addTab(const QString &label, RibbonTab *tab);

    /// Access sub-components
    QuickAccessToolbar *quickAccessToolbar() const { return m_qat; }
    QTabWidget *tabWidget() const { return m_tabWidget; }

    /// Get a tab by name
    RibbonTab *tab(const QString &label) const;

    /// Minimize/expand the ribbon content area
    void setMinimized(bool minimized);
    bool isMinimized() const { return m_minimized; }

    void retranslateUi();

signals:
    void minimizedChanged(bool minimized);

protected:
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    void setupUi();

    QuickAccessToolbar *m_qat;
    QTabWidget *m_tabWidget;
    QVBoxLayout *m_mainLayout;
    QToolButton *m_btnCollapse = nullptr;
    QMap<QString, RibbonTab *> m_tabs;
    bool m_minimized = false;
    void updateCollapseToolTip();
};

} // namespace mdread
