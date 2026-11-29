using Avalonia;
using Avalonia.Controls;
using Avalonia.Layout;
using Avalonia.Media;
using MDRead.App.Services;

namespace MDRead.App.Dialogs;

/// <summary>One button in a dialog's footer.</summary>
public sealed record DialogButton(string Label, string? Result = null, bool IsDefault = false, bool IsAccent = false);

/// <summary>
/// Shared dialog chrome: a titled card, a content area and a right-aligned button
/// row.
/// </summary>
/// <remarks>
/// Built in code rather than per-dialog XAML so every dialog inherits the same
/// spacing, the same footer and the same behaviour on Escape. Nothing here
/// decides whether the result is a window or an overlay — that belongs to
/// <see cref="DialogHost"/>, and it is what makes the phone build work.
/// </remarks>
public static class DialogKit
{
    public static DialogCard CreateFrame(string title, out StackPanel content, double width = 460)
    {
        var card = new DialogCard(title, width);
        content = card.Content;
        return card;
    }

    /// <summary>Builds the footer and returns the row so the caller can add buttons.</summary>
    public static StackPanel CreateFooter(DialogCard card)
    {
        var footer = new StackPanel
        {
            Orientation = Orientation.Horizontal,
            HorizontalAlignment = HorizontalAlignment.Right,
            Spacing = 8,
        };

        // Space between the body and the buttons, set once here so no dialog has
        // to remember it.
        card.Content.Margin = new Thickness(0, 0, 0, 16);
        card.Footer = footer;
        return footer;
    }

    public static Button FooterButton(DialogButton spec, DialogCard card, Action<object?> close)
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
    public static async Task<string?> AskAsync(DialogHost host, string title, string message,
                                               params DialogButton[] buttons)
    {
        if (buttons.Length == 0)
            buttons = [new DialogButton("OK", "ok", IsDefault: true, IsAccent: true)];

        var card = CreateFrame(title, out var content);
        var footer = CreateFooter(card);

        content.Children.Add(new TextBlock
        {
            Text = message,
            TextWrapping = TextWrapping.Wrap,
            Foreground = ThemeResources.Brush("AppText", Color.FromRgb(0x1F, 0x23, 0x28)),
        });

        foreach (var spec in buttons)
            footer.Children.Add(FooterButton(spec, card, card.Close));

        var result = await host.ShowAsync(card);
        return result as string;
    }

    /// <summary>A label/value row, used by the settings and export dialogs.</summary>
    /// <remarks>
    /// The editor is stretched into the value column and carries no minimum of
    /// its own. A minimum wider than the column is not clamped on a narrow
    /// screen: Avalonia centres the overflow, so the field slides left and paints
    /// over its label. The card's width is what keeps a field wide enough.
    /// </remarks>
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
            Foreground = ThemeResources.Brush("AppTextMuted", Color.FromRgb(0x65, 0x6D, 0x76)),
        };

        // Combos and boxes size to their content unless told otherwise, which
        // leaves a form with a ragged right edge. One rule here keeps every row
        // the same width, on a phone and on a desktop.
        editor.HorizontalAlignment = HorizontalAlignment.Stretch;

        Grid.SetColumn(text, 0);
        Grid.SetColumn(editor, 1);
        grid.Children.Add(text);
        grid.Children.Add(editor);
        return grid;
    }
}
