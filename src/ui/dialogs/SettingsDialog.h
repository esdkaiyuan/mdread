#pragma once
#include <QDialog>
#include <QComboBox>
#include <QCheckBox>
#include <QFontComboBox>
#include <QSpinBox>
#include <QTabWidget>

namespace mdread {

/**
 * SettingsDialog - Application preferences dialog.
 */
class SettingsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit SettingsDialog(QWidget *parent = nullptr);

signals:
    /// Emitted after every successful apply (OK or Apply), so the host window
    /// can push the new values into already-open editors and the preview.
    void settingsApplied();

private slots:
    void apply();
    void onAccepted();

private:
    void setupUi();
    QWidget *createGeneralPage();
    QWidget *createEditorPage();
    QWidget *createPreviewPage();
    void loadSettings();

    QTabWidget *m_tabs;

    // General
    QComboBox *m_languageCombo;
    QComboBox *m_themeCombo;

    // Editor
    QFontComboBox *m_fontCombo;
    QSpinBox *m_fontSizeSpin;
    QSpinBox *m_tabWidthSpin;
    QCheckBox *m_wordWrapCheck;
    QCheckBox *m_lineNumbersCheck;
    QCheckBox *m_miniMapCheck;

    // Preview
    QComboBox *m_previewThemeCombo;
};

} // namespace mdread
