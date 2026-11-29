#include "ThemeCustomizeDialog.h"
#include "DialogKit.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QDialogButtonBox>
#include <QColorDialog>
#include <QScrollArea>

namespace mdread {

namespace {

/// White on dark, near-black on light. The preview's caption bar was hard-coded
/// to white and therefore vanished whenever the light scheme was previewed.
QColor readableOn(const QColor &background)
{
    const int luma = (background.red() * 299 + background.green() * 587
                      + background.blue() * 114) / 1000;
    return luma < 140 ? QColor(Qt::white) : QColor(QStringLiteral("#333333"));
}

} // namespace

ThemeCustomizeDialog::ThemeCustomizeDialog(QWidget *parent)
    : QDialog(parent)
{
    m_scheme = ThemeManager::instance().colorScheme();
    setupUi();
    updatePreview();
}

void ThemeCustomizeDialog::setupUi()
{
    setWindowTitle(tr("Customize Theme Colors"));
    setMinimumSize(tokens::DialogWideWidth, tokens::DialogWideHeight);

    auto *mainLayout = ui::dialogLayout(this);

    // ── Preset selector ──
    auto *presetLayout = new QHBoxLayout();
    presetLayout->addWidget(new QLabel(tr("Start from preset:")));
    m_presetCombo = new QComboBox();
    m_presetCombo->addItem(tr("Light"), "light");
    m_presetCombo->addItem(tr("Dark"), "dark");
    m_presetCombo->addItem(tr("Current"), "current");
    m_presetCombo->setCurrentIndex(2); // start from current
    presetLayout->addWidget(m_presetCombo);
    presetLayout->addStretch();
    mainLayout->addLayout(presetLayout);

    connect(m_presetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ThemeCustomizeDialog::onPresetChanged);

    // ── Horizontal layout: Colors + Preview ──
    auto *contentLayout = new QHBoxLayout();

    // Color pickers (left side, scrollable)
    auto *scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameStyle(QFrame::NoFrame);
    scrollArea->setMinimumWidth(tokens::DialogWideWidth / 2);

    auto *colorWidget = new QWidget();
    auto *colorLayout = new QVBoxLayout(colorWidget);
    colorLayout->setSpacing(tokens::Space4);
    colorLayout->setContentsMargins(0, 0, tokens::Space8, 0);

    // Build the color → pointer mapping
    m_colorMap["accentColor"]       = &m_scheme.accentColor;
    m_colorMap["editorBg"]          = &m_scheme.editorBg;
    m_colorMap["editorText"]        = &m_scheme.editorText;
    m_colorMap["editorLineHighlight"] = &m_scheme.editorLineHighlight;
    m_colorMap["sidebarBg"]         = &m_scheme.sidebarBg;
    m_colorMap["sidebarText"]       = &m_scheme.sidebarText;
    m_colorMap["ribbonBg"]          = &m_scheme.ribbonBg;
    m_colorMap["ribbonQatBg"]       = &m_scheme.ribbonQatBg;
    m_colorMap["statusBarBg"]       = &m_scheme.statusBarBg;
    m_colorMap["borderColor"]       = &m_scheme.borderColor;
    m_colorMap["selectionBg"]       = &m_scheme.selectionBg;
    m_colorMap["searchHighlight"]   = &m_scheme.searchHighlight;
    m_colorMap["searchCurrent"]     = &m_scheme.searchCurrent;
    m_colorMap["tabActiveBg"]       = &m_scheme.tabActiveBg;
    m_colorMap["tabInactiveBg"]     = &m_scheme.tabInactiveBg;

    // Group: Main Colors
    auto *mainGroup = new QGroupBox(tr("Main Colors"));
    auto *mainGrpLayout = new QVBoxLayout(mainGroup);
    mainGrpLayout->addWidget(createColorRow(tr("Accent Color"),    "accentColor",   m_scheme.accentColor));
    mainGrpLayout->addWidget(createColorRow(tr("Border Color"),    "borderColor",   m_scheme.borderColor));
    mainGrpLayout->addWidget(createColorRow(tr("Selection"),       "selectionBg",   m_scheme.selectionBg));
    colorLayout->addWidget(mainGroup);

    // Group: Editor
    auto *editorGroup = new QGroupBox(tr("Editor"));
    auto *editorGrpLayout = new QVBoxLayout(editorGroup);
    editorGrpLayout->addWidget(createColorRow(tr("Background"),    "editorBg",      m_scheme.editorBg));
    editorGrpLayout->addWidget(createColorRow(tr("Text Color"),    "editorText",    m_scheme.editorText));
    editorGrpLayout->addWidget(createColorRow(tr("Line Highlight"),"editorLineHighlight", m_scheme.editorLineHighlight));
    colorLayout->addWidget(editorGroup);

    // Group: Sidebar
    auto *sidebarGroup = new QGroupBox(tr("Sidebar"));
    auto *sidebarGrpLayout = new QVBoxLayout(sidebarGroup);
    sidebarGrpLayout->addWidget(createColorRow(tr("Background"),   "sidebarBg",     m_scheme.sidebarBg));
    sidebarGrpLayout->addWidget(createColorRow(tr("Text Color"),   "sidebarText",   m_scheme.sidebarText));
    colorLayout->addWidget(sidebarGroup);

    // Group: Ribbon & Tabs
    auto *ribbonGroup = new QGroupBox(tr("Ribbon & Tabs"));
    auto *ribbonGrpLayout = new QVBoxLayout(ribbonGroup);
    ribbonGrpLayout->addWidget(createColorRow(tr("Ribbon Background"), "ribbonBg",  m_scheme.ribbonBg));
    ribbonGrpLayout->addWidget(createColorRow(tr("Quick Access Bar"),  "ribbonQatBg", m_scheme.ribbonQatBg));
    ribbonGrpLayout->addWidget(createColorRow(tr("Active Tab"),    "tabActiveBg",   m_scheme.tabActiveBg));
    ribbonGrpLayout->addWidget(createColorRow(tr("Inactive Tab"),  "tabInactiveBg", m_scheme.tabInactiveBg));
    ribbonGrpLayout->addWidget(createColorRow(tr("Status Bar"),    "statusBarBg",   m_scheme.statusBarBg));
    colorLayout->addWidget(ribbonGroup);

    // Group: Search
    auto *searchGroup = new QGroupBox(tr("Search Highlight"));
    auto *searchGrpLayout = new QVBoxLayout(searchGroup);
    searchGrpLayout->addWidget(createColorRow(tr("Match Highlight"), "searchHighlight", m_scheme.searchHighlight));
    searchGrpLayout->addWidget(createColorRow(tr("Current Match"),   "searchCurrent",   m_scheme.searchCurrent));
    colorLayout->addWidget(searchGroup);

    colorLayout->addStretch();
    scrollArea->setWidget(colorWidget);
    contentLayout->addWidget(scrollArea, 1);

    // ── Live Preview (right side) ──
    m_previewWidget = new QWidget();
    m_previewWidget->setFixedWidth(220);
    m_previewWidget->setMinimumHeight(300);
    auto *pvLayout = new QVBoxLayout(m_previewWidget);
    pvLayout->setContentsMargins(0, 0, 0, 0);
    pvLayout->setSpacing(0);

    m_pvAccentBar = new QLabel("  MDRead");
    m_pvAccentBar->setFixedHeight(28);
    m_pvAccentBar->setAlignment(Qt::AlignVCenter);
    pvLayout->addWidget(m_pvAccentBar);

    m_pvRibbon = new QWidget();
    m_pvRibbon->setFixedHeight(40);
    pvLayout->addWidget(m_pvRibbon);

    auto *pvBody = new QHBoxLayout();
    pvBody->setSpacing(tokens::Hairline);
    pvBody->setContentsMargins(0, 0, 0, 0);

    m_pvSidebar = new QWidget();
    m_pvSidebar->setFixedWidth(60);
    auto *sideLayout = new QVBoxLayout(m_pvSidebar);
    sideLayout->setContentsMargins(tokens::Space4, tokens::Space8,
                                   tokens::Space4, tokens::Space4);
    m_pvSidebarText = new QLabel("docs/\n  api.md\n  guide.md\nsrc/");
    m_pvSidebarText->setStyleSheet("font-size: 9px; font-family: monospace;");
    sideLayout->addWidget(m_pvSidebarText);
    sideLayout->addStretch();

    m_pvEditor = new QWidget();
    auto *edLayout = new QVBoxLayout(m_pvEditor);
    edLayout->setContentsMargins(tokens::Space6, tokens::Space8,
                                 tokens::Space6, tokens::Space4);
    m_pvEditorText = new QLabel("# Hello\n\nThis is **bold**\nand *italic* text.\n\n```\ncode block\n```");
    m_pvEditorText->setStyleSheet("font-size: 9px; font-family: monospace;");
    edLayout->addWidget(m_pvEditorText);
    edLayout->addStretch();

    pvBody->addWidget(m_pvSidebar);
    pvBody->addWidget(m_pvEditor, 1);

    auto *pvBodyWidget = new QWidget();
    pvBodyWidget->setLayout(pvBody);
    pvLayout->addWidget(pvBodyWidget, 1);

    m_pvStatusBar = new QWidget();
    m_pvStatusBar->setFixedHeight(20);
    pvLayout->addWidget(m_pvStatusBar);

    auto *pvFrame = new QGroupBox(tr("Preview"));
    auto *pvFrameLayout = new QVBoxLayout(pvFrame);
    pvFrameLayout->addWidget(m_previewWidget);
    contentLayout->addWidget(pvFrame);

    mainLayout->addLayout(contentLayout, 1);

    // ── Buttons ──
    auto *btnLayout = new QHBoxLayout();
    auto *btnReset = new QPushButton(tr("Reset to Preset"));
    connect(btnReset, &QPushButton::clicked, this, &ThemeCustomizeDialog::onReset);
    btnLayout->addWidget(btnReset);
    btnLayout->addStretch();

    auto *btnBox = ui::dialogButtons(this, QDialogButtonBox::Ok
                                             | QDialogButtonBox::Cancel
                                             | QDialogButtonBox::Apply);
    connect(btnBox, &QDialogButtonBox::accepted, this, [this]() { onApply(); accept(); });
    connect(btnBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(btnBox->button(QDialogButtonBox::Apply), &QPushButton::clicked,
            this, &ThemeCustomizeDialog::onApply);
    if (auto *ok = btnBox->button(QDialogButtonBox::Ok))
        ok->setDefault(true);
    btnReset->setMinimumHeight(tokens::ControlHeightDefault);
    btnLayout->addWidget(btnBox);

    mainLayout->addLayout(btnLayout);
}

QWidget *ThemeCustomizeDialog::createColorRow(const QString &label,
                                                const QString &roleKey,
                                                const QColor &initial)
{
    auto *row = new QWidget();
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, tokens::Space2, 0, tokens::Space2);
    layout->setSpacing(tokens::Space8);

    auto *lbl = new QLabel(label);
    lbl->setFixedWidth(130);
    layout->addWidget(lbl);

    auto *btn = new QPushButton();
    btn->setFixedSize(60, tokens::ControlHeightCompact);
    btn->setProperty("roleKey", roleKey);
    btn->setCursor(Qt::PointingHandCursor);
    layout->addWidget(btn);

    auto *hexLabel = new QLabel(initial.name());
    hexLabel->setObjectName(QStringLiteral("hintLabel"));
    hexLabel->setStyleSheet("font-family: monospace;");
    hexLabel->setFixedWidth(70);
    btn->setProperty("hexLabel", QVariant::fromValue<QLabel *>(hexLabel));
    layout->addWidget(hexLabel);

    layout->addStretch();

    m_colorButtons[roleKey] = btn;
    updateButtonColor(roleKey, initial);

    connect(btn, &QPushButton::clicked, this, &ThemeCustomizeDialog::onColorButtonClicked);

    return row;
}

void ThemeCustomizeDialog::updateButtonColor(const QString &roleKey, const QColor &color)
{
    auto *btn = m_colorButtons.value(roleKey);
    if (!btn) return;

    btn->setStyleSheet(QString(
        "QPushButton { background-color: %1; border: 1px solid #999; border-radius: 3px; }"
        "QPushButton:hover { border: 2px solid #333; }")
        .arg(color.name()));

    auto *hexLabel = btn->property("hexLabel").value<QLabel *>();
    if (hexLabel) hexLabel->setText(color.name());
}

void ThemeCustomizeDialog::onColorButtonClicked()
{
    auto *btn = qobject_cast<QPushButton *>(sender());
    if (!btn) return;

    QString roleKey = btn->property("roleKey").toString();
    QColor *colorPtr = m_colorMap.value(roleKey);
    if (!colorPtr) return;

    QColor chosen = QColorDialog::getColor(*colorPtr, this,
                                            tr("Choose Color"),
                                            QColorDialog::ShowAlphaChannel);
    if (chosen.isValid()) {
        *colorPtr = chosen;
        updateButtonColor(roleKey, chosen);
        updatePreview();
    }
}

void ThemeCustomizeDialog::onPresetChanged(int index)
{
    QString preset = m_presetCombo->itemData(index).toString();
    if (preset == "light") {
        m_scheme = ThemeManager::presetScheme(ThemeManager::Theme::Light);
    } else if (preset == "dark") {
        m_scheme = ThemeManager::presetScheme(ThemeManager::Theme::Dark);
    } else {
        m_scheme = ThemeManager::instance().colorScheme();
    }

    // Update all buttons
    for (auto it = m_colorMap.begin(); it != m_colorMap.end(); ++it) {
        updateButtonColor(it.key(), *it.value());
    }
    updatePreview();
}

void ThemeCustomizeDialog::onApply()
{
    ThemeManager::instance().setCustomColorScheme(m_scheme);
}

void ThemeCustomizeDialog::onReset()
{
    m_presetCombo->setCurrentIndex(0); // Light
    onPresetChanged(0);
}

void ThemeCustomizeDialog::updatePreview()
{
    m_pvAccentBar->setStyleSheet(QString(
        "background: %1; color: %2; font-weight: bold; font-size: 11px; padding-left: 6px;")
        .arg(m_scheme.ribbonQatBg.name(), readableOn(m_scheme.ribbonQatBg).name()));

    m_pvRibbon->setStyleSheet(QString(
        "background: %1; border-bottom: 1px solid %2;")
        .arg(m_scheme.ribbonBg.name(), m_scheme.borderColor.name()));

    m_pvSidebar->setStyleSheet(QString(
        "background: %1;").arg(m_scheme.sidebarBg.name()));
    m_pvSidebarText->setStyleSheet(QString(
        "color: %1; font-size: 9px; font-family: monospace;").arg(m_scheme.sidebarText.name()));

    m_pvEditor->setStyleSheet(QString(
        "background: %1;").arg(m_scheme.editorBg.name()));
    m_pvEditorText->setStyleSheet(QString(
        "color: %1; font-size: 9px; font-family: monospace;").arg(m_scheme.editorText.name()));

    m_pvStatusBar->setStyleSheet(QString(
        "background: %1;").arg(m_scheme.statusBarBg.name()));
}

} // namespace mdread
