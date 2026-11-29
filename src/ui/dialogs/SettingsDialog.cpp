#include "SettingsDialog.h"
#include "app/AppConfig.h"
#include "core/i18n/TranslationManager.h"
#include "core/theme/ThemeManager.h"
#include "ui/preview/PreviewTheme.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QLabel>

namespace mdread {

SettingsDialog::SettingsDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUi();
    loadSettings();
}

void SettingsDialog::setupUi()
{
    setWindowTitle(tr("Settings"));
    setMinimumSize(520, 420);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 14, 16, 14);
    mainLayout->setSpacing(12);

    m_tabs = new QTabWidget(this);
    m_tabs->setObjectName(QStringLiteral("settingsTabs"));
    m_tabs->addTab(createGeneralPage(), tr("General"));
    m_tabs->addTab(createEditorPage(), tr("Editor"));
    m_tabs->addTab(createPreviewPage(), tr("Preview"));
    mainLayout->addWidget(m_tabs);

    auto *btnBox = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::Apply, this);
    mainLayout->addWidget(btnBox);

    connect(btnBox, &QDialogButtonBox::accepted, this, &SettingsDialog::onAccepted);
    connect(btnBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(btnBox->button(QDialogButtonBox::Apply), &QPushButton::clicked,
            this, &SettingsDialog::apply);
}

QWidget *SettingsDialog::createGeneralPage()
{
    auto *page = new QWidget();
    auto *layout = new QFormLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setHorizontalSpacing(14);
    layout->setVerticalSpacing(10);
    layout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    m_languageCombo = new QComboBox();
    for (const auto &lang : TranslationManager::instance().availableLanguages()) {
        m_languageCombo->addItem(
            QString("%1 (%2)").arg(lang.nativeName, lang.englishName), lang.locale);
    }
    layout->addRow(tr("Language:"), m_languageCombo);

    m_themeCombo = new QComboBox();
    m_themeCombo->addItem(tr("Light"), "light");
    m_themeCombo->addItem(tr("Dark"), "dark");
    m_themeCombo->addItem(tr("System"), "system");
    layout->addRow(tr("Theme:"), m_themeCombo);

    layout->addRow(new QLabel(
        tr("Note: Language changes take effect immediately.")));

    return page;
}

QWidget *SettingsDialog::createEditorPage()
{
    auto *page = new QWidget();
    auto *layout = new QFormLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setHorizontalSpacing(14);
    layout->setVerticalSpacing(10);
    layout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    m_fontCombo = new QFontComboBox();
    m_fontCombo->setFontFilters(QFontComboBox::MonospacedFonts);
    layout->addRow(tr("Font:"), m_fontCombo);

    m_fontSizeSpin = new QSpinBox();
    m_fontSizeSpin->setRange(8, 36);
    layout->addRow(tr("Font Size:"), m_fontSizeSpin);

    m_tabWidthSpin = new QSpinBox();
    m_tabWidthSpin->setRange(2, 8);
    layout->addRow(tr("Tab Width:"), m_tabWidthSpin);

    m_wordWrapCheck = new QCheckBox(tr("Enable word wrap"));
    layout->addRow(m_wordWrapCheck);

    m_lineNumbersCheck = new QCheckBox(tr("Show line numbers"));
    layout->addRow(m_lineNumbersCheck);

    m_miniMapCheck = new QCheckBox(tr("Show minimap"));
    layout->addRow(m_miniMapCheck);

    return page;
}

QWidget *SettingsDialog::createPreviewPage()
{
    auto *page = new QWidget();
    auto *layout = new QFormLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setHorizontalSpacing(14);
    layout->setVerticalSpacing(10);
    layout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    m_previewThemeCombo = new QComboBox();
    for (const auto &t : PreviewTheme::instance().availableThemes())
        m_previewThemeCombo->addItem(t.name, t.id);
    layout->addRow(tr("Preview Theme:"), m_previewThemeCombo);

    return page;
}

void SettingsDialog::loadSettings()
{
    auto &config = AppConfig::instance();

    // Language
    int langIdx = m_languageCombo->findData(config.language());
    if (langIdx >= 0) m_languageCombo->setCurrentIndex(langIdx);

    // Theme
    int themeIdx = m_themeCombo->findData(config.theme());
    if (themeIdx >= 0) m_themeCombo->setCurrentIndex(themeIdx);

    // Editor
    QFont f = config.editorFont();
    m_fontCombo->setCurrentFont(f);
    m_fontSizeSpin->setValue(f.pointSize());
    m_tabWidthSpin->setValue(config.tabWidth());
    m_wordWrapCheck->setChecked(config.wordWrap());
    m_lineNumbersCheck->setChecked(config.showLineNumbers());
    m_miniMapCheck->setChecked(config.showMiniMap());

    // Preview
    int pvIdx = m_previewThemeCombo->findData(config.previewTheme());
    if (pvIdx >= 0) m_previewThemeCombo->setCurrentIndex(pvIdx);
}

void SettingsDialog::apply()
{
    auto &config = AppConfig::instance();

    // Language
    QString locale = m_languageCombo->currentData().toString();
    if (locale != config.language()) {
        TranslationManager::instance().switchLanguage(locale);
    }

    // Theme
    QString theme = m_themeCombo->currentData().toString();
    ThemeManager::instance().setTheme(theme);

    // Editor font
    QFont font = m_fontCombo->currentFont();
    font.setPointSize(m_fontSizeSpin->value());
    config.setEditorFont(font);
    config.setTabWidth(m_tabWidthSpin->value());
    config.setWordWrap(m_wordWrapCheck->isChecked());
    config.setShowLineNumbers(m_lineNumbersCheck->isChecked());
    config.setShowMiniMap(m_miniMapCheck->isChecked());

    // Preview
    config.setPreviewTheme(m_previewThemeCombo->currentData().toString());
}

void SettingsDialog::onAccepted()
{
    apply();
    accept();
}

} // namespace mdread
