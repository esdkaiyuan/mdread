using Avalonia;
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Layout;
using Avalonia.Media;

namespace MDRead.App.Dialogs;

/// <summary>One button in a dialog's footer.</summary>
public sealed record DialogButton(string Label, string? Result = null, bool IsDefault = false, bool IsAccent = false);

/// <summary>
/// Shared dialog chrome: a titled card, a content area and a right-aligned button
/// row.
/// </summary>
/// <remarks>
/// Built in code rather than per-dialog XAML so every dialog inherits the same
/// spacing, the same footer and the same behaviour on Escape.
/// </remarks>
public static class DialogKit
{
    public static Window CreateFrame(string title, out StackPanel content, double width = 460)
    {
        content = new StackPanel { Spacing = 14 };

        var root = new DockPanel { Margin = new Thickness(22, 18, 22, 16) };
        var body = content;
        root.Children.Add(body);

        var window = new Window
        {
            Title = title,
            Width = width,
            SizeToContent = SizeToContent.Height,
            CanResize = false,
            WindowStartupLocation = WindowStartupLocation.CenterOwner,
            Background = Application.Current?.FindResource("AppBackground") as IBrush,
            Content = root,
        };

        // Every dialog can be dismissed with Escape, whether or not it has a
        // Cancel button to click.
        window.KeyDown += (_, e) =>
        {
            if (e.Key != Key.Escape)
                return;

            e.Handled = true;
            window.Close();
        };

        return window;
    }

    /// <summary>Builds the footer and returns the row so the caller can add buttons.</summary>
    public static StackPanel CreateFooter(Window window)
    {
        if (window.Content is not DockPanel root)
            throw new InvalidOperationException("Dialog frame expected a DockPanel root.");

        var footer = new StackPanel
        {
            Orientation = Orientation.Horizontal,
            HorizontalAlignment = HorizontalAlignment.Right,
            Spacing = 8,
        };

        if (root.Children.Count > 0 && root.Children[0] is Control body)
            body.Margin = new Thickness(0, 0, 0, 16);

        DockPanel.SetDock(footer, Dock.Bottom);
        root.Children.Add(footer);
        return footer;
    }

    public static Button FooterButton(DialogButton spec, Window window, Action<object?> close)
    {
        var button = new Button
        {
            Content = spec.Label,
            MinWidth = 84,
            HorizontalContentAlignment = HorizontalAlignment.Center,
        };

        if (spec.IsAccent)
            button.Classes.Add("accent");

        if (spec.IsDefault)
            button.IsDefault = true;

        button.Click += (_, _) => close(spec.Result);
        return button;
    }

    /// <summary>
    /// Shows a message with the given buttons and returns the chosen result, or
    /// null when the dialog was dismissed.
    /// </summary>
    public static async Task<string?> AskAsync(Window owner, string title, string message,
                                               params DialogButton[] buttons)
    {
        if (buttons.Length == 0)
            buttons = [new DialogButton("OK", "ok", IsDefault: true, IsAccent: true)];

        var window = CreateFrame(title, out var content);
        var footer = CreateFooter(window);

        content.Children.Add(new TextBlock
        {
            Text = message,
            TextWrapping = TextWrapping.Wrap,
            Foreground = Application.Current?.FindResource("AppText") as IBrush,
        });

        object? result = null;
        foreach (var spec in buttons)
            footer.Children.Add(FooterButton(spec, window, value =>
            {
                result = value;
                window.Close();
            }));

        if (owner.IsVisible)
            await window.ShowDialog(owner);
        else
            window.Show();

        return result as string;
    }

    /// <summary>A label/value row, used by the settings and export dialogs.</summary>
    public static Grid Field(string label, Control editor, double labelWidth = 110)
    {
        var grid = new Grid
        {
            ColumnDefinitions = new ColumnDefinitions($"{labelWidth},*"),
        };

        var text = new TextBlock
        {
            Text = label,
            VerticalAlignment = VerticalAlignment.Center,
            Foreground = Application.Current?.FindResource("AppTextMuted") as IBrush,
        };

        Grid.SetColumn(text, 0);
        Grid.SetColumn(editor, 1);
        grid.Children.Add(text);
        grid.Children.Add(editor);
        return grid;
    }

    public static TextBox PathField(string value, out Button browse)
    {
        var box = new TextBox { Text = value, MinWidth = 260 };
        browse = new Button { Content = "…", MinWidth = 34 };
        return box;
    }
}
