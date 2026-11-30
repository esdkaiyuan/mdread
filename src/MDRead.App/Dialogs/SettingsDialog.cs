using Avalonia;
using Avalonia.Controls;
using Avalonia.Layout;
using Avalonia.Media;
using MDRead.App.Services;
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
        var card = DialogKit.CreateFrame(Localizer.T("Dlg.Settings"), out var content, width: 500);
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
            MinWidth = 110,
        };

        var tabBox = new NumericUpDown
        {
            Value = current.TabWidth,
            Minimum = 1,
            Maximum = 8,
            Increment = 1,
            FormatString = "0",
            MinWidth = 110,
        };

        var wrapCheck = new CheckBox { Content = Localizer.T("Dlg.WordWrap"), IsChecked = current.WordWrap };
        var numbersCheck = new CheckBox { Content = Localizer.T("Dlg.LineNumbers"), IsChecked = current.ShowLineNumbers };

        content.Children.Add(Section(Localizer.T("Dlg.Settings.Editor")));
        content.Children.Add(DialogKit.Field(Localizer.T("Dlg.Font"), fontBox));
        content.Children.Add(DialogKit.Field(Localizer.T("Dlg.FontSize"), Row(sizeBox)));
        content.Children.Add(DialogKit.Field(Localizer.T("Dlg.TabWidth"), Row(tabBox)));
        content.Children.Add(wrapCheck);
        content.Children.Add(numbersCheck);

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
            MinWidth = 200,
        };

        content.Children.Add(Section(Localizer.T("Dlg.Settings.Appearance")));
        content.Children.Add(DialogKit.Field(Localizer.T("Dlg.Theme"), Row(themeBox)));

        // Language
        var languageBox = new ComboBox
        {
            ItemsSource = Localizer.Available.Select(l => l.Label).ToList(),
            SelectedIndex = Math.Max(0, Localizer.Available.ToList()
                .FindIndex(l => l.Code == current.Language)),
            MinWidth = 200,
        };

        content.Children.Add(Section(Localizer.T("Dlg.Settings.General")));
        content.Children.Add(DialogKit.Field(Localizer.T("Dlg.Language"), Row(languageBox)));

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

    /// <summary>
    /// A heading between groups of fields. It is darker than the labels under
    /// it, so the eye can tell a section from a field without reading both.
    /// </summary>
    private static TextBlock Section(string text) => new()
    {
        Text = text,
        FontSize = 11,
        FontWeight = FontWeight.SemiBold,
        Foreground = ThemeResources.Brush("AppText", Color.FromRgb(0x1F, 0x23, 0x28)),
        Margin = new Thickness(0, 12, 0, 2),
    };

    private static StackPanel Row(Control child) => new()
    {
        Orientation = Orientation.Horizontal,
        Children = { child },
    };
}
