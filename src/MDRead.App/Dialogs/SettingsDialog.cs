using Avalonia.Controls;
using MDRead.App.Localization;
using MDRead.Core.Settings;

namespace MDRead.App.Dialogs;

/// <summary>Editor, appearance and language preferences.</summary>
public static class SettingsDialog
{
    /// <summary>
    /// A font the editor can use: a short name to show, and the family with its
    /// fallbacks to store. The full stack does not fit in the box, and the box
    /// cut the text off mid-word.
    /// </summary>
    private sealed class FontOption
    {
        public FontOption(string label, string family)
        {
            Label = label;
            Family = family;
        }

        public string Label { get; }

        public string Family { get; }

        public override string ToString() => Label;
    }

    private static readonly FontOption[] FontChoices =
    [
        new("Cascadia Mono", "Cascadia Mono, Consolas, monospace"),
        new("Consolas", "Consolas, monospace"),
        new("JetBrains Mono", "JetBrains Mono, Consolas, monospace"),
        new("Fira Code", "Fira Code, Consolas, monospace"),
        new("Courier New", "Courier New, monospace"),
        new("Segoe UI", "Segoe UI, sans-serif"),
    ];

    public static async Task<AppSettings?> ShowAsync(DialogHost host, AppSettings current)
    {
        var card = DialogKit.CreateFrame(Localizer.T("Dlg.Settings"), out var content, DialogKit.WidthMedium);
        var footer = DialogKit.CreateFooter(card);

        // Editor
        var fontBox = new ComboBox { ItemsSource = FontChoices, SelectedIndex = 0 };
        var match = Array.FindIndex(FontChoices,
            f => string.Equals(f.Family, current.EditorFontFamily, StringComparison.OrdinalIgnoreCase));
        fontBox.SelectedIndex = match >= 0 ? match : 0;

        var sizeBox = new NumericUpDown
        {
            Value = (decimal)current.EditorFontSize,
            Minimum = 9,
            Maximum = 32,
            Increment = 1,
            FormatString = "0",
        };

        var tabBox = new NumericUpDown
        {
            Value = current.TabWidth,
            Minimum = 1,
            Maximum = 8,
            Increment = 1,
            FormatString = "0",
        };

        var wrapCheck = new CheckBox { Content = Localizer.T("Dlg.WordWrap"), IsChecked = current.WordWrap };
        var numbersCheck = new CheckBox { Content = Localizer.T("Dlg.LineNumbers"), IsChecked = current.ShowLineNumbers };

        content.Children.Add(DialogKit.FirstSection(Localizer.T("Dlg.Settings.Editor")));
        content.Children.Add(DialogKit.Field(Localizer.T("Dlg.Font"), fontBox));
        content.Children.Add(DialogKit.Field(Localizer.T("Dlg.FontSize"), sizeBox));
        content.Children.Add(DialogKit.Field(Localizer.T("Dlg.TabWidth"), tabBox));
        content.Children.Add(DialogKit.CheckField(wrapCheck));
        content.Children.Add(DialogKit.CheckField(numbersCheck));

        // Appearance
        var themeBox = new ComboBox
        {
            ItemsSource = new[]
            {
                Localizer.T("Dlg.Theme.System"),
                Localizer.T("Dlg.Theme.Light"),
                Localizer.T("Dlg.Theme.Dark"),
            },
            SelectedIndex = current.Theme switch
            {
                "light" => 1,
                "dark" => 2,
                _ => 0,
            },
        };

        content.Children.Add(DialogKit.Section(Localizer.T("Dlg.Settings.Appearance")));
        content.Children.Add(DialogKit.Field(Localizer.T("Dlg.Theme"), themeBox));

        // Language
        var languageBox = new ComboBox
        {
            ItemsSource = Localizer.Available.Select(l => l.Label).ToList(),
            SelectedIndex = Math.Max(0, Localizer.Available.ToList()
                .FindIndex(l => l.Code == current.Language)),
        };

        content.Children.Add(DialogKit.Section(Localizer.T("Dlg.Settings.General")));
        content.Children.Add(DialogKit.Field(Localizer.T("Dlg.Language"), languageBox));

        AppSettings? result = null;
        footer.Children.Add(DialogKit.FooterButton(
            new DialogButton(Localizer.T("Dlg.Cancel"), null), card, card.Close));
        footer.Children.Add(DialogKit.FooterButton(
            new DialogButton(Localizer.T("Dlg.Ok"), "ok", IsDefault: true, IsAccent: true), card, _ =>
            {
                current.EditorFontFamily = (fontBox.SelectedItem as FontOption)?.Family
                                          ?? FontChoices[0].Family;
                current.EditorFontSize = (double)(sizeBox.Value ?? 14);
                current.TabWidth = (int)(tabBox.Value ?? 4);
                current.WordWrap = wrapCheck.IsChecked == true;
                current.ShowLineNumbers = numbersCheck.IsChecked == true;
                current.Theme = themeBox.SelectedIndex switch
                {
                    1 => "light",
                    2 => "dark",
                    _ => "system",
                };
                current.Language = Localizer.Available[Math.Max(0, languageBox.SelectedIndex)].Code;

                result = current;
                card.Close(result);
            }));

        await host.ShowAsync(card);
        return result;
    }
}
