#pragma once

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QList>

namespace mdread {

class RibbonButton;

/**
 * RibbonGroup - A labeled group of buttons within a ribbon tab.
 * Small buttons are stacked three-per-column (classic Office ribbon);
 * large buttons occupy their own column. The group caption sits at the bottom.
 */
class RibbonGroup : public QWidget
{
    Q_OBJECT

public:
    explicit RibbonGroup(const QString &title, QWidget *parent = nullptr);

    void addButton(RibbonButton *button);
    void addWidget(QWidget *widget);
    void addSeparator();

    void setTitle(const QString &title);
    QString title() const;

    QList<RibbonButton *> buttons() const { return m_buttons; }

private:
    void setupUi();
    void newColumn();

    QLabel *m_titleLabel;
    QHBoxLayout *m_contentLayout;
    QVBoxLayout *m_mainLayout;
    QVBoxLayout *m_currentColumn = nullptr;
    int m_smallCount = 0;
    QList<RibbonButton *> m_buttons;
};

} // namespace mdread
