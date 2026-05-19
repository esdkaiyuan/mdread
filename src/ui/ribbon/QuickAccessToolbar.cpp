#include "QuickAccessToolbar.h"
#include <QFrame>
#include <QStyle>
#include <QApplication>

namespace mdread {

QuickAccessToolbar::QuickAccessToolbar(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

void QuickAccessToolbar::setupUi()
{
    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(8, 2, 8, 2);
    m_layout->setSpacing(2);

    auto style = QApplication::style();

    m_btnNew = addAction(style->standardIcon(QStyle::SP_FileIcon), tr("New"));
    m_btnOpen = addAction(style->standardIcon(QStyle::SP_DialogOpenButton), tr("Open"));
    m_btnSave = addAction(style->standardIcon(QStyle::SP_DialogSaveButton), tr("Save"));

    addSeparator();

    m_btnUndo = addAction(style->standardIcon(QStyle::SP_ArrowBack), tr("Undo"));
    m_btnRedo = addAction(style->standardIcon(QStyle::SP_ArrowForward), tr("Redo"));

    m_layout->addStretch(1);

    // Connections
    connect(m_btnNew, &QToolButton::clicked, this, &QuickAccessToolbar::newFileClicked);
    connect(m_btnOpen, &QToolButton::clicked, this, &QuickAccessToolbar::openFileClicked);
    connect(m_btnSave, &QToolButton::clicked, this, &QuickAccessToolbar::saveClicked);
    connect(m_btnUndo, &QToolButton::clicked, this, &QuickAccessToolbar::undoClicked);
    connect(m_btnRedo, &QToolButton::clicked, this, &QuickAccessToolbar::redoClicked);

    setFixedHeight(30);
}

QToolButton *QuickAccessToolbar::addAction(const QIcon &icon, const QString &tooltip)
{
    auto *btn = new QToolButton(this);
    btn->setIcon(icon);
    btn->setToolTip(tooltip);
    btn->setAutoRaise(true);
    btn->setIconSize(QSize(16, 16));
    btn->setFixedSize(24, 24);
    btn->setCursor(Qt::PointingHandCursor);
    m_layout->addWidget(btn);
    m_buttons.append(btn);
    return btn;
}

void QuickAccessToolbar::addSeparator()
{
    auto *sep = new QFrame(this);
    sep->setFrameShape(QFrame::VLine);
    sep->setFrameShadow(QFrame::Sunken);
    sep->setFixedWidth(1);
    sep->setFixedHeight(18);
    m_layout->addWidget(sep);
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
