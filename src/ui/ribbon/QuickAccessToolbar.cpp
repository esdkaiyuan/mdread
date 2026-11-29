#include "QuickAccessToolbar.h"
#include "ui/DesignTokens.h"
#include "ui/IconProvider.h"
#include "core/io/RecentFiles.h"
#include <QFrame>
#include <QMenu>
#include <QMouseEvent>

namespace mdread {

QuickAccessToolbar::QuickAccessToolbar(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

void QuickAccessToolbar::setupUi()
{
    setObjectName(QStringLiteral("quickAccessToolbar"));

    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(tokens::RibbonGroupMarginH, tokens::Space4,
                                 tokens::RibbonGroupMarginH, tokens::Space4);
    m_layout->setSpacing(tokens::Space2);

    m_btnNew = addNamedAction(QStringLiteral("new"), tr("New"));
    m_btnOpen = addNamedAction(QStringLiteral("open"), tr("Open"));
    m_btnSave = addNamedAction(QStringLiteral("save"), tr("Save"));

    addSeparator();

    m_btnUndo = addNamedAction(QStringLiteral("undo"), tr("Undo"));
    m_btnRedo = addNamedAction(QStringLiteral("redo"), tr("Redo"));

    m_layout->addStretch(1);

    // Connections
    connect(m_btnNew, &QToolButton::clicked, this, &QuickAccessToolbar::newFileClicked);
    connect(m_btnOpen, &QToolButton::clicked, this, &QuickAccessToolbar::openFileClicked);
    connect(m_btnSave, &QToolButton::clicked, this, &QuickAccessToolbar::saveClicked);
    connect(m_btnUndo, &QToolButton::clicked, this, &QuickAccessToolbar::undoClicked);
    connect(m_btnRedo, &QToolButton::clicked, this, &QuickAccessToolbar::redoClicked);

    // Open button splits into click + recent-files dropdown
    m_btnOpen->setPopupMode(QToolButton::MenuButtonPopup);
    m_recentMenu = new QMenu(this);
    m_btnOpen->setMenu(m_recentMenu);
    connect(m_recentMenu, &QMenu::aboutToShow, this, &QuickAccessToolbar::refreshRecentMenu);

    connect(&IconProvider::instance(), &IconProvider::iconsChanged,
            this, &QuickAccessToolbar::refreshIcons);

    setFixedHeight(tokens::RibbonQatHeight);
}

void QuickAccessToolbar::refreshRecentMenu()
{
    m_recentMenu->clear();
    const QStringList files = RecentFiles::instance().files();
    if (files.isEmpty()) {
        auto *empty = m_recentMenu->addAction(tr("No recent files"));
        empty->setEnabled(false);
        return;
    }
    for (const QString &f : files) {
        auto *act = m_recentMenu->addAction(f);
        connect(act, &QAction::triggered, this, [this, f]() { emit openRecentFile(f); });
    }
    m_recentMenu->addSeparator();
    auto *clear = m_recentMenu->addAction(tr("Clear List"));
    connect(clear, &QAction::triggered, this, []() { RecentFiles::instance().clear(); });
}

QToolButton *QuickAccessToolbar::addNamedAction(const QString &iconName,
                                                const QString &tooltip)
{
    auto *btn = addAction(IconProvider::instance().icon(iconName), tooltip);
    m_iconNames.insert(btn, iconName);
    return btn;
}

QToolButton *QuickAccessToolbar::addTrailingAction(const QString &iconName,
                                                   const QString &tooltip)
{
    auto *btn = addNamedAction(iconName, tooltip);
    // addNamedAction appended the button before the stretch; moving it behind
    // the stretch pins it to the right edge, where Office keeps the ribbon
    // collapse control.
    m_layout->removeWidget(btn);
    m_layout->addWidget(btn, 0, Qt::AlignVCenter);
    return btn;
}

void QuickAccessToolbar::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        emit ribbonToggleRequested();
    QWidget::mouseDoubleClickEvent(event);
}

void QuickAccessToolbar::refreshIcons()
{
    for (auto it = m_iconNames.constBegin(); it != m_iconNames.constEnd(); ++it)
        it.key()->setIcon(IconProvider::instance().icon(it.value()));
}

QToolButton *QuickAccessToolbar::addAction(const QIcon &icon, const QString &tooltip)
{
    auto *btn = new QToolButton(this);
    btn->setObjectName(QStringLiteral("qatButton"));
    btn->setIcon(icon);
    btn->setToolTip(tooltip);
    btn->setAutoRaise(true);
    btn->setFocusPolicy(Qt::NoFocus);
    btn->setIconSize(QSize(tokens::IconSmall, tokens::IconSmall));
    btn->setFixedSize(tokens::RibbonQatButton, tokens::RibbonQatButton);
    btn->setCursor(Qt::PointingHandCursor);
    m_layout->addWidget(btn);
    m_buttons.append(btn);
    return btn;
}

void QuickAccessToolbar::addSeparator()
{
    // Explicit spacers rather than margins on a 1px widget: a fixed-width
    // frame with contents margins gets squeezed by the layout.
    m_layout->addSpacing(tokens::Space4);
    auto *sep = new QFrame(this);
    sep->setObjectName(QStringLiteral("qatSeparator"));
    // Hairline is drawn entirely by the theme QSS (background colour).
    sep->setFrameShape(QFrame::NoFrame);
    sep->setFixedWidth(tokens::RibbonDividerWidth);
    sep->setFixedHeight(tokens::RibbonGroupCaption);
    m_layout->addWidget(sep);
    m_layout->addSpacing(tokens::Space4);
}

void QuickAccessToolbar::retranslateUi()
{
    m_btnNew->setToolTip(tr("New"));
    m_btnOpen->setToolTip(tr("Open"));
    m_btnSave->setToolTip(tr("Save"));
    m_btnUndo->setToolTip(tr("Undo"));
    m_btnRedo->setToolTip(tr("Redo"));
}

} // namespace mdread
