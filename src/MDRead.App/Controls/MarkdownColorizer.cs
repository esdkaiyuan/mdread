using System.Text.RegularExpressions;
using Avalonia;
using MDRead.App.Services;
using Avalonia.Media;
using AvaloniaEdit.Document;
using AvaloniaEdit.Rendering;

namespace MDRead.App.Controls;

/// <summary>
/// Colours Markdown source the way the preview will read it: headings, emphasis,
/// code, links, quotes and list markers each get their own brush.
/// </summary>
/// <remarks>
/// AvaloniaEdit hands the colouriser one line at a time, but a fenced code block
/// spans lines. The fence table is therefore rebuilt once per document change
/// rather than once per line, which keeps a large file from being rescanned for
/// every visible line.
/// </remarks>
public sealed class MarkdownColorizer : DocumentColorizingTransformer
{
    private static readonly Regex HeadingPattern = new(@"^(\s{0,3})(#{1,6})(\s+)(.*)$",
        RegexOptions.Compiled | RegexOptions.CultureInvariant);

    private static readonly Regex QuotePattern = new(@"^(\s{0,3})(>+\s?)(.*)$",
        RegexOptions.Compiled | RegexOptions.CultureInvariant);

    private static readonly Regex BulletPattern = new(@"^(\s*)([-*+]|\d{1,9}[.)])(\s+)",
        RegexOptions.Compiled | RegexOptions.CultureInvariant);

    private static readonly Regex RulePattern = new(@"^\s{0,3}([-*_])(?:\s*\1){2,}\s*$",
        RegexOptions.Compiled | RegexOptions.CultureInvariant);

    private static readonly Regex FencePattern = new(@"^\s{0,3}(```+|~~~+)",
        RegexOptions.Compiled | RegexOptions.CultureInvariant);

    private static readonly Regex InlineCodePattern = new(@"`[^`]+`",
        RegexOptions.Compiled | RegexOptions.CultureInvariant);

    private static readonly Regex LinkPattern = new(@"!?\[[^\]]*\]\([^)]*\)",
        RegexOptions.Compiled | RegexOptions.CultureInvariant);

    private static readonly Regex BoldPattern = new(@"(\*\*|__)(?=\S).+?(?<=\S)\1",
        RegexOptions.Compiled | RegexOptions.CultureInvariant);

    private static readonly Regex ItalicPattern = new(@"(?<![\*_])(\*|_)(?=[^\s\*_]).+?(?<=[^\s\*_])\1(?![\*_])",
        RegexOptions.Compiled | RegexOptions.CultureInvariant);

    private static readonly Regex StrikePattern = new(@"~~(?=\S).+?(?<=\S)~~",
        RegexOptions.Compiled | RegexOptions.CultureInvariant);

    private readonly List<(int First, int Last)> _fences = [];

    private TextDocument? _document;

    private IBrush _heading = Brushes.SteelBlue;
    private IBrush _emphasis = Brushes.Purple;
    private IBrush _code = Brushes.OrangeRed;
    private IBrush _link = Brushes.RoyalBlue;
    private IBrush _quote = Brushes.Gray;
    private IBrush _listMarker = Brushes.SeaGreen;
    private IBrush _fence = Brushes.DimGray;
    private IBrush _marker = Brushes.Gray;

    public MarkdownColorizer()
    {
        ApplyTheme();
    }

    /// <summary>
    /// Starts tracking a document. The fence table follows every edit from then on.
    /// </summary>
    public void Attach(TextDocument document)
    {
        if (_document is not null)
            _document.Changed -= OnDocumentChanged;

        _document = document;
        _document.Changed += OnDocumentChanged;
        RebuildFences();
    }

    private void OnDocumentChanged(object? sender, DocumentChangeEventArgs e) => RebuildFences();

