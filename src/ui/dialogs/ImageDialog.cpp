#include "ImageDialog.h"
#include "DialogKit.h"

#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QPushButton>

namespace mdread {

ImageDialog::ImageDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("Insert Image"));
    setMinimumWidth(tokens::DialogMinWidth);

    auto *outer = ui::dialogLayout(this);
    auto *form = ui::formLayout();

    auto *pathRow = new QHBoxLayout();
    pathRow->setContentsMargins(0, 0, 0, 0);
    pathRow->setSpacing(tokens::Space8);
    m_pathEdit = new QLineEdit();
    m_pathEdit->setPlaceholderText(tr("Image file path..."));
    auto *browseBtn = new QPushButton(tr("Browse..."));
    browseBtn->setMinimumHeight(tokens::ControlHeightDefault);
    pathRow->addWidget(m_pathEdit, 1);
    pathRow->addWidget(browseBtn);
    form->addRow(tr("Image:"), pathRow);

    m_altEdit = new QLineEdit();
    m_altEdit->setPlaceholderText(tr("Alternative text"));
    form->addRow(tr("Alt Text:"), m_altEdit);

    outer->addLayout(form);

    auto *btns = ui::dialogButtons(this,
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    ui::connectDialogButtons(this, btns);
    outer->addWidget(btns, 0, Qt::AlignRight);

    // Explicit keyboard path: path field -> alt field -> Browse -> OK.
    setTabOrder(m_pathEdit, m_altEdit);
    setTabOrder(m_altEdit, browseBtn);

    connect(browseBtn, &QPushButton::clicked, this, [this]() {
        QString path = QFileDialog::getOpenFileName(this, tr("Select Image"), {},
            tr("Images (*.png *.jpg *.jpeg *.gif *.bmp *.svg *.webp)"));
        if (!path.isEmpty()) m_pathEdit->setText(path);
    });
}

QString ImageDialog::imagePath() const { return m_pathEdit->text(); }
QString ImageDialog::altText() const { return m_altEdit->text(); }

} // namespace mdread
