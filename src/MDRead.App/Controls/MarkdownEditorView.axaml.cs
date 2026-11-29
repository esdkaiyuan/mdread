using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Markup.Xaml;
using Avalonia.Media;
using AvaloniaEdit;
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
    }

    /// <summary>Raised whenever the caret or selection moves.</summary>
    public event EventHandler? CaretMoved;

    /// <summary>Raised after the user typed, never while a document is being loaded.</summary>
    public event EventHandler? TextEdited;

    public MarkdownDocument? Document => _document;

    public TextEditor InnerEditor => Editor;

    public int CaretLine => Editor.TextArea.Caret.Line;

    public int CaretColumn => Editor.TextArea.Caret.Column;

    public int SelectionLength => Editor.SelectionLength;

    public string SelectedText => Editor.SelectedText;

    /// <summary>Points the editor at a document, replacing whatever it showed.</summary>
    public void Attach(MarkdownDocument? document)
    {
        _document = document;
        _syncing = true;
        try
        {
            Editor.Text = document?.Text ?? string.Empty;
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
        Editor.TextArea.TextView.Redraw();
    }

    public void FocusEditor() => Editor.Focus();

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
            return;
        }

        var selected = document.GetText(start, length);
        document.Replace(start, length, left + selected + right);
        Editor.Select(start + left.Length, selected.Length);
    }

    /// <summary>Turns each selected line into (or out of) a list or quote.</summary>
    public void ToggleLinePrefix(string prefix)
    {
        var document = Editor.Document;
        var selectionEnd = Math.Min(Editor.SelectionStart + Editor.SelectionLength, document.TextLength);
        var first = document.GetLineByOffset(Editor.SelectionStart);
        var last = document.GetLineByOffset(selectionEnd);

        // Toggling off only when every line already carries the prefix keeps the
        // command predictable: mixed selections become uniform.
        var allPrefixed = true;
        for (var line = first; line is not null && line.LineNumber <= last.LineNumber; line = line.NextLine)
        {
            var text = document.GetText(line);
            if (!text.TrimStart().StartsWith(prefix.Trim(), StringComparison.Ordinal))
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
                    var trimmed = text.TrimStart();
                    var cut = trimmed.StartsWith(prefix.Trim(), StringComparison.Ordinal)
                        ? prefix.Trim().Length
                        : 0;
                    if (cut > 0)
                        document.Replace(line.Offset + indent, cut, string.Empty);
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

    /// <summary>Replaces an offset range and returns the new caret position.</summary>
    public void ReplaceRange(int start, int length, string replacement, bool selectResult = false)
    {
        Editor.Document.Replace(start, Math.Clamp(length, 0, Editor.Document.TextLength - start), replacement);
        Editor.CaretOffset = start + (selectResult ? 0 : replacement.Length);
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

        var match = System.Text.RegularExpressions.Regex.Match(text, @"^(\s*)([-*+]|\d+[.)])(\s+)(.*)$");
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
