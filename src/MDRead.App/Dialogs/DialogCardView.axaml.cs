using Avalonia;
using Avalonia.Controls;
using Avalonia.LogicalTree;
using Avalonia.Markup.Xaml;
using Avalonia.Media;
using MDRead.App.Controls;
using MDRead.App.Services;

namespace MDRead.App.Dialogs;

/// <summary>
/// Hosts a <see cref="DialogCard"/>'s pieces as a centred card. Used where there
/// is no second window to open, and by the screenshot harness to check the phone
/// layout on a desktop.
/// </summary>
public partial class DialogCardView : UserControl
{
    public DialogCardView()
    {
        InitializeComponent();

        // Drawn, like every other mark in the app: the character U+00D7 is
        // rendered by whichever face the system picks for it, and the result is
        // not the same weight as the drawn gear beside it.
        CloseButton.Content = Icons.Mark(Icons.Cross(), size: 11);

        CloseButton.Click += (_, _) => CloseRequested?.Invoke(this, EventArgs.Empty);

        ApplyShadow();

        // The shadow is the one part of the card that cannot be a DynamicResource,
        // so it is re-resolved when the theme changes.
        if (Application.Current is { } app)
            app.ActualThemeVariantChanged += (_, _) => ApplyShadow();
    }

    /// <summary>
    /// The card's only soft edge. It comes from the palette rather than a hex
    /// value, so the dark theme can deepen it instead of leaving a black shadow
    /// on a black background.
    /// </summary>
    private void ApplyShadow()
    {
        CardBorder.BoxShadow = new BoxShadows(new BoxShadow
        {
            OffsetX = 0,
            OffsetY = 10,
            Blur = 30,
            Spread = 0,
            Color = ThemeResources.Color("AppShadow", Color.FromArgb(0x40, 0, 0, 0)),
        });
    }

    public string Title
    {
        set
        {
            TitleText.Text = value;
            TitleRow.IsVisible = ShowTitle && !string.IsNullOrEmpty(value);
        }
    }

    /// <summary>
    /// Whether the card draws its own title. A desktop window already has one
    /// in its title bar, so the card leaves it out there; a phone has no title
    /// bar and needs the card to carry it.
    /// </summary>
    public bool ShowTitle { get; set; } = true;

    public Control? Body
    {
        set
        {
            if (value is not null)
                BodyHost.Content = value;
        }
    }

    public Control? Footer
    {
        set
        {
            if (value is null)
                return;

            FooterHost.Content = value;
            FooterRow.IsVisible = true;
        }
    }

    /// <summary>Raised when the close button is pressed; the host decides what that means.</summary>
    public event EventHandler? CloseRequested;

    /// <summary>
    /// Puts the caret where a keyboard expects it: the first field, or the card
    /// itself when the dialog is only text. Escape and typing both need a target
    /// inside the card, otherwise the keystroke goes to the document behind it.
    /// </summary>
    public void FocusContent()
    {
        if (BodyHost.Content is Control body && FindInput(body) is { } input)
            input.Focus();
        else
            Focus();
    }

    private static Control? FindInput(Control root)
    {
        foreach (var child in root.GetLogicalChildren())
        {
            if (child is not Control control)
                continue;

            if (control is TextBox or ComboBox or NumericUpDown or ListBox or CheckBox)
                return control;

            if (FindInput(control) is { } nested)
                return nested;
        }

        return null;
    }
}
