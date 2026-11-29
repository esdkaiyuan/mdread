#pragma once

#include <QWidget>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QVector>
#include <QLabel>

namespace mdread {

/**
 * OutlineView - Document structure outline (TOC) panel.
 * Shows heading hierarchy extracted from the Markdown document.
 */
class OutlineView : public QWidget
{
    Q_OBJECT

public:
    struct HeadingInfo {
        int level;       // 1-6
        QString text;
        int lineNumber;
        QString anchorId;
    };

    explicit OutlineView(QWidget *parent = nullptr);

    void updateOutline(const QVector<HeadingInfo> &headings);
    void clear();

    void retranslateUi();

signals:
    void headingClicked(int lineNumber, const QString &anchorId);

private slots:
    void onItemClicked(QTreeWidgetItem *item, int column);

private:
    void setupUi();

    QVBoxLayout *m_layout;
    QTreeWidget *m_treeWidget;
    QLabel *m_titleLabel;
};

} // namespace mdread
