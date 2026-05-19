#include "OutlineView.h"
#include <QLabel>
#include <QHeaderView>

namespace mdread {

OutlineView::OutlineView(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

void OutlineView::setupUi()
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);

    m_titleLabel = new QLabel(tr("Outline"), this);
    m_titleLabel->setStyleSheet(
        "QLabel { font-weight: bold; font-size: 12px; color: #555; "
        "padding: 6px 8px; background: #f0f0f0; }");
    m_layout->addWidget(m_titleLabel);

    m_treeWidget = new QTreeWidget(this);
    m_treeWidget->setHeaderHidden(true);
    m_treeWidget->setIndentation(16);
    m_treeWidget->setAnimated(true);
    m_treeWidget->setRootIsDecorated(true);
    m_treeWidget->setStyleSheet(R"(
        QTreeWidget {
            border: none;
            background: #fafafa;
            font-size: 13px;
        }
        QTreeWidget::item {
            padding: 3px 4px;
        }
        QTreeWidget::item:selected {
            background: #d0e0f0;
            color: #333;
        }
        QTreeWidget::item:hover:!selected {
            background: #e8ecef;
        }
    )");

    m_layout->addWidget(m_treeWidget, 1);

    connect(m_treeWidget, &QTreeWidget::itemClicked,
            this, &OutlineView::onItemClicked);
}

void OutlineView::updateOutline(const QVector<HeadingInfo> &headings)
{
    m_treeWidget->clear();

    QVector<QTreeWidgetItem *> stack;

    for (const auto &h : headings) {
        auto *item = new QTreeWidgetItem();
        item->setText(0, h.text);
        item->setData(0, Qt::UserRole, h.lineNumber);
        item->setData(0, Qt::UserRole + 1, h.anchorId);

        // Indent based on heading level
        // Find parent: last item with level < current
        while (!stack.isEmpty() && stack.last()->data(0, Qt::UserRole + 2).toInt() >= h.level) {
            stack.removeLast();
        }

        item->setData(0, Qt::UserRole + 2, h.level);

        if (stack.isEmpty()) {
            m_treeWidget->addTopLevelItem(item);
        } else {
            stack.last()->addChild(item);
        }

        stack.append(item);
    }

    m_treeWidget->expandAll();
}

void OutlineView::clear()
{
    m_treeWidget->clear();
}

void OutlineView::onItemClicked(QTreeWidgetItem *item, int column)
{
    Q_UNUSED(column);
    int line = item->data(0, Qt::UserRole).toInt();
    QString anchor = item->data(0, Qt::UserRole + 1).toString();
    emit headingClicked(line, anchor);
}

void OutlineView::retranslateUi()
{
    m_titleLabel->setText(tr("Outline"));
}

} // namespace mdread
