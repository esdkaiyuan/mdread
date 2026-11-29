#pragma once

#include <QDialog>
#include <QPushButton>
#include <QMap>
#include <QLabel>
#include <QComboBox>
#include "core/theme/ThemeManager.h"

namespace mdread {

/**
 * ThemeCustomizeDialog - Visual editor for custom color schemes.
 * Shows color pickers for each theme color role with a live mini-preview.
 */
class ThemeCustomizeDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ThemeCustomizeDialog(QWidget *parent = nullptr);

    ThemeManager::ColorScheme resultScheme() const { return m_scheme; }

private slots:
    void onPresetChanged(int index);
    void onColorButtonClicked();
    void onApply();
    void onReset();

private:
    void setupUi();
    QWidget *createColorRow(const QString &label, const QString &roleKey,
                             const QColor &initial);
    void updatePreview();
    void updateButtonColor(const QString &roleKey, const QColor &color);

    ThemeManager::ColorScheme m_scheme;
    QMap<QString, QPushButton *> m_colorButtons;
    QMap<QString, QColor *> m_colorMap;
    QWidget *m_previewWidget;
    QComboBox *m_presetCombo;

    // Preview elements
    QWidget *m_pvRibbon;
    QWidget *m_pvSidebar;
    QWidget *m_pvEditor;
    QWidget *m_pvStatusBar;
    QLabel *m_pvAccentBar;
    QLabel *m_pvEditorText;
    QLabel *m_pvSidebarText;
};

} // namespace mdread
