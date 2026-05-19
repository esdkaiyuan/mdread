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
 * Each group has a title at the bottom and contains buttons.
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

    QLabel *m_titleLabel;
    QHBoxLayout *m_contentLayout;
    QVBoxLayout *m_mainLayout;
    QList<RibbonButton *> m_buttons;
};

} // namespace mdread
