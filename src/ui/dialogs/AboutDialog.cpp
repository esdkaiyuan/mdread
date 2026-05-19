#include "AboutDialog.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QApplication>

namespace mdread {

AboutDialog::AboutDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("About MDRead"));
    setFixedSize(380, 280);

    auto *layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(12);

    auto *icon = new QLabel(this);
    icon->setText("M");
    icon->setAlignment(Qt::AlignCenter);
    icon->setStyleSheet(
        "font-size: 48px; font-weight: bold; color: #2b579a; "
        "background: #e8eef7; border-radius: 16px; padding: 12px;");
    icon->setFixedSize(80, 80);
    layout->addWidget(icon, 0, Qt::AlignCenter);

    auto *name = new QLabel("MDRead", this);
    name->setAlignment(Qt::AlignCenter);
    name->setStyleSheet("font-size: 22px; font-weight: bold; color: #333;");
    layout->addWidget(name);

    auto *version = new QLabel(QString("v%1").arg(QApplication::applicationVersion()), this);
    version->setAlignment(Qt::AlignCenter);
    version->setStyleSheet("font-size: 14px; color: #666;");
    layout->addWidget(version);

    auto *desc = new QLabel(tr("A powerful, high-performance Markdown editor\nwith Office-like ribbon UI."), this);
    desc->setAlignment(Qt::AlignCenter);
    desc->setStyleSheet("color: #555; font-size: 13px;");
    layout->addWidget(desc);

    auto *qt = new QLabel(QString("Qt %1").arg(qVersion()), this);
    qt->setAlignment(Qt::AlignCenter);
    qt->setStyleSheet("color: #999; font-size: 11px;");
    layout->addWidget(qt);

    layout->addSpacing(8);

    auto *closeBtn = new QPushButton(tr("Close"), this);
    closeBtn->setFixedWidth(100);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    layout->addWidget(closeBtn, 0, Qt::AlignCenter);
}

} // namespace mdread
