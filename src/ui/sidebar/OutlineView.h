#pragma once

#include <QWidget>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QVector>
#include <QLabel>

class QStackedWidget;

namespace mdread {

/**
 * OutlineView - Document structure outline (TOC) panel.
 * Shows heading hierarchy extracted from the Markdown document.
 *
 * The outline follows the caret: the heading covering the current line stays
 * selected, so the panel reads as a "you are here" map instead of a static
 * list. Clicking a heading still navigates the editor and the preview.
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
    /// Highlight the heading that contains the given 1-based editor line.
    void setCurrentLine(int lineNumber);

    void retranslateUi();

signals:
    void headingClicked(int lineNumber, const QString &anchorId);

private slots:
    void onItemClicked(QTreeWidgetItem *item, int column);

private:
    void setupUi();
    QWidget *createEmptyState();
    void updateEmptyState();

    QVBoxLayout *m_layout;
    QTreeWidget *m_treeWidget;
    QLabel *m_titleLabel;
    QStackedWidget *m_stack = nullptr;
    QLabel *m_emptyTitle = nullptr;
    QLabel *m_emptyHint = nullptr;
};

} // namespace mdread
