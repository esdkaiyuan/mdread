#pragma once
#include <QDialog>
#include <QComboBox>
#include <QLineEdit>
#include <QCheckBox>
#include <QSpinBox>
#include <QLabel>

namespace mdread {

class ExportDialog : public QDialog
{
    Q_OBJECT
public:
    /// documentPath is the file being exported; it is only used to suggest an
    /// output name next to the document. Empty for an unsaved buffer.
    explicit ExportDialog(QWidget *parent = nullptr,
                          const QString &documentPath = QString());

    QString format() const;
    QString outputPath() const;
    QString pageSize() const;
    QString themeId() const;
    bool includeToc() const;
    int marginMm() const;

private:
    void updateSuggestedPath(bool replaceExistingSuffix);
    QString suggestedPath(const QString &formatId) const;
    void showHint(const QString &text);

    QComboBox *m_formatCombo;
    QLineEdit *m_pathEdit;
    QComboBox *m_pageSizeCombo;
    QComboBox *m_themeCombo;
    QCheckBox *m_tocCheck;
    QSpinBox *m_marginSpin;
    QLabel *m_hintLabel;
    QString m_documentPath;
};

} // namespace mdread
