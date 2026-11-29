#include "OutlineView.h"
#include "ui/DesignTokens.h"
#include <QLabel>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QTreeWidgetItemIterator>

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

    m_stack = new QStackedWidget(this);
    m_stack->addWidget(m_treeWidget);     // index 0
    m_stack->addWidget(createEmptyState()); // index 1
    m_layout->addWidget(m_stack, 1);

    connect(m_treeWidget, &QTreeWidget::itemClicked,
            this, &OutlineView::onItemClicked);

    updateEmptyState();
}

QWidget *OutlineView::createEmptyState()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(tokens::Space20, tokens::Space20,
                               tokens::Space20, tokens::Space20);
    layout->setSpacing(tokens::Space8);
    layout->addStretch(1);

    m_emptyTitle = new QLabel(tr("No headings yet"), page);
    m_emptyTitle->setObjectName(QStringLiteral("emptyStateTitle"));
    m_emptyTitle->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_emptyTitle);

    m_emptyHint = new QLabel(tr("Start a line with # to build the outline."), page);
    m_emptyHint->setObjectName(QStringLiteral("emptyStateHint"));
    m_emptyHint->setAlignment(Qt::AlignCenter);
    m_emptyHint->setWordWrap(true);
    layout->addWidget(m_emptyHint);

    layout->addStretch(1);
    return page;
}

void OutlineView::updateEmptyState()
{
    if (!m_stack)
        return;
    m_stack->setCurrentIndex(m_treeWidget->topLevelItemCount() == 0 ? 1 : 0);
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
        item->setToolTip(0, h.text);

        if (stack.isEmpty()) {
            m_treeWidget->addTopLevelItem(item);
        } else {
            stack.last()->addChild(item);
        }

        stack.append(item);
    }

    m_treeWidget->expandAll();
    updateEmptyState();
}

void OutlineView::clear()
{
    m_treeWidget->clear();
    updateEmptyState();
}

void OutlineView::setCurrentLine(int lineNumber)
{
    if (lineNumber <= 0 || m_treeWidget->topLevelItemCount() == 0)
        return;

    // Deepest heading at or above the caret wins; siblings later in the
    // document are ignored, which is what "current section" means.
    QTreeWidgetItem *best = nullptr;
    int bestLine = -1;
    QTreeWidgetItemIterator it(m_treeWidget);
    for (; *it; ++it) {
        const int line = (*it)->data(0, Qt::UserRole).toInt();
        if (line <= lineNumber && line >= bestLine) {
            bestLine = line;
            best = *it;
        }
    }
    if (!best)
        return;
    if (m_treeWidget->currentItem() == best)
        return;
    m_treeWidget->setCurrentItem(best);
    m_treeWidget->scrollToItem(best, QAbstractItemView::EnsureVisible);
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
    if (m_emptyTitle) m_emptyTitle->setText(tr("No headings yet"));
    if (m_emptyHint) m_emptyHint->setText(tr("Start a line with # to build the outline."));
}

} // namespace mdread
