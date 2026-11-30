using Avalonia;
using Avalonia.Controls;
using Avalonia.Layout;
using Avalonia.Media;
using MDRead.App.Localization;
using MDRead.App.Services;

namespace MDRead.App.Dialogs;

/// <summary>One button in a dialog's footer.</summary>
public sealed record DialogButton(string Label, string? Result = null, bool IsDefault = false,
                                  bool IsAccent = false, bool IsDanger = false);

/// <summary>
/// Shared dialog chrome: a titled card, a content area and a right-aligned button
/// row.
/// </summary>
/// <remarks>
/// Built in code rather than per-dialog XAML so every dialog inherits the same
/// spacing, the same footer and the same behaviour on Escape. Nothing here
/// decides whether the result is a window or an overlay — that belongs to
/// <see cref="DialogHost"/>, and it is what makes the phone build work.
///
/// The widths and the label column are constants for the same reason the card
/// is: a form in one dialog has to line up with a form in the next, or the
/// dialogs stop reading as one set of windows.
/// </remarks>
public static class DialogKit
{
    /// <summary>A dialog with one column of short values.</summary>
    public const double WidthSmall = 360;

    /// <summary>The default: a form with a label column.</summary>
    public const double WidthMedium = 460;

    /// <summary>A dialog with a path field or a long list in it.</summary>
    public const double WidthWide = 540;

    /// <summary>The label column every form uses.</summary>
    public const double LabelWidth = 112;

    public static DialogCard CreateFrame(string title, out StackPanel content, double width = WidthMedium)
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
            button.Classes.Add("primary");

        // A destructive action is outlined rather than filled. Nothing in this
        // app is red, so the shape of the button is what says "this one throws
        // something away".
        if (spec.IsDanger)
            button.Classes.Add("danger");

        if (spec.IsDefault)
            button.IsDefault = true;

        button.Click += (_, _) => close(spec.Result);
        return button;
    }

    /// <summary>
    /// The two buttons every form ends with: cancel first, then the one that
    /// confirms. Written once so the order and the treatment never drift apart
    /// between dialogs.
    /// </summary>
    public static void AddStandardFooter(DialogCard card, string confirmLabel,
                                         Action<object?> confirm)
    {
        var footer = CreateFooter(card);
        footer.Children.Add(FooterButton(
            new DialogButton(Localizer.T("Dlg.Cancel"), null), card, card.Close));
        footer.Children.Add(FooterButton(
            new DialogButton(confirmLabel, "ok", IsDefault: true, IsAccent: true), card, confirm));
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

        content.Children.Add(Body(message));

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
    public static Grid Field(string label, Control editor, double labelWidth = LabelWidth)
    {
        var grid = new Grid
        {
            ColumnDefinitions = new ColumnDefinitions($"{labelWidth},*"),
        };

        var text = new TextBlock
        {
            Text = label,
            VerticalAlignment = VerticalAlignment.Center,
            Foreground = ThemeResources.Brush("AppTextMuted", Color.FromRgb(0x6B, 0x6B, 0x6B)),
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

    /// <summary>
    /// A heading between groups of fields. It is darker than the labels under
    /// it, so the eye can tell a section from a field without reading both.
    /// </summary>
    public static TextBlock Section(string text) => new()
    {
        Text = text,
        FontSize = 11,
        FontWeight = FontWeight.SemiBold,
        Foreground = ThemeResources.Brush("AppText", Color.FromRgb(0x16, 0x16, 0x16)),
        Margin = new Thickness(0, 6, 0, 0),
    };

    /// <summary>The first heading in a dialog: no gap above it.</summary>
    public static TextBlock FirstSection(string text)
    {
        var block = Section(text);
        block.Margin = new Thickness(0, 0, 0, 0);
        return block;
    }

    /// <summary>Running text in a dialog body.</summary>
    public static TextBlock Body(string text) => new()
    {
        Text = text,
        TextWrapping = TextWrapping.Wrap,
        Foreground = ThemeResources.Brush("AppText", Color.FromRgb(0x16, 0x16, 0x16)),
    };

    /// <summary>A short note under a form, in the muted grey.</summary>
    public static TextBlock Hint(string text) => new()
    {
        Text = text,
        Classes = { "caption" },
        TextWrapping = TextWrapping.Wrap,
    };
}
