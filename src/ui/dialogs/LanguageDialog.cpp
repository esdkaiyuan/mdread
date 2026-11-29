#include "LanguageDialog.h"
#include "core/i18n/TranslationManager.h"
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QLabel>

namespace mdread {

LanguageDialog::LanguageDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("Select Language"));
    setMinimumSize(320, 240);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 18, 20, 16);
    layout->setSpacing(10);
    layout->addWidget(new QLabel(tr("Choose your preferred language:")));

    m_list = new QListWidget(this);
    auto &tm = TranslationManager::instance();
    for (const auto &lang : tm.availableLanguages()) {
        auto *item = new QListWidgetItem(
            QString("%1  (%2)").arg(lang.nativeName, lang.englishName));
        item->setData(Qt::UserRole, lang.locale);
        m_list->addItem(item);
        if (lang.locale == tm.currentLocale())
            m_list->setCurrentItem(item);
    }
    m_list->setObjectName(QStringLiteral("languageList"));
    layout->addWidget(m_list, 1);

    auto *btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(btns);
}

QString LanguageDialog::selectedLocale() const
{
    auto *item = m_list->currentItem();
    return item ? item->data(Qt::UserRole).toString() : QString();
}

} // namespace mdread
