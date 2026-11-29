#include "OutlineView.h"
#include "ui/DesignTokens.h"
#include <QLabel>
#include <QHeaderView>
#include <QHBoxLayout>

namespace mdread {

OutlineView::OutlineView(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

void OutlineView::setupUi()
{
    setObjectName(QStringLiteral("sidePanel"));
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);

    // Shared panel anatomy: a 28px header band, then the content.
    auto *header = new QWidget(this);
    header->setObjectName(QStringLiteral("panelHeader"));
    header->setFixedHeight(tokens::PanelHeaderHeight);
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(tokens::Space8, 0, tokens::Space4, 0);
    headerLayout->setSpacing(tokens::Space4);
    m_titleLabel = new QLabel(tr("Outline"), header);
    m_titleLabel->setObjectName(QStringLiteral("panelTitle"));
    headerLayout->addWidget(m_titleLabel);
    headerLayout->addStretch(1);
    m_layout->addWidget(header);

    m_treeWidget = new QTreeWidget(this);
    m_treeWidget->setObjectName(QStringLiteral("outlineTree"));
    m_treeWidget->setHeaderHidden(true);
    m_treeWidget->setIndentation(tokens::TreeIndent);
    m_treeWidget->setAnimated(true);
    m_treeWidget->setRootIsDecorated(true);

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
