using System.Text.RegularExpressions;
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Markup.Xaml;
using Avalonia.Media;
using AvaloniaEdit;
using MDRead.App.Services;
using MDRead.Core.Documents;
using MDRead.Core.Settings;

namespace MDRead.App.Controls;

/// <summary>
/// The source editor: AvaloniaEdit plus Markdown colouring and the editing
/// commands the ribbon invokes.
/// </summary>
public partial class MarkdownEditorView : UserControl
{
    private readonly MarkdownColorizer _colorizer = new();
    private MarkdownDocument? _document;
    private bool _syncing;

    public MarkdownEditorView()
    {
        InitializeComponent();

        _colorizer.Attach(Editor.Document);
        Editor.TextArea.TextView.LineTransformers.Add(_colorizer);
        Editor.Options.EnableHyperlinks = false;
        Editor.Options.EnableEmailHyperlinks = false;
        Editor.Options.HighlightCurrentLine = true;

        Editor.TextChanged += OnEditorTextChanged;
        Editor.TextArea.Caret.PositionChanged += (_, _) => CaretMoved?.Invoke(this, EventArgs.Empty);
        Editor.TextArea.TextEntered += OnTextEntered;
        Editor.AddHandler(KeyDownEvent, OnEditorKeyDown, Avalonia.Interactivity.RoutingStrategies.Tunnel);

        ApplyEditorTheme();
    }

    /// <summary>
    /// The editor draws its own furniture — the band that marks the line the
    /// caret is on, the line numbers — from a palette of its own, which is a
    /// pale green. In a grey interface that band is the only coloured thing on
    /// the page, so it is repainted here in the same greys as everything else.
    /// </summary>
    private void ApplyEditorTheme()
    {
        var view = Editor.TextArea.TextView;

        // The well that marks the current line.
        var band = ThemeResources.Brush("AppSurfaceAlt", Color.FromRgb(0xEC, 0xEC, 0xEC));
        view.CurrentLineBackground = band;

        // The rule the editor draws around that well. Left unset — or set to a
        // transparent brush, which it treats the same way — it falls back to
        // its own green outline, and that outline is drawn at the edges of the
        // band whether or not a pen was supplied. Drawing it in the band's own
        // colour puts the rule inside the well: the line reads as one soft
        // patch of grey, with no edge and no colour.
        view.CurrentLineBorder = new Pen(band, 1);

        Editor.LineNumbersForeground = ThemeResources.Brush("AppTextMuted", Color.FromRgb(0x6B, 0x6B, 0x6B));
    }

    /// <summary>Raised whenever the caret or selection moves.</summary>
    public event EventHandler? CaretMoved;

    /// <summary>Raised after the user typed, never while a document is being loaded.</summary>
    public event EventHandler? TextEdited;

    public MarkdownDocument? Document => _document;

    public TextEditor InnerEditor => Editor;

    public int CaretLine => Editor.TextArea.Caret.Line;

    public int CaretColumn => Editor.TextArea.Caret.Column;

    public string SelectedText => Editor.SelectedText;

    /// <summary>Points the editor at a document, replacing whatever it showed.</summary>
    public void Attach(MarkdownDocument? document)
    {
        _document = document;
        _syncing = true;
        try
        {
            // Setting Text swaps in a new TextDocument; the colouriser has to be
            // told, or it keeps listening to the one that was just discarded and
            // its fenced-code table goes stale from the first file onwards.
            Editor.Text = document?.Text ?? string.Empty;
            _colorizer.Attach(Editor.Document);
            Editor.Document.UndoStack.ClearAll();
            Editor.CaretOffset = 0;
        }
        finally
        {
            _syncing = false;
        }

        UpdatePlaceholder();
    }

    public void ApplySettings(AppSettings settings)
    {
        Editor.FontFamily = new FontFamily(settings.EditorFontFamily);
        Editor.FontSize = settings.EditorFontSize;
        Editor.ShowLineNumbers = settings.ShowLineNumbers;
        Editor.WordWrap = settings.WordWrap;
        Editor.Options.ConvertTabsToSpaces = true;
        Editor.Options.IndentationSize = Math.Max(1, settings.TabWidth);
    }

    /// <summary>Re-reads syntax colours; call after a theme switch.</summary>
    public void RefreshTheme()
    {
        _colorizer.ApplyTheme();
        ApplyEditorTheme();
        Editor.TextArea.TextView.Redraw();
    }

