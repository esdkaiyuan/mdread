#!/usr/bin/env python3
"""Neutralise the platform theme's palette.

Avalonia's Fluent2 theme paints its controls from a palette of its own, and
that palette is blue: an accent fill, an accent-tinted selection bar, a red
"close" button, a green success fill. The app is monochrome on purpose, so
every one of those has to lose its hue.

Overriding a handful of controls by hand only works until some control nobody
thought about shows a colour; overriding the palette works everywhere,
including the controls the app does not use yet. This script does the second
thing.

It reads the platform's own resources through a probe that loads the running
theme, works out which of them still carry a colour, and writes a resource
dictionary that replaces each one with a neutral value. The neutral value is
not arbitrary: every coloured key is mapped to one of the app's own design
tokens, so the platform's controls land in the same palette as the app's
views instead of in a set of greys that merely happen to have no hue.

Lightness is kept because lightness is structure. A selection bar that was
darker than its surroundings stays darker than them; only the hue goes.

The output is generated, so it is checked in and the script is the way to
change it. Run it from the repository root:

    python tools/platform_palette.py            # regenerate
    python tools/platform_palette.py check      # verify, and fail if stale

The check also runs the probe against the application and fails if a single
coloured key survives, or if an override changed the type of a resource. The
second one matters: the theme binds a key to a property of a particular type,
and supplying a brush where it expects a colour stops the application from
starting at all.
"""

import json
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
APP = os.path.join(ROOT, "src", "MDRead.App")
TOKENS = os.path.join(APP, "Themes", "Tokens.axaml")
OUTPUT = os.path.join(APP, "Themes", "Platform.axaml")
PROBE = os.path.join(ROOT, "tools", "platform_probe")