    /// <summary>Re-reads the palette after a theme switch.</summary>
    public void ApplyTheme()
    {
        IBrush Lookup(string key, Color fallback) => ThemeResources.Brush(key, fallback);

        // Greys all the way down: the source view is the same document as the
        // preview, and a colour here that is missing over there would make the
        // two panes disagree about the same file.
        _heading = Lookup("MdHeading", Color.FromRgb(0x16, 0x16, 0x16));
        _emphasis = Lookup("MdEmphasis", Color.FromRgb(0x16, 0x16, 0x16));
        _code = Lookup("MdCode", Color.FromRgb(0x2B, 0x2B, 0x2B));
        _link = Lookup("MdLink", Color.FromRgb(0x16, 0x16, 0x16));
        _quote = Lookup("MdQuote", Color.FromRgb(0x6B, 0x6B, 0x6B));
        _listMarker = Lookup("MdListMarker", Color.FromRgb(0x6B, 0x6B, 0x6B));
        _fence = Lookup("MdFence", Color.FromRgb(0x8C, 0x8C, 0x8C));
        _marker = Lookup("MdMarker", Color.FromRgb(0xA3, 0xA3, 0xA3));
    }

    protected override void ColorizeLine(DocumentLine line)
    {
        var text = CurrentContext.Document.GetText(line);
        if (text.Length == 0)
            return;

        if (IsInsideFence(line.LineNumber) || FencePattern.IsMatch(text))
        {
            Paint(line, line.Offset, line.EndOffset, _fence);
            return;
        }

        if (RulePattern.IsMatch(text))
        {
            Paint(line, line.Offset, line.EndOffset, _fence);
            return;
        }

        var heading = HeadingPattern.Match(text);
        if (heading.Success)
        {
            var markerEnd = line.Offset + heading.Groups[1].Length + heading.Groups[2].Length;
            Paint(line, line.Offset, markerEnd, _marker);
            Paint(line, markerEnd, line.EndOffset, _heading);
            return;
        }

        var quote = QuotePattern.Match(text);
        if (quote.Success)
        {
            var markerEnd = line.Offset + quote.Groups[1].Length + quote.Groups[2].Length;
            Paint(line, line.Offset, markerEnd, _marker);
            Paint(line, markerEnd, line.EndOffset, _quote);
            return;
        }

        var bullet = BulletPattern.Match(text);
        if (bullet.Success)
        {
            var markerStart = line.Offset + bullet.Groups[1].Length;
            Paint(line, markerStart, markerStart + bullet.Groups[2].Length, _listMarker);
        }

        ColorizeInline(line, text);
    }

    private void ColorizeInline(DocumentLine line, string text)
    {
        PaintMatches(line, text, LinkPattern, _link);
        PaintMatches(line, text, InlineCodePattern, _code);
        PaintMatches(line, text, BoldPattern, _emphasis);
        PaintMatches(line, text, StrikePattern, _marker);
        PaintMatches(line, text, ItalicPattern, _emphasis);
    }

    private void PaintMatches(DocumentLine line, string text, Regex pattern, IBrush brush)
    {
        foreach (Match match in pattern.Matches(text))
            Paint(line, line.Offset + match.Index, line.Offset + match.Index + match.Length, brush);
    }

    private void Paint(DocumentLine line, int start, int end, IBrush brush)
    {
        start = Math.Max(start, line.Offset);
        end = Math.Min(end, line.EndOffset);
        if (end <= start)
            return;

        ChangeLinePart(start, end, element => element.TextRunProperties.SetForegroundBrush(brush));
    }

    private bool IsInsideFence(int lineNumber)
    {
        foreach (var (first, last) in _fences)
        {
            if (lineNumber > first && lineNumber < last)
                return true;
        }

        return false;
    }

    /// <summary>One pass over the text, recording the line span of each fenced block.</summary>
    private void RebuildFences()
    {
        _fences.Clear();
        if (_document is null)
            return;

        var text = _document.Text;
        var openLine = 0;
        var openMarker = string.Empty;

        var line = 1;
        var index = 0;
        while (index <= text.Length)
        {
            var next = text.IndexOf('\n', index);
            var end = next < 0 ? text.Length : next;
            var span = text.AsSpan(index, end - index).TrimEnd('\r');
            var trimmed = span.TrimStart();

            if (openLine == 0)
            {
                if (FencePattern.IsMatch(trimmed.ToString()))
                {
                    openMarker = trimmed[..3].ToString();
                    openLine = line;
                }
            }
            else if (trimmed.StartsWith(openMarker, StringComparison.Ordinal))
            {
                _fences.Add((openLine, line));
                openLine = 0;
            }

            if (next < 0)
                break;

            index = next + 1;
            line++;
        }

        // An unterminated fence runs to the end of the document, which is how the
        // preview reads it as well.
        if (openLine > 0)
            _fences.Add((openLine, line + 1));
    }
}
