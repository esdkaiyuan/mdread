#pragma once

#include <QObject>
#include <QTranslator>
#include <QVector>
#include <QApplication>

namespace mdread {

/**
 * TranslationManager - Manages i18n with hot-swap language switching.
 * Supports Chinese (zh_CN) and English (en_US).
 */
class TranslationManager : public QObject
{
    Q_OBJECT

public:
    struct LanguageInfo {
        QString locale;      // "zh_CN", "en_US"
        QString nativeName;  // "简体中文", "English"
        QString englishName; // "Chinese (Simplified)", "English"
    };

    static TranslationManager &instance();

    void initialize(QApplication *app);

    QVector<LanguageInfo> availableLanguages() const;
    QString currentLocale() const { return m_currentLocale; }
    LanguageInfo currentLanguageInfo() const;

    void switchLanguage(const QString &locale);

signals:
    void languageChanged(const QString &newLocale);

private:
    TranslationManager() = default;

    QApplication *m_app = nullptr;
    QTranslator m_appTranslator;
    QTranslator m_qtTranslator;
    QString m_currentLocale;
};

} // namespace mdread
