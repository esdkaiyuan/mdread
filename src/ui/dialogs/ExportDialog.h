#pragma once
#include <QDialog>
#include <QComboBox>
#include <QLineEdit>
#include <QCheckBox>
#include <QSpinBox>

namespace mdread {

class ExportDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ExportDialog(QWidget *parent = nullptr);

    QString format() const;
    QString outputPath() const;
    QString pageSize() const;
    bool includeToc() const;
    int marginMm() const;

private:
    QComboBox *m_formatCombo;
    QLineEdit *m_pathEdit;
    QComboBox *m_pageSizeCombo;
    QCheckBox *m_tocCheck;
    QSpinBox *m_marginSpin;
};

} // namespace mdread
