#include "LanguageDialog.h"
#include "DialogKit.h"
#include "core/i18n/TranslationManager.h"

#include <QDialogButtonBox>
#include <QLabel>

namespace mdread {

LanguageDialog::LanguageDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("Select Language"));
    setMinimumWidth(tokens::DialogCompactWidth);

    auto *layout = ui::dialogLayout(this);

    auto *prompt = new QLabel(tr("Choose your preferred language:"), this);
    layout->addWidget(prompt);

    m_list = new QListWidget(this);
    auto &tm = TranslationManager::instance();
    for (const auto &lang : tm.availableLanguages()) {
        // "English  (English)" reads like a bug; only show the translation when
        // the two names actually differ.
        const QString label = lang.nativeName == lang.englishName
                                  ? lang.nativeName
                                  : QString("%1  (%2)").arg(lang.nativeName,
                                                            lang.englishName);
        auto *item = new QListWidgetItem(label);
        item->setData(Qt::UserRole, lang.locale);
        m_list->addItem(item);
        if (lang.locale == tm.currentLocale())
            m_list->setCurrentItem(item);
    }
    // The stored locale may not be one of the offered ones (first launch, or a
    // language dropped from the build). Without a selection OK would confirm
    // nothing at all.
    if (!m_list->currentItem() && m_list->count() > 0)
        m_list->setCurrentRow(0);
    m_list->setObjectName(QStringLiteral("languageList"));
    m_list->setMinimumHeight(tokens::DialogListMinHeight);
    layout->addWidget(m_list, 1);

    // Double-clicking an entry is how people use a language picker.
    connect(m_list, &QListWidget::itemDoubleClicked, this, &QDialog::accept);

    auto *btns = ui::dialogButtons(this,
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    ui::connectDialogButtons(this, btns);
    layout->addWidget(btns, 0, Qt::AlignRight);
}

QString LanguageDialog::selectedLocale() const
{
    auto *item = m_list->currentItem();
    return item ? item->data(Qt::UserRole).toString() : QString();
}

} // namespace mdread