# Which of the app's own tokens each coloured platform key becomes.
#
# The rule for every family: the accent is ink, not a colour; a selection is a
# grey well or a dark marker; nothing is red, green or amber. The rest is
# detail — which grey stands in for which blue.
CURATED = {
    # The accent family. An accent fill is a block of ink; the text on it is
    # the paper colour.
    "AccentAcrylicBackgroundFillColorBaseBrush": "AppSurface",
    "AccentAcrylicBackgroundFillColorDefaultBrush": "AppSurface",
    "AccentAcrylicInAppFillColorBaseBrush": "AppSurface",
    "AccentAcrylicInAppFillColorDefaultBrush": "AppSurface",
    "AccentButtonBackground": "AppAccent",
    "AccentButtonBackgroundPointerOver": "AppAccentHover",
    "AccentButtonBackgroundPressed": "AppAccentHover",
    "AccentFillColorDefaultBrush": "AppAccent",
    "AccentFillColorSecondaryBrush": "AppAccentHover",
    "AccentFillColorTertiaryBrush": "AppTextMuted",
    "AccentFillColorSelectedTextBackgroundBrush": "AppSelection",
    "AccentTextFillColorPrimaryBrush": "AppOnAccent",
    "AccentTextFillColorSecondaryBrush": "AppOnAccent",
    "AccentTextFillColorTertiaryBrush": "AppOnAccent",

    # The calendar marks the selected day with a ring of ink.
    "CalendarSelectedBorderBrush": "AppText",
    "CalendarSelectedHoverBorderBrush": "AppText",

    # The window's close button. It goes red on hover in the platform theme,
    # which is the one piece of colour a user reads without meaning to.
    "CaptionButtonClosePointerOverBackground": "AppSurfaceAlt",
    "CaptionButtonClosePressedBackground": "AppPressed",

    # Checkboxes. A checked box is a block of ink with a paper-coloured tick.
    "CheckBoxCheckBackgroundFillChecked": "AppAccent",
    "CheckBoxCheckBackgroundFillCheckedPointerOver": "AppAccentHover",
    "CheckBoxCheckBackgroundFillCheckedPressed": "AppAccentHover",
    "CheckBoxCheckBackgroundFillIndeterminate": "AppTextMuted",
    "CheckBoxCheckBackgroundFillIndeterminatePointerOver": "AppTextMuted",
    "CheckBoxCheckBackgroundFillIndeterminatePressed": "AppTextMuted",
    "CheckBoxCheckBackgroundStrokeChecked": "AppText",
    "CheckBoxCheckBackgroundStrokeCheckedPointerOver": "AppText",
    "CheckBoxCheckBackgroundStrokeCheckedPressed": "AppText",
    "CheckBoxCheckBackgroundStrokeIndeterminate": "AppTextMuted",
    "CheckBoxCheckBackgroundStrokeIndeterminatePointerOver": "AppTextMuted",
    "CheckBoxCheckBackgroundStrokeIndeterminatePressed": "AppTextMuted",

    # Pills and wells: a checked item is a grey well, not a blue one.
    "ComboBoxItemPillFill": "AppAccentSoft",
    "CommandBarToggleButtonBackgroundChecked": "AppAccentSoft",
    "CommandBarToggleButtonBackgroundCheckedPointerOver": "AppSelection",
    "CommandBarToggleButtonBackgroundCheckedPressed": "AppSelection",
    "DatePickerFlyoutPresenterHighlightFill": "AppSelection",
    "TimePickerFlyoutPresenterHighlightFill": "AppSelection",
    "SplitButtonBackgroundChecked": "AppAccentSoft",
    "SplitButtonBackgroundCheckedPointerOver": "AppSelection",
    "SplitButtonBackgroundCheckedPressed": "AppSelection",
    "TabItemHeaderPillFill": "AppAccentSoft",
    "TabStripItemPillFill": "AppAccentSoft",
    "ToggleButtonBackgroundChecked": "AppAccentSoft",
    "ToggleButtonBackgroundCheckedPointerOver": "AppSelection",
    "ToggleButtonBackgroundCheckedPressed": "AppSelection",

    # Links. Visited is a lighter ink, not a purple.
    "HyperlinkButtonForeground": "AppText",
    "HyperlinkButtonForegroundPointerOver": "AppText",
    "HyperlinkButtonForegroundPressed": "AppText",
    "HyperlinkButtonForegroundVisited": "AppTextMuted",
    "HyperlinkButtonForegroundVisitedPointerOver": "AppTextMuted",
    "HyperlinkButtonForegroundVisitedPressed": "AppTextMuted",
    "HyperlinkVisitedColor": "AppTextMuted",
    "NotificationCardHyperlinkButtonForeground": "AppText",

    # Selection. The indicator is the one the platform draws as a bar down the
    # side of a row, and it is the last blue left on screen.
    "ListBoxItemBackgroundSelected": "AppAccentSoft",
    "ListBoxItemBackgroundSelectedPointerOver": "AppSelection",
    "ListBoxItemBackgroundSelectedPressed": "AppSelection",
    "ListViewItemSelectionIndicatorFill": "AppText",
    "TreeViewItemSelectionIndicatorFill": "AppText",
    "TabularSurfaceSelectionIndicatorFill": "AppText",
    "SystemControlHighlightListAccentHighBrush": "AppSelection",
    "SystemControlHighlightListAccentMediumBrush": "AppSelection",
    "SystemControlHighlightListAccentLowBrush": "AppSelection",
    "SystemControlRevealFocusVisualBrush": "AppSelection",
    "TextControlSelectionHighlightColor": "AppSelection",
    "TextAreaSelectionBrush": "AppSelection",
    "TextSelectionHandleStroke": "AppText",

    # Notification cards. A severity is carried by a word, not by a colour.
    "NotificationCardErrorSeverityBackground": "AppSurfaceAlt",
    "NotificationCardWarningSeverityBackground": "AppSurfaceAlt",
    "NotificationCardSuccessSeverityBackground": "AppSurfaceAlt",
    "NotificationCardErrorSeverityIconBackground": "AppText",
    "NotificationCardWarningSeverityIconBackground": "AppText",
    "NotificationCardSuccessSeverityIconBackground": "AppText",
    "NotificationCardInformationalSeverityIconBackground": "AppText",

    # Progress.
    "ProgressBarForeground": "AppText",

    # Radio buttons. A filled dot, ringed in ink.
    "RadioButtonOuterEllipseCheckedFill": "AppAccent",
    "RadioButtonOuterEllipseCheckedFillPointerOver": "AppAccentHover",
    "RadioButtonOuterEllipseCheckedFillPressed": "AppAccentHover",
    "RadioButtonOuterEllipseCheckedStroke": "AppText",
    "RadioButtonOuterEllipseCheckedStrokePointerOver": "AppText",
    "RadioButtonOuterEllipseCheckedStrokePressed": "AppText",

    # Sliders. The filled part of the track is secondary; the thumb is ink.
    "SliderThumbBackground": "AppText",
    "SliderThumbBackgroundPointerOver": "AppText",
    "SliderThumbBackgroundPressed": "AppText",
    "SliderTrackFillError": "AppText",
    "SliderTrackValueFill": "AppTextMuted",
    "SliderTrackValueFillPointerOver": "AppTextMuted",
    "SliderTrackValueFillPressed": "AppTextMuted",

    # Severity. Nothing in this app is red, green or amber.
    "SystemErrorTextColor": "AppText",
    "SystemControlErrorTextForegroundBrush": "AppText",
    "SystemFillColorAttentionBrush": "AppText",
    "SystemFillColorCaution": "AppTextMuted",
    "SystemFillColorCautionBackground": "AppSurfaceAlt",
    "SystemFillColorCautionBackgroundBrush": "AppSurfaceAlt",
    "SystemFillColorCautionBrush": "AppTextMuted",
    "SystemFillColorCritical": "AppText",
    "SystemFillColorCriticalBackground": "AppSurfaceAlt",
    "SystemFillColorCriticalBackgroundBrush": "AppSurfaceAlt",
    "SystemFillColorCriticalBrush": "AppText",
    "SystemFillColorSuccess": "AppTextMuted",
    "SystemFillColorSuccessBackground": "AppSurfaceAlt",
    "SystemFillColorSuccessBackgroundBrush": "AppSurfaceAlt",
    "SystemFillColorSuccessBrush": "AppTextMuted",

    # Tables.
    "TableViewHeaderSeparatorPointerOverFill": "AppBorder",

    # The switch, when it is on, is a dark track with a paper-coloured knob.
    "ToggleSwitchFillOn": "AppText",
    "ToggleSwitchFillOnPointerOver": "AppText",
    "ToggleSwitchFillOnPressed": "AppText",
    "ToggleSwitchStrokeOn": "AppBackground",
    "ToggleSwitchStrokeOnPointerOver": "AppBackground",
    "ToggleSwitchStrokeOnPressed": "AppBackground",
}