    public void FocusEditor() => Editor.Focus();

    /// <summary>Sets the hint shown in an empty document, in the current language.</summary>
    public void SetPlaceholder(string text)
    {
        Placeholder.Text = text;
        UpdatePlaceholder();
    }

    public void ScrollToLine(int line)
    {
        if (line < 1 || line > Editor.Document.LineCount)
            return;

        var target = Editor.Document.GetLineByNumber(line);
        Editor.CaretOffset = target.Offset;
        Editor.ScrollToLine(line);
        Editor.TextArea.Caret.BringCaretToView();
    }

    public void SelectRange(int start, int length, bool focus = true)
    {
        var documentLength = Editor.Document.TextLength;
        start = Math.Clamp(start, 0, documentLength);
        length = Math.Clamp(length, 0, documentLength - start);

        Editor.Select(start, length);
        if (focus)
        {
            Editor.Focus();
            Editor.TextArea.Caret.BringCaretToView();
        }
    }

    /// <summary>
    /// Wraps the selection in <paramref name="left"/>/<paramref name="right"/>.
    /// With an empty selection the placeholder is inserted and selected, which is
    /// what makes the ribbon buttons usable without typing the syntax by hand.
    /// </summary>
    public void WrapSelection(string left, string right, string placeholder = "")
    {
        var document = Editor.Document;
        var start = Editor.SelectionStart;
        var length = Editor.SelectionLength;

        if (length == 0)
        {
            var inserted = left + placeholder + right;
            document.Insert(start, inserted);
            Editor.Select(start + left.Length, placeholder.Length);
        }
        else
        {
            var selected = document.GetText(start, length);
            document.Replace(start, length, left + selected + right);
            Editor.Select(start + left.Length, selected.Length);
        }

        // The ribbon button that invoked this took the focus; typing the bolded
        // word immediately afterwards has to land in the editor.
        Editor.Focus();
    }

    /// <summary>
    /// What a prefix command recognises when it tries to remove itself. Toggling
    /// off has to work on "3." as well as "1.", and on "☑" as well as "- [ ]",
    /// otherwise the button only works on the line it inserted itself.
    /// </summary>
    private static readonly Dictionary<string, Regex> PrefixMatchers = new(StringComparer.Ordinal)
    {
        ["- "] = new(@"^[-*+]\s+", RegexOptions.Compiled),
        ["1. "] = new(@"^\d{1,9}[.)]\s+", RegexOptions.Compiled),
        ["- [ ] "] = new(@"^[-*+]\s+\[[ xX]\]\s+", RegexOptions.Compiled),
        ["> "] = new(@"^>\s?", RegexOptions.Compiled),
    };

    /// <summary>Turns each selected line into (or out of) a list or quote.</summary>
    public void ToggleLinePrefix(string prefix)
    {
        var matcher = PrefixMatchers.TryGetValue(prefix, out var known)
            ? known
            : new Regex(Regex.Escape(prefix), RegexOptions.None);

        var document = Editor.Document;
        var selectionEnd = Math.Min(Editor.SelectionStart + Editor.SelectionLength, document.TextLength);
        var first = document.GetLineByOffset(Editor.SelectionStart);
        var last = document.GetLineByOffset(selectionEnd);

        // Toggling off only when every line already carries the prefix keeps the
        // command predictable: mixed selections become uniform.
        var allPrefixed = true;
        for (var line = first; line is not null && line.LineNumber <= last.LineNumber; line = line.NextLine)
        {
            if (!matcher.IsMatch(document.GetText(line).TrimStart()))
            {
                allPrefixed = false;
                break;
            }
        }

        document.BeginUpdate();
        try
        {
            for (var line = first; line is not null && line.LineNumber <= last.LineNumber; line = line.NextLine)
            {
                var text = document.GetText(line);
                var indent = text.Length - text.TrimStart().Length;
                if (allPrefixed)
                {
                    var match = matcher.Match(text.TrimStart());
                    if (match.Success)
                        document.Replace(line.Offset + indent, match.Length, string.Empty);
                }
                else
                {
                    document.Insert(line.Offset + indent, prefix);
                }
            }
        }
        finally
        {
            document.EndUpdate();
        }

        Editor.Focus();
    }

