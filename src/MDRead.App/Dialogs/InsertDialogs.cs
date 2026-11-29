using Avalonia;
using Avalonia.Controls;
using Avalonia.Platform.Storage;
using MDRead.App.Localization;

namespace MDRead.App.Dialogs;

public sealed record TableRequest(int Rows, int Columns, bool HeaderRow);

public sealed record ImageRequest(string Path, string AltText);

/// <summary>The two insert dialogs. Both are small forms, so they share a file.</summary>
public static class InsertDialogs
{
    public static async Task<TableRequest?> ShowTableAsync(Window owner)
    {
        var window = DialogKit.CreateFrame(Localizer.T("Dlg.Table"), out var content, width: 380);
        var footer = DialogKit.CreateFooter(window);

        var rows = new NumericUpDown { Value = 3, Minimum = 1, Maximum = 50, Increment = 1, FormatString = "0" };
        var columns = new NumericUpDown { Value = 3, Minimum = 1, Maximum = 12, Increment = 1, FormatString = "0" };
        var header = new CheckBox { Content = Localizer.T("Dlg.Table.Header"), IsChecked = true };

        content.Children.Add(DialogKit.Field(Localizer.T("Dlg.Table.Rows"), rows));
        content.Children.Add(DialogKit.Field(Localizer.T("Dlg.Table.Columns"), columns));
        content.Children.Add(header);

        TableRequest? result = null;
        footer.Children.Add(DialogKit.FooterButton(
            new DialogButton(Localizer.T("Dlg.Cancel"), null), window, _ => window.Close()));
        footer.Children.Add(DialogKit.FooterButton(
            new DialogButton(Localizer.T("Dlg.Ok"), "ok", IsDefault: true, IsAccent: true), window, _ =>
            {
                result = new TableRequest(
                    (int)(rows.Value ?? 3),
                    (int)(columns.Value ?? 3),
                    header.IsChecked == true);
                window.Close();
            }));

        await window.ShowDialog(owner);
        return result;
    }

    public static async Task<ImageRequest?> ShowImageAsync(Window owner)
    {
        var window = DialogKit.CreateFrame(Localizer.T("Dlg.Image"), out var content, width: 540);
        var footer = DialogKit.CreateFooter(window);

        var pathBox = new TextBox { MinWidth = 300 };
        var altBox = new TextBox { MinWidth = 300 };

        var browse = new Button { Content = Localizer.T("Dlg.Browse"), MinWidth = 84 };
        var pathRow = new Grid { ColumnDefinitions = new ColumnDefinitions("*,Auto") };
        pathRow.Children.Add(pathBox);
        Grid.SetColumn(browse, 1);
        browse.Margin = new Thickness(8, 0, 0, 0);
        pathRow.Children.Add(browse);

        content.Children.Add(DialogKit.Field(Localizer.T("Dlg.Image.Path"), pathRow, labelWidth: 90));
        content.Children.Add(DialogKit.Field(Localizer.T("Dlg.Image.Alt"), altBox, labelWidth: 90));

        browse.Click += async (_, _) =>
        {
            var files = await window.StorageProvider.OpenFilePickerAsync(new FilePickerOpenOptions
            {
                Title = Localizer.T("Dlg.Image"),
                AllowMultiple = false,
                FileTypeFilter =
                [
                    new FilePickerFileType(Localizer.T("FilePicker.ImageFilter"))
                    {
                        Patterns = ["*.png", "*.jpg", "*.jpeg", "*.gif", "*.webp", "*.bmp", "*.svg"],
                    },
                ],
            });

            var local = files.Count > 0 ? files[0].TryGetLocalPath() : null;
            if (!string.IsNullOrEmpty(local))
                pathBox.Text = local;
        };

        ImageRequest? result = null;
        footer.Children.Add(DialogKit.FooterButton(
            new DialogButton(Localizer.T("Dlg.Cancel"), null), window, _ => window.Close()));
        footer.Children.Add(DialogKit.FooterButton(
            new DialogButton(Localizer.T("Dlg.Ok"), "ok", IsDefault: true, IsAccent: true), window, _ =>
            {
                var path = pathBox.Text?.Trim() ?? string.Empty;
                if (path.Length == 0)
                    return;

                result = new ImageRequest(path, altBox.Text?.Trim() ?? string.Empty);
                window.Close();
            }));

        await window.ShowDialog(owner);
        return result;
    }
}
