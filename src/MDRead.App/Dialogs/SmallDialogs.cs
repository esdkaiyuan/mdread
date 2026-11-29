using Avalonia;
using Avalonia.Controls;
using Avalonia.Layout;
using Avalonia.Media;
using MDRead.App.Localization;

namespace MDRead.App.Dialogs;

public static class LanguageDialog
{
    /// <summary>Returns the chosen language code, or null when cancelled.</summary>
    public static async Task<string?> ShowAsync(Window owner)
    {
        var window = DialogKit.CreateFrame(Localizer.T("Dlg.Language"), out var content, width: 340);
        var footer = DialogKit.CreateFooter(window);

        var list = new ListBox { MinHeight = 90 };
        foreach (var (code, label) in Localizer.Available)
        {
            list.Items.Add(new ListBoxItem { Content = label, Tag = code });
            if (code == Localizer.Current)
                list.SelectedIndex = list.ItemCount - 1;
        }

        if (list.SelectedIndex < 0)
            list.SelectedIndex = 0;

        content.Children.Add(list);
        content.Children.Add(new TextBlock
        {
            Text = Localizer.T("Dlg.LanguageHint"),
            Classes = { "caption" },
        });

        string? result = null;
        footer.Children.Add(DialogKit.FooterButton(
            new DialogButton(Localizer.T("Dlg.Cancel"), null), window, _ => window.Close()));
        footer.Children.Add(DialogKit.FooterButton(
            new DialogButton(Localizer.T("Dlg.Ok"), "ok", IsDefault: true, IsAccent: true), window, _ =>
            {
                if (list.SelectedItem is ListBoxItem { Tag: string code })
                    result = code;
                window.Close();
            }));

        await window.ShowDialog(owner);
        return result;
    }
}

public static class AboutDialog
{
    public static async Task ShowAsync(Window owner)
    {
        var window = DialogKit.CreateFrame("MDRead", out var content, width: 380);
        var footer = DialogKit.CreateFooter(window);

        content.Children.Add(new TextBlock
        {
            Text = "MDRead",
            FontSize = 26,
            FontWeight = FontWeight.Bold,
            Foreground = Application.Current?.FindResource("AppText") as IBrush,
        });

        content.Children.Add(new TextBlock
        {
            Text = $"Version {AppInfo.Version}",
            Classes = { "caption" },
        });

        content.Children.Add(new TextBlock
        {
            Text = Localizer.T("Dlg.About.Tagline"),
            TextWrapping = TextWrapping.Wrap,
            Foreground = Application.Current?.FindResource("AppText") as IBrush,
        });

        content.Children.Add(new TextBlock
        {
            Text = Localizer.T("Dlg.About.BuiltWith") + " " + AppInfo.FrameworkVersion,
            Classes = { "caption" },
            TextWrapping = TextWrapping.Wrap,
            Margin = new Thickness(0, 6, 0, 0),
        });

        footer.Children.Add(DialogKit.FooterButton(
            new DialogButton(Localizer.T("Dlg.Close"), "close", IsDefault: true, IsAccent: true),
            window, _ => window.Close()));

        await window.ShowDialog(owner);
    }
}

/// <summary>Version strings, read once from the assembly.</summary>
public static class AppInfo
{
    public static string Version { get; } =
        typeof(AppInfo).Assembly.GetName().Version?.ToString(3) ?? "2.0.0";

    public static string FrameworkVersion { get; } = $".NET {Environment.Version}";
}
