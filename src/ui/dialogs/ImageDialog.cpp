#include "ImageDialog.h"
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QFileDialog>

namespace mdread {

ImageDialog::ImageDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("Insert Image"));
    setMinimumWidth(400);

    auto *layout = new QFormLayout(this);
    layout->setContentsMargins(20, 18, 20, 16);
    layout->setHorizontalSpacing(14);
    layout->setVerticalSpacing(10);
    layout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    auto *pathRow = new QHBoxLayout();
    m_pathEdit = new QLineEdit();
    m_pathEdit->setPlaceholderText(tr("Image file path..."));
    auto *browseBtn = new QPushButton(tr("Browse..."));
    pathRow->addWidget(m_pathEdit, 1);
    pathRow->addWidget(browseBtn);
    layout->addRow(tr("Image:"), pathRow);

    m_altEdit = new QLineEdit();
    m_altEdit->setPlaceholderText(tr("Alternative text"));
    layout->addRow(tr("Alt Text:"), m_altEdit);

    auto *btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addRow(btns);

    connect(browseBtn, &QPushButton::clicked, this, [this]() {
        QString path = QFileDialog::getOpenFileName(this, tr("Select Image"), {},
            tr("Images (*.png *.jpg *.jpeg *.gif *.bmp *.svg *.webp)"));
        if (!path.isEmpty()) m_pathEdit->setText(path);
    });
}

QString ImageDialog::imagePath() const { return m_pathEdit->text(); }
QString ImageDialog::altText() const { return m_altEdit->text(); }

} // namespace mdread
