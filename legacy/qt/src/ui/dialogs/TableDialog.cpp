#include "TableDialog.h"
#include "DialogKit.h"

#include <QDialogButtonBox>
#include <QFormLayout>

namespace mdread {

TableDialog::TableDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("Insert Table"));
    setMinimumWidth(tokens::DialogCompactWidth);

    auto *outer = ui::dialogLayout(this);
    // Numeric fields keep their natural width; a full-width spin box in a
    // dialog this small reads as an input that expects a paragraph.
    auto *form = ui::formLayout(QFormLayout::FieldsStayAtSizeHint);

    m_rowsSpin = new QSpinBox();
    m_rowsSpin->setRange(1, 50);
    m_rowsSpin->setValue(3);
    m_colsSpin = new QSpinBox();
    m_colsSpin->setRange(1, 20);
    m_colsSpin->setValue(3);

    form->addRow(tr("Rows:"), m_rowsSpin);
    form->addRow(tr("Columns:"), m_colsSpin);

    outer->addLayout(form);

    auto *btns = ui::dialogButtons(this,
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    ui::connectDialogButtons(this, btns);
    outer->addWidget(btns, 0, Qt::AlignRight);
}

int TableDialog::rows() const { return m_rowsSpin->value(); }
int TableDialog::cols() const { return m_colsSpin->value(); }

} // namespace mdread
