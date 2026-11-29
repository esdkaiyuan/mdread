using Avalonia.Controls;
using Avalonia.Markup.Xaml;
using MDRead.App.Localization;
using MDRead.Core.Documents;
using MDRead.Core.Settings;

namespace MDRead.App.Views;

/// <summary>
/// The bottom strip: caret position, document size, save state, and the three
/// buttons that change how the document is stored.
/// </summary>
public partial class StatusBarView : UserControl
{
    private int _line = 1;
    private int _column = 1;
    private int _words;
    private int _characters;
    private TextEncodingInfo _encoding = TextEncodingInfo.Utf8;
    private LineEnding _lineEnding = LineEnding.Lf;
    private ViewMode _viewMode = ViewMode.SplitVertical;
    private string? _documentName;
    private bool _modified;

    public StatusBarView()
    {
        InitializeComponent();

        EncodingButton.Click += (_, _) => EncodingButtonClicked?.Invoke(this, EventArgs.Empty);
        LineEndingButton.Click += (_, _) => LineEndingButtonClicked?.Invoke(this, EventArgs.Empty);
        ViewModeButton.Click += (_, _) => ViewModeButtonClicked?.Invoke(this, EventArgs.Empty);

        UpdateText();
    }

    public event EventHandler? EncodingButtonClicked;

    public event EventHandler? LineEndingButtonClicked;

    public event EventHandler? ViewModeButtonClicked;

    public void SetCaret(int line, int column)
    {
        _line = line;
        _column = column;
        UpdateText();
    }

    public void SetCounts(int words, int characters)
    {
        _words = words;
        _characters = characters;
        UpdateText();
    }

    public void SetDocument(string? name, TextEncodingInfo encoding, LineEnding lineEnding, bool modified)
    {
        _documentName = name;
        _modified = modified;
        _encoding = encoding;
        _lineEnding = lineEnding;
        UpdateText();
    }

    public void SetViewMode(ViewMode mode)
    {
        _viewMode = mode;
        UpdateText();
    }

    /// <summary>Re-reads labels after a language switch.</summary>
    public void Rebuild() => UpdateText();

    private void UpdateText()
    {
        PositionText.Text = $"{Localizer.T("Status.Line")} {_line}, {Localizer.T("Status.Column")} {_column}";
        CountText.Text = $"{_words:N0} {Localizer.T("Status.Words")} · {_characters:N0} {Localizer.T("Status.Chars")}";

        StateText.Text = _documentName is null
            ? string.Empty
            : _modified
                ? $"{_documentName} · {Localizer.T("Status.Modified")}"
                : $"{_documentName} · {Localizer.T("Status.Saved")}";

        StateText.Foreground = Avalonia.Application.Current?.FindResource("AppTextMuted")
                                   as Avalonia.Media.IBrush
                               ?? Avalonia.Media.Brushes.Gray;

        EncodingButton.Content = _encoding.Name;
        EncodingButton.IsEnabled = _documentName is not null;
        ToolTip.SetTip(EncodingButton, _encoding.Name);

        LineEndingButton.Content = _lineEnding switch
        {
            LineEnding.CrLf => "CRLF",
            LineEnding.Cr => "CR",
            _ => "LF",
        };
        LineEndingButton.IsEnabled = _documentName is not null;

        ViewModeButton.Content = _viewMode switch
        {
            ViewMode.Editor => Localizer.T("Btn.EditorOnly"),
            ViewMode.Preview => Localizer.T("Btn.PreviewOnly"),
            ViewMode.SplitHorizontal => Localizer.T("Btn.Split"),
            _ => Localizer.T("Btn.Split"),
        };

    }
}
