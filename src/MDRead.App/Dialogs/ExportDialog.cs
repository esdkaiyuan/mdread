using Avalonia;
using Avalonia.Controls;
using Avalonia.Layout;
using Avalonia.Media;
using Avalonia.Platform.Storage;
using MDRead.App.Localization;
using MDRead.Core.Export;

namespace MDRead.App.Dialogs;

/// <summary>Where and how to write the exported copy.</summary>
public sealed record ExportRequest(string Path, bool AsHtml, ExportTheme Theme);

public static class ExportDialog
{
    public static async Task<ExportRequest?> ShowAsync(Window owner, string? documentPath, string suggestedName)
    {
        var window = DialogKit.CreateFrame(Localizer.T("Dlg.Export"), out var content, width: 520);
        var footer = DialogKit.CreateFooter(window);

        var formatBox = new ComboBox
        {
            ItemsSource = new[]
            {
                Localizer.T("Dlg.Export.Html"),
                Localizer.T("Dlg.Export.Markdown"),
            },
            SelectedIndex = 0,
            MinWidth = 220,
        };

        var themeBox = new ComboBox
        {
            ItemsSource = new[]
            {
                Localizer.T("Dlg.Theme.Light"),
                Localizer.T("Dlg.Theme.Dark"),
            },
            SelectedIndex = 0,
            MinWidth = 160,
        };

        var pathBox = new TextBox
        {
            Text = SuggestPath(documentPath, suggestedName, ".html"),
            MinWidth = 300,
        };
        // Long paths would otherwise show only their tail.
        pathBox.CaretIndex = 0;

        var browse = new Button { Content = Localizer.T("Dlg.Browse"), MinWidth = 84 };
        browse.Click += async (_, _) => await BrowseAsync();

        var pathRow = new Grid { ColumnDefinitions = new ColumnDefinitions("*,Auto") };
        pathRow.Children.Add(pathBox);
        Grid.SetColumn(browse, 1);
        browse.Margin = new Thickness(8, 0, 0, 0);
        pathRow.Children.Add(browse);

        content.Children.Add(DialogKit.Field(Localizer.T("Dlg.Export.Format"), formatBox));
        content.Children.Add(DialogKit.Field(Localizer.T("Dlg.Export.Theme"), themeBox));
        content.Children.Add(DialogKit.Field(Localizer.T("Dlg.Export.Path"), pathRow, labelWidth: 80));

        var note = new TextBlock
        {
            Text = Localizer.T("Dlg.Export.Note"),
            Classes = { "caption" },
            TextWrapping = TextWrapping.Wrap,
        };
        content.Children.Add(note);

        formatBox.SelectionChanged += (_, _) =>
        {
            var html = formatBox.SelectedIndex == 0;
            themeBox.IsEnabled = html;

            // Keep whatever the user typed, but fix the extension they did not type.
            var current = pathBox.Text ?? string.Empty;
            var withoutExtension = Path.ChangeExtension(current, null) ?? current;
            pathBox.Text = withoutExtension + (html ? ".html" : ".md");
            pathBox.CaretIndex = 0;
        };

        ExportRequest? result = null;
        footer.Children.Add(DialogKit.FooterButton(
            new DialogButton(Localizer.T("Dlg.Cancel"), null), window, _ => window.Close()));
        footer.Children.Add(DialogKit.FooterButton(
            new DialogButton(Localizer.T("Dlg.Ok"), "ok", IsDefault: true, IsAccent: true), window, _ =>
            {
                var path = pathBox.Text?.Trim() ?? string.Empty;
                if (path.Length == 0)
                    return;

                result = new ExportRequest(
                    path,
                    formatBox.SelectedIndex == 0,
                    themeBox.SelectedIndex == 1 ? ExportTheme.Dark : ExportTheme.Light);
                window.Close();
            }));

        await window.ShowDialog(owner);
        return result;

        async Task BrowseAsync()
        {
            var html = formatBox.SelectedIndex == 0;
            var file = await window.StorageProvider.SaveFilePickerAsync(new FilePickerSaveOptions
            {
                Title = Localizer.T("FilePicker.ExportHtml"),
                SuggestedFileName = Path.GetFileName(pathBox.Text ?? suggestedName),
                DefaultExtension = html ? "html" : "md",
                FileTypeChoices =
                [
                    new FilePickerFileType(html ? "HTML" : "Markdown")
                    {
                        Patterns = html ? ["*.html", "*.htm"] : ["*.md", "*.markdown"],
                    },
                ],
            });

            var local = file?.TryGetLocalPath();
            if (!string.IsNullOrEmpty(local))
            {
                pathBox.Text = local;
                pathBox.CaretIndex = 0;
            }
        }
    }

    private static string SuggestPath(string? documentPath, string suggestedName, string extension)
    {
        var directory = documentPath is null
            ? Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments)
            : Path.GetDirectoryName(documentPath) ?? Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments);

        var stem = Path.GetFileNameWithoutExtension(suggestedName);
        if (string.IsNullOrWhiteSpace(stem))
            stem = "document";

        return Path.Combine(directory, stem + extension);
    }
}