# Two of the platform's resources are gradients rather than flat colours, and
# they are the only gradients that carry a hue: the glowing border a focused
# field draws. The glow is kept, in ink, fading to nothing.
GRADIENTS = {
    "TextControlBorderBrushFocused": ("AppText", "AppText"),
    "TextControlElevationBorderBrushFocused": ("AppText", "AppText"),
}

BRUSH = re.compile(r'<SolidColorBrush\s+x:Key="([^"]+)"\s+Color="(#(?:[0-9A-Fa-f]{8}))"')
COLOR = re.compile(r'<Color\s+x:Key="([^"]+)"\s*>\s*(#(?:[0-9A-Fa-f]{8}))\s*</Color>')


def luminance(r, g, b):
    """The perceived lightness of a colour, on the same 0-255 scale."""
    return round(0.2126 * r + 0.7152 * g + 0.0722 * b)


def desaturate(value):
    """Turns #aarrggbb into the grey of the same lightness."""
    a, r, g, b = (int(value[i:i + 2], 16) for i in (0, 2, 4, 6))
    light = luminance(r, g, b)
    return f"#{a:02X}{light:02X}{light:02X}{light:02X}"


def tokens():
    """The app's own colours, per theme variant, read from Tokens.axaml.

    The generated file quotes these values, so it has to be regenerated when
    a token changes. The check mode notices that.
    """
    text = open(TOKENS, encoding="utf-8").read()
    result = {}

    light = text.index('x:Key="Light"')
    dark = text.index('x:Key="Dark"')
    end = text.index("</ResourceDictionary.ThemeDictionaries>")

    for name, start, stop in (("Light", light, dark), ("Dark", dark, end)):
        section = text[start:stop]
        found = {}
        for pattern in (BRUSH, COLOR):
            found.update({key: value.upper() for key, value in pattern.findall(section)})
        result[name] = found

    return result