    /// <summary>Makes the selection a heading, replacing any existing level.</summary>
    public void SetHeadingLevel(int level)
    {
        var document = Editor.Document;
        var line = document.GetLineByOffset(Editor.SelectionStart);
        var text = document.GetText(line);
        var trimmed = text.TrimStart();
        var indent = text.Length - trimmed.Length;

        var existing = 0;
        while (existing < trimmed.Length && trimmed[existing] == '#')
            existing++;

        var hasHeading = existing is > 0 and <= 6 && existing < trimmed.Length && trimmed[existing] == ' ';
        var rest = hasHeading ? trimmed[(existing + 1)..].TrimStart() : trimmed;
        var replacement = level <= 0 ? rest : new string('#', Math.Clamp(level, 1, 6)) + " " + rest;

        document.Replace(line.Offset + indent, text.Length - indent, replacement);
        Editor.CaretOffset = line.Offset + indent + replacement.Length;
        Editor.Focus();
    }

    public void InsertText(string text)
    {
        var start = Editor.SelectionStart;
        if (Editor.SelectionLength > 0)
            Editor.Document.Replace(start, Editor.SelectionLength, text);
        else
            Editor.Document.Insert(start, text);

        Editor.CaretOffset = start + text.Length;
        Editor.Focus();
    }

    /// <summary>
    /// Inserts a block of text that has to sit on lines of its own.
    /// </summary>
    /// <remarks>
    /// A table dropped into the middle of a sentence breaks the sentence in
    /// two. A block that starts at the beginning of a line needs nothing added
    /// in front of it, and one that starts in the middle of a line needs a
    /// break first.
    /// </remarks>
    public void InsertBlock(string text)
    {
        var start = Editor.SelectionStart;
        var needsBreak = start > 0 && Editor.Document.GetText(start - 1, 1) != "\n";

        InsertText((needsBreak ? "\n" : string.Empty) + text);
    }

    public void Undo() => Editor.Undo();

    public void Redo() => Editor.Redo();

    public void Cut() => Editor.Cut();

    public void Copy() => Editor.Copy();

    public void Paste()
    {
        if (!Editor.CanPaste)
            return;

        Editor.Paste();
    }

    private void OnEditorTextChanged(object? sender, EventArgs e)
    {
        UpdatePlaceholder();

        if (_syncing || _document is null)
            return;

        _document.Text = Editor.Text;
        TextEdited?.Invoke(this, EventArgs.Empty);
    }

    /// <summary>Keeps list markers going when Enter is pressed inside a list.</summary>
    private void OnEditorKeyDown(object? sender, KeyEventArgs e)
    {
        if (e.Key != Key.Enter || e.KeyModifiers.HasFlag(KeyModifiers.Shift))
            return;

        if (Editor.SelectionLength > 0)
            return;

        var line = Editor.Document.GetLineByOffset(Editor.CaretOffset);
        var text = Editor.Document.GetText(line);

        // Only act when the caret is at the end of the line, otherwise Enter must
        // simply split the line.
        if (Editor.CaretOffset - line.Offset < text.Length)
            return;

        var match = Regex.Match(text, @"^(\s*)([-*+]|\d+[.)])(\s+)(.*)$");
        if (!match.Success)
            return;

        var body = match.Groups[4].Value.Trim();
        var indent = match.Groups[1].Value;

        if (body.Length == 0)
        {
            // Enter on an empty list item ends the list instead of adding another.
            Editor.Document.Replace(line.Offset, text.Length, string.Empty);
            Editor.CaretOffset = line.Offset;
            e.Handled = true;
            return;
        }

        var marker = match.Groups[2].Value;
        if (char.IsDigit(marker[0]) && int.TryParse(marker.TrimEnd('.', ')'), out var number))
            marker = (number + 1) + marker[^1].ToString();

        Editor.Document.Insert(Editor.CaretOffset, "\n" + indent + marker + " ");
        e.Handled = true;
    }

    /// <summary>Expands a tab to the configured width instead of leaving a literal tab.</summary>
    private void OnTextEntered(object? sender, TextInputEventArgs e)
    {
        if (e.Text != "\t")
            return;

        e.Handled = true;
        var width = Math.Max(1, Editor.Options.IndentationSize);
        var column = Editor.TextArea.Caret.Column - 1;
        var spaces = width - (column % width);
        InsertText(new string(' ', spaces));
    }

    private void UpdatePlaceholder()
    {
        var empty = Editor.Document.TextLength == 0;
        Placeholder.IsVisible = empty && _document is not null;
    }
}
