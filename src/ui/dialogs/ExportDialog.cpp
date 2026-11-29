#include "ExportDialog.h"
#include "DialogKit.h"
#include "app/AppConfig.h"
#include "ui/preview/PreviewTheme.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QFileDialog>
#include <QLabel>

namespace mdread {

ExportDialog::ExportDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("Export Document"));
    setMinimumWidth(tokens::DialogMinWidth);

    auto *outer = ui::dialogLayout(this);
    auto *layout = ui::formLayout();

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
    pathLayout->setContentsMargins(0, 0, 0, 0);
    pathLayout->setSpacing(tokens::Space8);
    m_pathEdit = new QLineEdit();
    m_pathEdit->setPlaceholderText(tr("Output file path..."));
    auto *browseBtn = new QPushButton(tr("Browse..."));
    browseBtn->setMinimumHeight(tokens::ControlHeightDefault);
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

    outer->addLayout(layout);
    // A note is prose, not a field: let it span both columns.
    outer->addWidget(note);

    auto *btns = ui::dialogButtons(this,
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    outer->addWidget(btns, 0, Qt::AlignRight);
    if (auto *ok = btns->button(QDialogButtonBox::Ok))
        ok->setDefault(true);

    // Reading order matches the visual order of the fields.
    setTabOrder(m_formatCombo, m_themeCombo);
    setTabOrder(m_themeCombo, m_pathEdit);
    setTabOrder(m_pathEdit, browseBtn);
    setTabOrder(browseBtn, m_pageSizeCombo);
    setTabOrder(m_pageSizeCombo, m_marginSpin);
    setTabOrder(m_marginSpin, m_tocCheck);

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
        // Re-fetch the singleton inside the lambda: capturing the constructor's
        // local reference would outlive its scope.
        auto &cfg = AppConfig::instance();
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
