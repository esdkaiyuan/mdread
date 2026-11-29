#include "TranslationManager.h"
#include "app/AppConfig.h"
#include "utils/Logger.h"
#include <QLocale>
#include <QDir>
#include <QCoreApplication>
#include <QLibraryInfo>
#include <QStringList>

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

    const QString baseName = QStringLiteral("mdread_%1").arg(locale);
    const QString exeDir = QCoreApplication::applicationDirPath();

    // CMake copies the compiled .qm files to <exe dir>/translations after
    // each build and installs them to bin/translations. The extra locations
    // cover in-tree runs, macOS bundles and developer checkouts.
    const QStringList searchDirs = {
        exeDir + QStringLiteral("/translations"),
        exeDir,
        exeDir + QStringLiteral("/../translations"),
        QDir::currentPath() + QStringLiteral("/translations"),
        QStringLiteral(":/translations")
    };

    if (locale.startsWith(QLatin1String("en"))) {
        // English is the source language; tr() already returns English.
        Logger::instance().info(QStringLiteral("Using built-in English strings"));
    } else {
        bool loaded = false;
        for (const QString &dir : searchDirs) {
            if (m_appTranslator.load(baseName, dir)) {
                loaded = true;
                break;
            }
        }
        if (loaded) {
            m_app->installTranslator(&m_appTranslator);
            Logger::instance().info(QStringLiteral("Loaded translation %1").arg(baseName));
        } else {
            Logger::instance().warning(
                QStringLiteral("Translation catalog %1.qm not found in: %2")
                    .arg(baseName, searchDirs.join(QLatin1String(", "))));
        }
    }

    // Qt base translations (standard dialogs, etc.)
    const QString qtName = QStringLiteral("qt_%1").arg(locale);
    if (m_qtTranslator.load(qtName, QLibraryInfo::path(QLibraryInfo::TranslationsPath))
        || m_qtTranslator.load(qtName, exeDir + QStringLiteral("/translations"))) {
        m_app->installTranslator(&m_qtTranslator);
    }

    m_currentLocale = locale;
    AppConfig::instance().setLanguage(locale);

    emit languageChanged(locale);
}

} // namespace mdread
