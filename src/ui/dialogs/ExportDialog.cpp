#include "ExportDialog.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QFileDialog>

namespace mdread {

ExportDialog::ExportDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("Export Document"));
    setMinimumWidth(420);

    auto *layout = new QFormLayout(this);

    m_formatCombo = new QComboBox();
    m_formatCombo->addItem("PDF", "pdf");
    m_formatCombo->addItem("HTML", "html");
    m_formatCombo->addItem("DOCX (Pandoc)", "docx");
    layout->addRow(tr("Format:"), m_formatCombo);

    auto *pathLayout = new QHBoxLayout();
    m_pathEdit = new QLineEdit();
    m_pathEdit->setPlaceholderText(tr("Output file path..."));
    auto *browseBtn = new QPushButton(tr("Browse..."));
    pathLayout->addWidget(m_pathEdit, 1);
    pathLayout->addWidget(browseBtn);
    layout->addRow(tr("Output:"), pathLayout);

    m_pageSizeCombo = new QComboBox();
    m_pageSizeCombo->addItems({"A4", "Letter", "A3", "Legal"});
    layout->addRow(tr("Page Size:"), m_pageSizeCombo);

    m_marginSpin = new QSpinBox();
    m_marginSpin->setRange(0, 50);
    m_marginSpin->setValue(15);
    m_marginSpin->setSuffix(" mm");
    layout->addRow(tr("Margin:"), m_marginSpin);

    m_tocCheck = new QCheckBox(tr("Include Table of Contents"));
    layout->addRow(m_tocCheck);

    auto *btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout->addRow(btns);

    connect(browseBtn, &QPushButton::clicked, this, [this]() {
        QString filter;
        QString fmt = m_formatCombo->currentData().toString();
        if (fmt == "pdf") filter = "PDF Files (*.pdf)";
        else if (fmt == "html") filter = "HTML Files (*.html)";
        else filter = "Word Files (*.docx)";
        QString path = QFileDialog::getSaveFileName(this, tr("Export As"), {}, filter);
        if (!path.isEmpty()) m_pathEdit->setText(path);
    });

    connect(btns, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

QString ExportDialog::format() const { return m_formatCombo->currentData().toString(); }
QString ExportDialog::outputPath() const { return m_pathEdit->text(); }
QString ExportDialog::pageSize() const { return m_pageSizeCombo->currentText(); }
bool ExportDialog::includeToc() const { return m_tocCheck->isChecked(); }
int ExportDialog::marginMm() const { return m_marginSpin->value(); }

} // namespace mdread
