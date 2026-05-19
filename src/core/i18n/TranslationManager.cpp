#include "TranslationManager.h"
#include "app/AppConfig.h"
#include <QLocale>
#include <QDir>
#include <QCoreApplication>
#include <QLibraryInfo>

namespace mdread {

TranslationManager &TranslationManager::instance()
{
    static TranslationManager s;
    return s;
}

void TranslationManager::initialize(QApplication *app)
{
    m_app = app;

    // Load saved language or detect system language
    QString savedLocale = AppConfig::instance().language();
    if (savedLocale.isEmpty()) {
        QLocale systemLocale;
        if (systemLocale.language() == QLocale::Chinese)
            savedLocale = "zh_CN";
        else
            savedLocale = "en_US";
    }

    switchLanguage(savedLocale);
}

QVector<TranslationManager::LanguageInfo> TranslationManager::availableLanguages() const
{
    return {
        {"en_US", "English",  "English"},
        {"zh_CN", "简体中文", "Chinese (Simplified)"},
    };
}

TranslationManager::LanguageInfo TranslationManager::currentLanguageInfo() const
{
    for (const auto &lang : availableLanguages()) {
        if (lang.locale == m_currentLocale)
            return lang;
    }
    return {"en_US", "English", "English"};
}

void TranslationManager::switchLanguage(const QString &locale)
{
    if (!m_app) return;

    // Remove previous translators
    m_app->removeTranslator(&m_appTranslator);
    m_app->removeTranslator(&m_qtTranslator);

    // Load app translations
    QString translationsDir = QCoreApplication::applicationDirPath() + "/translations";

    // Also try resource path
    if (m_appTranslator.load(QString("mdread_%1").arg(locale), translationsDir)) {
        m_app->installTranslator(&m_appTranslator);
    } else if (m_appTranslator.load(QString(":/translations/mdread_%1").arg(locale))) {
        m_app->installTranslator(&m_appTranslator);
    }

    // Load Qt base translations
    if (m_qtTranslator.load(QString("qt_%1").arg(locale),
                            QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        m_app->installTranslator(&m_qtTranslator);
    }

    m_currentLocale = locale;
    AppConfig::instance().setLanguage(locale);

    emit languageChanged(locale);
}

} // namespace mdread
