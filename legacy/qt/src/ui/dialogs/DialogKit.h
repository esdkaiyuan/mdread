/**
 * MDRead - Markdown Editor
 * DialogKit.h - Standard dialog scaffolding.
 *
 * Every dialog used to build its own root layout, which is why their content
 * margins drifted apart. These helpers make the scaffold identical everywhere:
 * 20px content margin, 10px form row pitch, 12px before the button row, right
 * aligned buttons whose height matches a standard control.
 */
#pragma once

#include "ui/DesignTokens.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLayout>
#include <QPushButton>
#include <QVBoxLayout>

namespace mdread {
namespace ui {

/// Root layout for a dialog: 20px on all four sides, 12px between blocks.
inline QVBoxLayout *dialogLayout(QWidget *host)
{
    auto *layout = new QVBoxLayout(host);
    layout->setContentsMargins(tokens::DialogMarginH, tokens::DialogMarginTop,
                               tokens::DialogMarginH, tokens::DialogMarginBottom);
    layout->setSpacing(tokens::DialogBlockSpacing);
    return layout;
}

/// Form body without outer margins, so the caller controls the frame.
inline QFormLayout *formLayout(
    QFormLayout::FieldGrowthPolicy policy = QFormLayout::AllNonFixedFieldsGrow)
{
    auto *form = new QFormLayout;
    form->setContentsMargins(0, 0, 0, 0);
    form->setHorizontalSpacing(tokens::DialogLabelGap);
    form->setVerticalSpacing(tokens::DialogRowSpacing);
    form->setFieldGrowthPolicy(policy);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    form->setFormAlignment(Qt::AlignLeft | Qt::AlignTop);
    return form;
}

/// Form body for a tab page inside a tabbed dialog: 16px inset.
inline QFormLayout *pageFormLayout(QWidget *page)
{
    auto *form = new QFormLayout(page);
    form->setContentsMargins(tokens::Space16, tokens::Space16,
                             tokens::Space16, tokens::Space16);
    form->setHorizontalSpacing(tokens::DialogLabelGap);
    form->setVerticalSpacing(tokens::DialogRowSpacing);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    form->setFormAlignment(Qt::AlignLeft | Qt::AlignTop);
    return form;
}

/// Button row with uniform button height and an 8px gap between buttons.
inline QDialogButtonBox *dialogButtons(QDialog *dialog,
                                       QDialogButtonBox::StandardButtons buttons)
{
    auto *box = new QDialogButtonBox(buttons, dialog);
    box->setContentsMargins(0, tokens::Space4, 0, 0);
    if (auto *layout = box->layout())
        layout->setSpacing(tokens::DialogButtonGap);
    for (auto *button : box->buttons())
        button->setMinimumHeight(tokens::DialogButtonHeight);
    return box;
}

/// Wire accept/reject and make the affirmative button the default one.
inline void connectDialogButtons(QDialog *dialog, QDialogButtonBox *box)
{
    QObject::connect(box, &QDialogButtonBox::accepted, dialog, &QDialog::accept);
    QObject::connect(box, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
    if (auto *ok = box->button(QDialogButtonBox::Ok))
        ok->setDefault(true);
}

} // namespace ui
} // namespace mdread
