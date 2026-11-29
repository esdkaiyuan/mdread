#include "ExportDialog.h"
#include "app/AppConfig.h"
#include "ui/preview/PreviewTheme.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QFileDialog>
#include <QLabel>

namespace mdread {

ExportDialog::ExportDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("Export Document"));
    setMinimumWidth(460);

    auto *layout = new QFormLayout(this);
    layout->setContentsMargins(20, 18, 20, 16);
    layout->setHorizontalSpacing(14);
    layout->setVerticalSpacing(10);
    layout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    m_formatCombo = new QComboBox();
    m_formatCombo->addItem("PDF", "pdf");
    m_formatCombo->addItem("HTML", "html");
    m_formatCombo->addItem("DOCX (Pandoc)", "docx");
    m_formatCombo->addItem("PNG", "png");
    layout->addRow(tr("Format:"), m_formatCombo);

    m_themeCombo = new QComboBox();
    for (const auto &t : PreviewTheme::instance().availableThemes())
        m_themeCombo->addItem(t.name, t.id);
    layout->addRow(tr("Theme:"), m_themeCombo);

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

    auto *note = new QLabel(
        tr("Note: DOCX export requires Pandoc; math/Mermaid rendering requires an internet connection."));
    note->setObjectName(QStringLiteral("hintLabel"));
    note->setWordWrap(true);
    layout->addRow(note);

    auto *btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout->addRow(btns);

    // Restore last export settings
    auto &cfg = AppConfig::instance();
    QString lastFmt = cfg.lastExportFormat();
    if (!lastFmt.isEmpty()) {
        int idx = m_formatCombo->findData(lastFmt);
        if (idx >= 0) m_formatCombo->setCurrentIndex(idx);
    }

    connect(m_formatCombo, &QComboBox::currentIndexChanged, this, [this](int) {
        // Suggest a matching file extension when path is empty or stale
        QString fmt = m_formatCombo->currentData().toString();
        QString p = m_pathEdit->text();
        static const char *exts[] = {".pdf", ".html", ".docx", ".png"};
        int i = m_formatCombo->findData(fmt);
        if (i >= 0 && !p.isEmpty() && !p.endsWith(exts[i], Qt::CaseInsensitive))
            m_pathEdit->setText(p.left(p.lastIndexOf('.')) + exts[i]);
    });

    connect(browseBtn, &QPushButton::clicked, this, [this]() {
        QString fmt = m_formatCombo->currentData().toString();
        QString filter;
        if (fmt == "pdf") filter = "PDF Files (*.pdf)";
        else if (fmt == "html") filter = "HTML Files (*.html)";
        else if (fmt == "png") filter = "PNG Images (*.png)";
        else filter = "Word Files (*.docx)";
        QString path = QFileDialog::getSaveFileName(this, tr("Export As"),
                                                    cfg.lastExportDir(), filter);
        if (!path.isEmpty()) {
            m_pathEdit->setText(path);
            cfg.setLastExportDir(QFileInfo(path).absolutePath());
        }
    });

    connect(btns, &QDialogButtonBox::accepted, this, [this]() {
        if (m_pathEdit->text().trimmed().isEmpty())
            return; // keep dialog open
        AppConfig::instance().setLastExportFormat(m_formatCombo->currentData().toString());
        accept();
    });
    connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

QString ExportDialog::format() const { return m_formatCombo->currentData().toString(); }
QString ExportDialog::outputPath() const { return m_pathEdit->text().trimmed(); }
QString ExportDialog::pageSize() const { return m_pageSizeCombo->currentText(); }
QString ExportDialog::themeId() const { return m_themeCombo->currentData().toString(); }
bool ExportDialog::includeToc() const { return m_tocCheck->isChecked(); }
int ExportDialog::marginMm() const { return m_marginSpin->value(); }

} // namespace mdread