def probe(command, output):
    """Runs the palette probe and returns its report."""
    result = subprocess.run(
        ["dotnet", "run", "--project", PROBE, "-c", "Release", "--", command, output],
        cwd=ROOT, capture_output=True, text=True)
    if result.returncode != 0:
        sys.stderr.write(result.stdout + result.stderr)
        raise SystemExit(f"the probe failed with code {result.returncode}")
    return json.load(open(output, encoding="utf-8"))


def generate(dump, token_colours):
    """The contents of Platform.axaml, as text."""
    lines = [
        '<ResourceDictionary xmlns="https://github.com/avaloniaui"',
        '                    xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml">',
        '    <!-- GENERATED FILE. Do not edit it by hand.',
        '',
        '         It replaces every colour the platform theme would put on',
        '         screen with a neutral one, so the application stays monochrome',
        '         whatever the theme decides to draw. Each key is mapped to one of',
        '         the app\'s own design tokens, so a platform control lands in the',
        '         same palette as the app\'s own views.',
        '',
        '         Regenerate it with:',
        '             python tools/platform_palette.py',
        '',
        '         The type of every entry matches the platform\'s own: a key the',
        '         theme expects a colour for is given a colour, and one it expects',
        '         a brush for is given a brush. Getting that wrong stops the',
        '         application from starting. -->',
        '    <ResourceDictionary.ThemeDictionaries>',
    ]

    gaps = []
    for variant in ("Light", "Dark"):
        colours = token_colours[variant]
        entries = dump[variant]
        coloured = {key: value for key, value in entries.items() if value["hue"]}

        lines.append(f'        <ResourceDictionary x:Key="{variant}">')

        for key in sorted(coloured):
            info = coloured[key]
            kind = info["type"]

            if key in GRADIENTS:
                near, far = (colours.get(name, "#FF000000") for name in GRADIENTS[key])
                lines.append(
                    f'            <LinearGradientBrush x:Key="{key}" StartPoint="0%,0%" EndPoint="0%,100%">')
                lines.append(f'                <GradientStop Color="{near}" Offset="0" />')
                lines.append(f'                <GradientStop Color="{far}" Offset="1" />')
                lines.append('            </LinearGradientBrush>')
                continue

            token = CURATED.get(key)
            if token is None:
                gaps.append(f"{variant}: {key}")
                value = desaturate(info["value"].split(" ")[0])
            else:
                if token not in colours:
                    gaps.append(f"{variant}: {key} wants {token}, which is not defined")
                    value = desaturate(info["value"].split(" ")[0])
                else:
                    value = colours[token]

            if kind == "Color":
                lines.append(f'            <Color x:Key="{key}">{value}</Color>')
            else:
                lines.append(f'            <SolidColorBrush x:Key="{key}" Color="{value}" />')

        lines.append('        </ResourceDictionary>')
        lines.append('')

    lines.append('    </ResourceDictionary.ThemeDictionaries>')
    lines.append('</ResourceDictionary>')
    lines.append('')

    return "\n".join(lines), gaps


def main():
    command = sys.argv[1] if len(sys.argv) > 1 else "generate"

    with tempfile.TemporaryDirectory() as work:
        dump = probe("dump", os.path.join(work, "dump.json"))
        text, gaps = generate(dump, tokens())

        if gaps:
            for gap in gaps:
                print("no token assigned:", gap)
            raise SystemExit("the generated palette would not be neutral everywhere")

        if command == "check":
            problems = 0

            current = open(OUTPUT, encoding="utf-8").read() if os.path.exists(OUTPUT) else ""
            if current != text:
                print("Platform.axaml is out of date. Run: python tools/platform_palette.py")
                problems += 1

            audit = probe("audit", os.path.join(work, "audit.json"))
            errors = audit.get("typeErrors", [])
            coloured = audit.get("stillColoured", [])

            for finding in errors:
                print("would crash:", finding)
            for finding in coloured:
                print("still coloured:", finding)

            problems += len(errors) + len(coloured)
            print(f"{problems} problem(s)")
            return 1 if problems else 0

        with open(OUTPUT, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(text)

        print(f"wrote {OUTPUT}")
        print(f"{len(CURATED) + len(GRADIENTS)} platform keys neutralised")

    return 0


if __name__ == "__main__":
    sys.exit(main())
