/**
 * MDRead - Markdown Editor
 * DesignTokens.h - The single source of truth for layout metrics.
 *
 * Why this file exists
 * --------------------
 * Layout numbers used to be typed inline at every call site. That is how the
 * seven dialogs ended up with three different content margins (28/24, 20/18,
 * 16/14) and the ribbon with two nearly-equal small-button heights that made a
 * column of three small buttons taller than one large button. Any rule that is
 * not written down once will drift.
 *
 * Rules
 * -----
 * 1. Spacing follows a 4px rhythm. The 2px and 6px steps are optical
 *    corrections for hairlines and text baselines; everything else is a
 *    multiple of 4.
 * 2. Every size class here is matched by the generated QSS in
 *    resources/themes (light.qss, dark.qss). If you change a number, change
 *    the template in tools/generate_themes.py too - tools/check_layout_metrics.py
 *    verifies the two stay in step.
 * 3. A widget never invents its own margin. It asks for a token. The checker
 *    rejects numeric literals passed to setContentsMargins()/setSpacing().
 *
 * A few values (radii, tab width bounds, close-button size) are consumed by
 * the generated QSS rather than by C++. They live here anyway so both sides
 * quote the same number and the checker can verify the two stay in step.
 */
#pragma once

namespace mdread {
namespace tokens {

// ─── Spacing scale (4px rhythm) ─────────────────────────────────────────
inline constexpr int Hairline = 1;  // 1px rules, gaps that must not collapse
inline constexpr int Space2 = 2;   // hairline gap, hairline separator
inline constexpr int Space4 = 4;   // icon-to-text, tight grouping
inline constexpr int Space6 = 6;   // optical correction for 11px captions
inline constexpr int Space8 = 8;   // inner padding of a command button
inline constexpr int Space10 = 10; // dialog row rhythm
inline constexpr int Space12 = 12; // block separation
inline constexpr int Space16 = 16; // panel padding
inline constexpr int Space20 = 20; // dialog content margin
inline constexpr int Space24 = 24; // page-level separation
inline constexpr int Space32 = 32; // empty-state illustration

// ─── Control metrics ────────────────────────────────────────────────────
inline constexpr int ControlHeightCompact = 24; // status buttons, ribbon small
inline constexpr int ControlHeightDefault = 28; // buttons, inputs, combo box
inline constexpr int ControlHeightLarge = 32;   // primary action in a hero

inline constexpr int IconSmall = 16;   // ribbon small, quick access, status
inline constexpr int IconMedium = 20;  // dialog affordance
inline constexpr int IconLarge = 32;   // ribbon large

inline constexpr int RadiusSmall = 3;   // status chip, tiny overlay
inline constexpr int RadiusControl = 4; // button, input, tab close
inline constexpr int RadiusCard = 6;    // dialog pane, group box, menu

// ─── Dialog scaffold ────────────────────────────────────────────────────
inline constexpr int DialogMarginH = Space20;      // left and right
inline constexpr int DialogMarginTop = Space20;    // breathing room above
inline constexpr int DialogMarginBottom = Space20; // symmetric with the top
inline constexpr int DialogRowSpacing = Space10;   // form row pitch
inline constexpr int DialogBlockSpacing = Space12; // between logical blocks
inline constexpr int DialogLabelGap = 14;          // label column to field
inline constexpr int DialogButtonGap = Space8;     // gap between buttons
inline constexpr int DialogMinWidth = 420;         // fits "Output file path..."
inline constexpr int DialogCompactWidth = 360;     // numeric / list-only forms
inline constexpr int DialogTabbedWidth = 560;      // tabbed settings
inline constexpr int DialogTabbedHeight = 440;
inline constexpr int DialogWideWidth = 680;        // two-column builder
inline constexpr int DialogWideHeight = 600;
inline constexpr int DialogListMinHeight = 260;
inline constexpr int DialogAboutWidth = 420;
inline constexpr int DialogAboutHeight = 320;
inline constexpr int DialogButtonMinWidth = 96;
inline constexpr int DialogButtonHeight = ControlHeightDefault;

// ─── Ribbon ─────────────────────────────────────────────────────────────
// One large button is 72px tall, so three small rows are 3 x 24 with no gap:
// the two button classes share an identical command height by construction.
inline constexpr int RibbonQatHeight = 34;         // 26px buttons + 4px padding
inline constexpr int RibbonAccentLine = Space2;
inline constexpr int RibbonTabBarHeight = 30;
inline constexpr int RibbonPaneHeight = 100;       // 72 command + 16 caption + 12
inline constexpr int RibbonGroupMarginH = Space10;
inline constexpr int RibbonGroupMarginTop = Space6;
inline constexpr int RibbonGroupMarginBottom = Space4;
inline constexpr int RibbonGroupCaption = Space16;
inline constexpr int RibbonSmallHeight = ControlHeightCompact; // 24
inline constexpr int RibbonSmallMinWidth = 84; // consistent column width
inline constexpr int RibbonLargeWidth = 78;
inline constexpr int RibbonLargeHeight = 72;
inline constexpr int RibbonColumnSpacing = 0;  // rows must total exactly 72
inline constexpr int RibbonDividerHeight = RibbonLargeHeight;
inline constexpr int RibbonQatButton = 26;
inline constexpr int RibbonDividerWidth = 1;

// ─── Window chrome ──────────────────────────────────────────────────────
inline constexpr int ToolbarHeight = ControlHeightLarge; // preview toolbar
inline constexpr int ToolbarMarginH = Space8;
inline constexpr int ToolbarComboWidth = 132;
inline constexpr int StatusBarHeight = 26;
inline constexpr int StatusCellMinWidth = 96;
inline constexpr int StatusSeparatorHeight = 14;
inline constexpr int TabCloseButton = 14;
inline constexpr int TabMinWidth = 110;
inline constexpr int TabMaxWidth = 220;
inline constexpr int SearchNavButtonWidth = 72;
inline constexpr int PanelHeaderHeight = ControlHeightDefault; // 28px band
inline constexpr int PanelIconButton = ControlHeightCompact;    // 24px
inline constexpr int TreeIndent = Space16;

// ─── Regions ────────────────────────────────────────────────────────────
inline constexpr int SidebarMin = 200;
inline constexpr int SidebarMax = 360;
inline constexpr int SidebarPreferred = 220;
inline constexpr int OutlineMin = 180;
inline constexpr int OutlineMax = 320;
inline constexpr int OutlinePreferred = 220;
inline constexpr int CenterPreferred = 900;
inline constexpr int SearchMin = 280;
inline constexpr int SearchMax = 440;
inline constexpr int MiniMapWidth = 120;
inline constexpr int SplitterHandle = Space4;

inline constexpr int WindowMinWidth = 1024;
inline constexpr int WindowMinHeight = 640;
inline constexpr int WindowDefaultWidth = 1360;
inline constexpr int WindowDefaultHeight = 860;

} // namespace tokens
} // namespace mdread
