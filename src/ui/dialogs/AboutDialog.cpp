#include "AboutDialog.h"
#include "ui/IconProvider.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QApplication>

namespace mdread {

AboutDialog::AboutDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("About MDRead"));
    setFixedSize(400, 300);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(10);

    auto *icon = new QLabel(this);
    icon->setObjectName(QStringLiteral("aboutLogo"));
    icon->setAlignment(Qt::AlignCenter);
    icon->setFixedSize(72, 72);
    icon->setPixmap(IconProvider::instance().icon(QStringLiteral("mdread"))
                        .pixmap(QSize(64, 64)));
    layout->addWidget(icon, 0, Qt::AlignCenter);

    auto *name = new QLabel("MDRead", this);
    name->setObjectName(QStringLiteral("aboutTitle"));
    name->setAlignment(Qt::AlignCenter);
    layout->addWidget(name);

    auto *version = new QLabel(QString("v%1").arg(QApplication::applicationVersion()), this);
    version->setObjectName(QStringLiteral("aboutVersion"));
    version->setAlignment(Qt::AlignCenter);
    layout->addWidget(version);

    auto *desc = new QLabel(tr("A powerful, high-performance Markdown editor\nwith Office-like ribbon UI."), this);
    desc->setObjectName(QStringLiteral("aboutDescription"));
    desc->setAlignment(Qt::AlignCenter);
    layout->addWidget(desc);

    auto *qt = new QLabel(QString("Qt %1").arg(qVersion()), this);
    qt->setObjectName(QStringLiteral("aboutFootnote"));
    qt->setAlignment(Qt::AlignCenter);
    layout->addWidget(qt);

    layout->addSpacing(10);

    auto *closeBtn = new QPushButton(tr("Close"), this);
    closeBtn->setObjectName(QStringLiteral("primaryButton"));
    closeBtn->setFixedWidth(110);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    layout->addWidget(closeBtn, 0, Qt::AlignCenter);
}

} // namespace mdread
