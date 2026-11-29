#include "TableDialog.h"
#include <QFormLayout>
#include <QDialogButtonBox>

namespace mdread {

TableDialog::TableDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("Insert Table"));
    auto *layout = new QFormLayout(this);
    layout->setContentsMargins(20, 18, 20, 16);
    layout->setHorizontalSpacing(14);
    layout->setVerticalSpacing(10);
    layout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    m_rowsSpin = new QSpinBox(); m_rowsSpin->setRange(1, 50); m_rowsSpin->setValue(3);
    m_colsSpin = new QSpinBox(); m_colsSpin->setRange(1, 20); m_colsSpin->setValue(3);

    layout->addRow(tr("Rows:"), m_rowsSpin);
    layout->addRow(tr("Columns:"), m_colsSpin);

    auto *btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addRow(btns);
}

int TableDialog::rows() const { return m_rowsSpin->value(); }
int TableDialog::cols() const { return m_colsSpin->value(); }

} // namespace mdread
