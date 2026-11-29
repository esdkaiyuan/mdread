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
#include <QFileInfo>
#include <QDir>
#include <QLabel>

namespace mdread {

namespace {

QString extensionFor(const QString &formatId)
{
    if (formatId == QLatin1String("html")) return QStringLiteral(".html");
    if (formatId == QLatin1String("docx")) return QStringLiteral(".docx");
    if (formatId == QLatin1String("png"))  return QStringLiteral(".png");
    return QStringLiteral(".pdf");
}

bool isExportSuffix(const QString &suffix)
{
    const QString s = suffix.toLower();
    return s == QLatin1String("pdf") || s == QLatin1String("html")
        || s == QLatin1String("htm") || s == QLatin1String("docx")
        || s == QLatin1String("png");
}

} // namespace

ExportDialog::ExportDialog(QWidget *parent, const QString &documentPath)
    : QDialog(parent), m_documentPath(documentPath)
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

    // Inline validation line: previously an empty path made OK look broken
    // because the dialog simply refused to close.
    m_hintLabel = new QLabel();
    m_hintLabel->setObjectName(QStringLiteral("errorLabel"));
    m_hintLabel->setWordWrap(true);
    m_hintLabel->setVisible(false);

    outer->addLayout(layout);
    // A note is prose, not a field: let it span both columns.
    outer->addWidget(note);
    outer->addWidget(m_hintLabel);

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
    const QString lastFmt = cfg.lastExportFormat();
    if (!lastFmt.isEmpty()) {
        int idx = m_formatCombo->findData(lastFmt);
        if (idx >= 0) m_formatCombo->setCurrentIndex(idx);
    }
    // A concrete suggestion instead of an empty field: the export button used
    // to do nothing until the user guessed where to write.
    updateSuggestedPath(false);

    connect(m_formatCombo, &QComboBox::currentIndexChanged, this, [this](int) {
        updateSuggestedPath(true);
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
                                                    m_pathEdit->text().isEmpty()
                                                        ? cfg.lastExportDir()
                                                        : QFileInfo(m_pathEdit->text()).absolutePath(),
                                                    filter);
        if (!path.isEmpty()) {
            m_pathEdit->setText(path);
            cfg.setLastExportDir(QFileInfo(path).absolutePath());
            showHint(QString());
        }
    });

    connect(m_pathEdit, &QLineEdit::textChanged, this, [this](const QString &) {
        showHint(QString());
    });

    connect(btns, &QDialogButtonBox::accepted, this, [this]() {
        if (m_pathEdit->text().trimmed().isEmpty()) {
            showHint(tr("Choose an output file before exporting."));
            m_pathEdit->setFocus();
            return; // keep the dialog open, but say why
        }
        AppConfig::instance().setLastExportFormat(m_formatCombo->currentData().toString());
        accept();
    });
    connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

QString ExportDialog::suggestedPath(const QString &formatId) const
{
    auto &cfg = AppConfig::instance();
    const QString dir = m_documentPath.isEmpty()
                            ? cfg.lastExportDir()
                            : QFileInfo(m_documentPath).absolutePath();
    const QString base = m_documentPath.isEmpty()
                             ? tr("Untitled")
                             : QFileInfo(m_documentPath).completeBaseName();
    return QDir(dir).filePath(base + extensionFor(formatId));
}

void ExportDialog::updateSuggestedPath(bool replaceExistingSuffix)
{
    const QString fmt = m_formatCombo->currentData().toString();
    const QString ext = extensionFor(fmt);
    const QString current = m_pathEdit->text().trimmed();

    if (current.isEmpty()) {
        m_pathEdit->setText(suggestedPath(fmt));
        m_pathEdit->setCursorPosition(0);
        return;
    }
    if (!replaceExistingSuffix)
        return;

    // Only rewrite a suffix we own; a user-typed name without an extension, or
    // with an unrelated one, is left alone.
    const QFileInfo info(current);
    if (!isExportSuffix(info.suffix()))
        return;
    m_pathEdit->setText(QDir(info.absolutePath()).filePath(info.completeBaseName() + ext));
    // A suggestion longer than the field would otherwise scroll to its last
    // character, hiding the directory the user is about to write into.
    m_pathEdit->setCursorPosition(0);
}

void ExportDialog::showHint(const QString &text)
{
    m_hintLabel->setText(text);
    m_hintLabel->setVisible(!text.isEmpty());
}

QString ExportDialog::format() const { return m_formatCombo->currentData().toString(); }
QString ExportDialog::outputPath() const { return m_pathEdit->text().trimmed(); }
QString ExportDialog::pageSize() const { return m_pageSizeCombo->currentText(); }
QString ExportDialog::themeId() const { return m_themeCombo->currentData().toString(); }
bool ExportDialog::includeToc() const { return m_tocCheck->isChecked(); }
int ExportDialog::marginMm() const { return m_marginSpin->value(); }

} // namespace mdread
