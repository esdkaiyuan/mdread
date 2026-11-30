using Avalonia.Controls;
using Avalonia.Media;
using MDRead.App.Localization;
using MDRead.App.Services;

namespace MDRead.App.Dialogs;

public static class LanguageDialog
{
    /// <summary>Returns the chosen language code, or null when cancelled.</summary>
    public static async Task<string?> ShowAsync(DialogHost host)
    {
        var card = DialogKit.CreateFrame(Localizer.T("Dlg.Language"), out var content, DialogKit.WidthSmall);
        var footer = DialogKit.CreateFooter(card);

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
        content.Children.Add(DialogKit.Hint(Localizer.T("Dlg.LanguageHint")));

        string? result = null;
        footer.Children.Add(DialogKit.FooterButton(
            new DialogButton(Localizer.T("Dlg.Cancel"), null), card, card.Close));
        footer.Children.Add(DialogKit.FooterButton(
            new DialogButton(Localizer.T("Dlg.Ok"), "ok", IsDefault: true, IsAccent: true), card, _ =>
            {
                if (list.SelectedItem is ListBoxItem { Tag: string code })
                    result = code;

                card.Close(result);
            }));

        await host.ShowAsync(card);
        return result;
    }
}

public static class AboutDialog
{
    public static async Task ShowAsync(DialogHost host)
    {
        var card = DialogKit.CreateFrame(Localizer.T("Dlg.About"), out var content, DialogKit.WidthSmall);
        var footer = DialogKit.CreateFooter(card);

        // The name is set large, but in the same ink as everything else. A
        // product name in colour would be the one loud thing in a grey
        // interface.
        content.Children.Add(new TextBlock
        {
            Text = "MDRead",
            FontSize = 24,
            FontWeight = FontWeight.Bold,
            Foreground = ThemeResources.Brush("AppText", Color.FromRgb(0x16, 0x16, 0x16)),
        });

        content.Children.Add(new TextBlock
        {
            Text = $"Version {AppInfo.Version}",
            Classes = { "caption" },
        });

        content.Children.Add(DialogKit.Body(Localizer.T("Dlg.About.Tagline")));

        content.Children.Add(DialogKit.Hint(
            Localizer.T("Dlg.About.BuiltWith") + " " + AppInfo.FrameworkVersion));

        footer.Children.Add(DialogKit.FooterButton(
            new DialogButton(Localizer.T("Dlg.Close"), "close", IsDefault: true, IsAccent: true),
            card, card.Close));

        await host.ShowAsync(card);
    }
}

/// <summary>Picks one of the recently opened files.</summary>
public static class RecentDialog
{
    /// <summary>Returns the chosen path, or null when the dialog was dismissed.</summary>
    public static async Task<string?> ShowAsync(DialogHost host, IReadOnlyList<string> files)
    {
        var card = DialogKit.CreateFrame(Localizer.T("Dlg.Recent"), out var content, DialogKit.WidthWide);
        var footer = DialogKit.CreateFooter(card);

        string? result = null;
        ListBox? list = null;

        if (files.Count == 0)
        {
            content.Children.Add(DialogKit.Hint(Localizer.T("Dlg.Recent.Empty")));
        }
        else
        {
            list = new ListBox { MinHeight = 180, MaxHeight = 320 };
            foreach (var file in files)
            {
                var item = new ListBoxItem
                {
                    Content = new TextBlock
                    {
                        Text = Path.GetFileName(file),
                        TextTrimming = TextTrimming.CharacterEllipsis,
                    },
                    Tag = file,
                };

                ToolTip.SetTip(item, file);
                list.Items.Add(item);
            }

            list.SelectedIndex = 0;

            // Double-clicking a remembered file is the obvious gesture; making it
            // work means the dialog is not just a list you have to confirm.
            list.DoubleTapped += (_, _) =>
            {
                if (list.SelectedItem is ListBoxItem { Tag: string path })
                {
                    result = path;
                    card.Close(result);
                }
            };

            content.Children.Add(list);
        }

        footer.Children.Add(DialogKit.FooterButton(
            new DialogButton(Localizer.T("Dlg.Cancel"), null), card, card.Close));

        footer.Children.Add(DialogKit.FooterButton(
            new DialogButton(Localizer.T("Dlg.Ok"), "ok", IsDefault: true, IsAccent: true), card, _ =>
            {
                if (list?.SelectedItem is ListBoxItem { Tag: string path })
                    result = path;

                card.Close(result);
            }));

        await host.ShowAsync(card);
        return result;
    }
}

/// <summary>Version strings, read once from the assembly.</summary>
public static class AppInfo
{
    public static string Version { get; } =
        typeof(AppInfo).Assembly.GetName().Version?.ToString(3) ?? "2.0.0";

    public static string FrameworkVersion { get; } = $".NET {Environment.Version}";
}
