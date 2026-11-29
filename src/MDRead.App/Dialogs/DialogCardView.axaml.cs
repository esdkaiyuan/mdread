using Avalonia.Controls;
using Avalonia.LogicalTree;
using Avalonia.Markup.Xaml;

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

        CloseButton.Click += (_, _) => CloseRequested?.Invoke(this, EventArgs.Empty);
    }

    public string Title
    {
        set
        {
            TitleText.Text = value;
            TitleRow.IsVisible = !string.IsNullOrEmpty(value);
        }
    }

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
            FooterHost.IsVisible = true;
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
