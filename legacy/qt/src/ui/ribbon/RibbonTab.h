#pragma once

#include <QWidget>
#include <QHBoxLayout>
#include <QList>
#include <QString>

namespace mdread {

class RibbonGroup;

/**
 * RibbonTab - A single tab page in the ribbon bar.
 * Contains multiple RibbonGroups arranged horizontally.
 */
class RibbonTab : public QWidget
{
    Q_OBJECT

public:
    explicit RibbonTab(const QString &name, QWidget *parent = nullptr);

    RibbonGroup *addGroup(const QString &title);
    void addGroup(RibbonGroup *group);

    QList<RibbonGroup *> groups() const { return m_groups; }
    QString name() const { return m_name; }

    void retranslateUi();

private:
    void setupUi();

    QString m_name;
    QHBoxLayout *m_layout;
    QList<RibbonGroup *> m_groups;
};

} // namespace mdread
