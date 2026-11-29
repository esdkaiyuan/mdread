#include "AboutDialog.h"
#include "DialogKit.h"
#include "ui/IconProvider.h"

#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QSize>

namespace mdread {

AboutDialog::AboutDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("About MDRead"));
    // A fixed size keeps the logotype block optically centred; the numbers are
    // tokens so the About card matches the rest of the dialog family.
    setFixedSize(tokens::DialogAboutWidth, tokens::DialogAboutHeight);

    auto *layout = ui::dialogLayout(this);
    layout->setAlignment(Qt::AlignHCenter);
    layout->setSpacing(tokens::Space4);

    const int logo = tokens::Space32 * 2; // 64px
    auto *icon = new QLabel(this);
    icon->setObjectName(QStringLiteral("aboutLogo"));
    icon->setAlignment(Qt::AlignCenter);
    icon->setFixedSize(logo, logo);
    icon->setPixmap(IconProvider::instance().icon(QStringLiteral("mdread"))
                        .pixmap(QSize(logo, logo)));
    layout->addStretch(1);
    layout->addWidget(icon, 0, Qt::AlignCenter);

    layout->addSpacing(tokens::Space4);

    auto *name = new QLabel("MDRead", this);
    name->setObjectName(QStringLiteral("aboutTitle"));
    name->setAlignment(Qt::AlignCenter);
    layout->addWidget(name);

    auto *version = new QLabel(QString("v%1").arg(QApplication::applicationVersion()), this);
    version->setObjectName(QStringLiteral("aboutVersion"));
    version->setAlignment(Qt::AlignCenter);
    layout->addWidget(version);

    layout->addSpacing(tokens::Space8);

    auto *desc = new QLabel(tr("A powerful, high-performance Markdown editor\nwith Office-like ribbon UI."), this);
    desc->setObjectName(QStringLiteral("aboutDescription"));
    desc->setAlignment(Qt::AlignCenter);
    desc->setWordWrap(true);
    layout->addWidget(desc);

    auto *qt = new QLabel(QString("Qt %1").arg(qVersion()), this);
    qt->setObjectName(QStringLiteral("aboutFootnote"));
    qt->setAlignment(Qt::AlignCenter);
    layout->addWidget(qt);

    layout->addStretch(1);

    auto *closeBtn = new QPushButton(tr("Close"), this);
    closeBtn->setObjectName(QStringLiteral("primaryButton"));
    closeBtn->setMinimumSize(tokens::DialogButtonMinWidth, tokens::DialogButtonHeight);
    closeBtn->setDefault(true);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    layout->addWidget(closeBtn, 0, Qt::AlignCenter);
}

} // namespace mdread
