using Avalonia;
using Avalonia.Controls;
using Avalonia.Controls.Documents;
using Avalonia.Layout;
using Avalonia.Media;
using Avalonia.Media.Imaging;
using Markdig.Extensions.Tables;
using Markdig.Extensions.TaskLists;
using Markdig.Syntax;
using Markdig.Syntax.Inlines;
using MDRead.App.Services;
using MDRead.Core.Export;

namespace MDRead.App.Controls;

/// <summary>The colours a rendered document needs, resolved once per render.</summary>
public sealed record MarkdownPalette(
    IBrush Text,
    IBrush Muted,
    IBrush Accent,
    IBrush Border,
    IBrush Surface,
    IBrush CodeText,
    IBrush QuoteBar,
    IBrush OnAccent)
{
    public static MarkdownPalette FromResources()
    {
        IBrush Get(string key, Color fallback) => ThemeResources.Brush(key, fallback);

        // A document has no colour of its own. Structure comes from weight,
        // size, an underline and a tinted well, so the text can stay ink.
        return new MarkdownPalette(
            Text: Get("AppText", Color.FromRgb(0x16, 0x16, 0x16)),
            Muted: Get("AppTextMuted", Color.FromRgb(0x6B, 0x6B, 0x6B)),
            Accent: Get("AppText", Color.FromRgb(0x16, 0x16, 0x16)),
            Border: Get("AppBorder", Color.FromRgb(0xDC, 0xDC, 0xDC)),
            Surface: Get("AppCodeBg", Color.FromRgb(0xF0, 0xF0, 0xF0)),
            CodeText: Get("AppText", Color.FromRgb(0x16, 0x16, 0x16)),
            QuoteBar: Get("AppBorderStrong", Color.FromRgb(0xB8, 0xB8, 0xB8)),
            OnAccent: Get("AppBackground", Colors.White));
    }

    /// <summary>
    /// The same palette as <c>Themes/Tokens.axaml</c>, for output that is drawn
    /// outside the window — an exported PDF is white whichever theme the app is
    /// in, unless the caller asks for the dark one.
    /// </summary>
    public static MarkdownPalette Light { get; } = new(
        Text: new SolidColorBrush(Color.FromRgb(0x16, 0x16, 0x16)),
        Muted: new SolidColorBrush(Color.FromRgb(0x6B, 0x6B, 0x6B)),
        Accent: new SolidColorBrush(Color.FromRgb(0x16, 0x16, 0x16)),
        Border: new SolidColorBrush(Color.FromRgb(0xDC, 0xDC, 0xDC)),
        Surface: new SolidColorBrush(Color.FromRgb(0xF0, 0xF0, 0xF0)),
        CodeText: new SolidColorBrush(Color.FromRgb(0x16, 0x16, 0x16)),
        QuoteBar: new SolidColorBrush(Color.FromRgb(0xB8, 0xB8, 0xB8)),
        OnAccent: new SolidColorBrush(Colors.White));

    public static MarkdownPalette Dark { get; } = new(
        Text: new SolidColorBrush(Color.FromRgb(0xE6, 0xE6, 0xE6)),
        Muted: new SolidColorBrush(Color.FromRgb(0x9A, 0x9A, 0x9A)),
        Accent: new SolidColorBrush(Color.FromRgb(0xE6, 0xE6, 0xE6)),
        Border: new SolidColorBrush(Color.FromRgb(0x3A, 0x3A, 0x3A)),
        Surface: new SolidColorBrush(Color.FromRgb(0x29, 0x29, 0x29)),
        CodeText: new SolidColorBrush(Color.FromRgb(0xE6, 0xE6, 0xE6)),
        QuoteBar: new SolidColorBrush(Color.FromRgb(0x56, 0x56, 0x56)),
        OnAccent: new SolidColorBrush(Color.FromRgb(0x1B, 0x1B, 0x1B)));

    public static Color Background(ExportTheme theme) =>
        theme == ExportTheme.Dark ? Color.FromRgb(0x1B, 0x1B, 0x1B) : Colors.White;
}

/// <summary>
/// Everything one render needs: where relative paths resolve from, the brushes to
/// use, and the decoded images so the caller can release them afterwards.
/// </summary>
public sealed class RenderSession
{
    public RenderSession(string? baseDirectory, MarkdownPalette palette, bool forPrint = false)
    {
        BaseDirectory = baseDirectory;
        Palette = palette;
        ForPrint = forPrint;
    }

    public string? BaseDirectory { get; }

    public MarkdownPalette Palette { get; }

    /// <summary>
    /// True when the output is a page rather than a scrolling pane. Print has no
    /// scrollbars, so code that scrolled sideways on screen has to wrap instead
    /// of being cut off at the page edge.
    /// </summary>
    public bool ForPrint { get; }

    /// <summary>
    /// Decoded images, one per distinct file. The preview disposes these when it
    /// swaps in a newer render; without that, every keystroke would decode the
    /// document's images again and never release them.
    /// </summary>
    public List<Bitmap> Images { get; } = [];

    /// <summary>One decode per file, even when the document shows it twice.</summary>
    public Dictionary<string, Bitmap> Decoded { get; } = new(StringComparer.OrdinalIgnoreCase);
}

/// <summary>
/// Turns a Markdig tree into Avalonia controls.
/// </summary>
/// <remarks>
/// Rendering to native controls rather than to an embedded browser keeps the
/// preview identical on desktop and on Android/iOS, where shipping a web engine
/// is neither small nor cheap. Links open in the system browser, which is the one
/// thing a browser pane would have given us anyway.
/// </remarks>
public static class MarkdownRenderer
{
    private const string MonoFont = "Cascadia Mono, Consolas, Menlo, DejaVu Sans Mono, monospace";

    public static Control Render(Markdig.Syntax.MarkdownDocument document,
                                 string? baseDirectory,
                                 MarkdownPalette palette) =>
        Render(document, new RenderSession(baseDirectory, palette));

    public static Control Render(Markdig.Syntax.MarkdownDocument document, RenderSession session)
    {
        var stack = new StackPanel { Spacing = 0 };
        foreach (var block in document)
        {
            var control = RenderBlock(block, session);
            if (control is not null)
                stack.Children.Add(control);
        }

        return stack;
    }

    private static Control? RenderBlock(Block block, RenderSession session)
    {
        switch (block)
        {
            case HeadingBlock heading:
                return RenderHeading(heading, session);

            case ParagraphBlock paragraph:
                return RenderParagraph(paragraph, session);

            case ListBlock list:
                return RenderList(list, session);

            case QuoteBlock quote:
                return RenderQuote(quote, session);

            case FencedCodeBlock fenced:
                return RenderCodeBlock(fenced.Lines.ToString(), session);

            case CodeBlock code:
                return RenderCodeBlock(code.Lines.ToString(), session);

            case ThematicBreakBlock:
                return new Border
                {
                    Height = 1,
                    Margin = new Thickness(0, 18, 0, 18),
                    Background = session.Palette.Border,
                };

            case Table table:
                return RenderTable(table, session);

            case HtmlBlock html:
                return new TextBlock
                {
                    Text = html.Lines.ToString(),
                    FontFamily = new FontFamily(MonoFont),
                    FontSize = 12.5,
                    Foreground = session.Palette.Muted,
                    TextWrapping = TextWrapping.Wrap,
                    Margin = new Thickness(0, 0, 0, 12),
                };

            case LinkReferenceDefinitionGroup:
                return null;

            case ContainerBlock container:
                var inner = new StackPanel();
                foreach (var child in container)
                {
                    var rendered = RenderBlock(child, session);
                    if (rendered is not null)
                        inner.Children.Add(rendered);
                }

                return inner;

            default:
                return null;
        }
    }

    private static Control RenderHeading(HeadingBlock heading, RenderSession session)
    {
        var palette = session.Palette;
        var size = heading.Level switch
        {
            1 => 30d,
            2 => 24d,
            3 => 20d,
            4 => 17d,
            5 => 15d,
            _ => 14d,
        };

        var text = new TextBlock
        {
            FontSize = size,
            FontWeight = heading.Level <= 2 ? FontWeight.Bold : FontWeight.SemiBold,
            Foreground = palette.Text,
            TextWrapping = TextWrapping.Wrap,
            Margin = new Thickness(0, heading.Level <= 2 ? 24 : 18, 0, heading.Level <= 2 ? 10 : 6),
        };

        BuildInlines(heading.Inline, text.Inlines!, session, italic: false, bold: false);

        if (heading.Level > 2)
            return text;

        // Headings one and two get the rule under them that every Markdown
        // renderer gives them; without it the page reads as one flat block.
        var wrapper = new StackPanel();
        wrapper.Children.Add(text);
        wrapper.Children.Add(new Border
        {
            Height = 1,
            Background = palette.Border,
            Margin = new Thickness(0, 0, 0, 10),
        });
        return wrapper;
    }

    private static Control RenderParagraph(ParagraphBlock paragraph, RenderSession session,
                                          bool skipTaskList = false)
    {
        var text = new TextBlock
        {
            TextWrapping = TextWrapping.Wrap,
            Foreground = session.Palette.Text,
            LineHeight = 24,
            Margin = new Thickness(0, 0, 0, 12),
        };

        BuildInlines(paragraph.Inline, text.Inlines!, session,
                     italic: false, bold: false, skipTaskList: skipTaskList);
        return text;
    }

    private static Control RenderList(ListBlock list, RenderSession session)
    {
        var palette = session.Palette;
        var stack = new StackPanel { Spacing = 3, Margin = new Thickness(0, 0, 0, 12) };
        var number = int.TryParse(list.OrderedStart, out var parsed) ? parsed : 1;

        foreach (var item in list.OfType<ListItemBlock>())
        {
            var marker = list.IsOrdered ? $"{number++}." : "•";

            // Task list items carry their checkbox as a TaskList inline at the
            // start of the first paragraph; the bullet would double it up.
            var firstParagraph = item.OfType<ParagraphBlock>().FirstOrDefault();
            var isTask = firstParagraph?.Inline?.FirstChild is TaskList;
            var checkedTask = firstParagraph?.Inline?.FirstChild as TaskList;

            var row = new Grid
            {
                ColumnDefinitions = new ColumnDefinitions("Auto,*"),
                Margin = new Thickness(list.IsOrdered ? 4 : 0, 0, 0, 0),
            };

            Control markerControl;
            if (isTask)
            {
                // Drawn, not typed: the ballot characters come back from the
                // system as a colour emoji on most platforms.
                markerControl = Icons.CheckBox(
                    checkedTask?.Checked == true,
                    palette.Accent,
                    palette.OnAccent,
                    palette.Border);

                markerControl.Margin = new Thickness(0, 2, 8, 0);
            }
            else
            {
                markerControl = new TextBlock
                {
                    Text = marker,
                    Foreground = palette.Muted,
                    Margin = new Thickness(0, 0, 8, 0),
                    VerticalAlignment = VerticalAlignment.Top,
                    MinWidth = list.IsOrdered ? 18 : 10,
                };
            }

            Grid.SetColumn(markerControl, 0);
            row.Children.Add(markerControl);

            var content = new StackPanel();
            foreach (var child in item)
            {
                if (child == firstParagraph && firstParagraph.Inline is not null)
                {
                    content.Children.Add(RenderParagraph(firstParagraph, session,
                                                        skipTaskList: isTask));
                    continue;
                }

                var rendered = RenderBlock(child, session);
                if (rendered is not null)
                    content.Children.Add(rendered);
            }

            Grid.SetColumn(content, 1);
            row.Children.Add(content);
            stack.Children.Add(row);
        }

        return new Border
        {
            Padding = new Thickness(14, 0, 0, 0),
            Child = stack,
        };
    }

    private static Control RenderQuote(QuoteBlock quote, RenderSession session)
    {
        var content = new StackPanel();
        foreach (var child in quote)
        {
            var rendered = RenderBlock(child, session);
            if (rendered is not null)
                content.Children.Add(rendered);
        }

        return new Border
        {
            BorderBrush = session.Palette.QuoteBar,
            BorderThickness = new Thickness(3, 0, 0, 0),
            Padding = new Thickness(14, 2, 0, 2),
            Margin = new Thickness(0, 0, 0, 12),
            Child = content,
        };
    }

    private static Control RenderCodeBlock(string code, RenderSession session)
    {
        var palette = session.Palette;

        // Code keeps its own scrolling rather than wrapping: a wrapped line of
        // code is a different line of code, and the preview would be lying about
        // what the file contains. A printed page has no scrollbar, so there the
        // line wraps instead of disappearing past the margin.
        var text = new SelectableTextBlock
        {
            Text = code.TrimEnd('\n'),
            FontFamily = new FontFamily(MonoFont),
            FontSize = 12.5,
            Foreground = palette.Text,
            TextWrapping = session.ForPrint ? TextWrapping.Wrap : TextWrapping.NoWrap,
        };

        Control body = session.ForPrint
            ? text
            : new ScrollViewer
            {
                HorizontalScrollBarVisibility = Avalonia.Controls.Primitives.ScrollBarVisibility.Auto,
                VerticalScrollBarVisibility = Avalonia.Controls.Primitives.ScrollBarVisibility.Disabled,
                // A clipped line with no visible bar looks like a bug. The wheel
                // still reaches the page: a scroll viewer that cannot scroll in
                // that direction passes the event up by default.
                AllowAutoHide = false,
                Content = text,
            };

        return new Border
        {
            Background = palette.Surface,
            BorderBrush = palette.Border,
            BorderThickness = new Thickness(1),
            CornerRadius = new CornerRadius(8),
            Padding = new Thickness(14, 12, 14, 12),
            Margin = new Thickness(0, 0, 0, 12),
            Child = body,
        };
    }

    private static Control RenderTable(Table table, RenderSession session)
    {
        var palette = session.Palette;

        // ColumnIndex is only filled in for cells that were parsed with an
        // explicit span; the rest carry -1, so the count comes from the widest row.
        var columns = table.OfType<TableRow>()
            .Select(r => r.OfType<TableCell>().Count())
            .DefaultIfEmpty(1)
            .Max();

        var grid = new Grid
        {
            ColumnDefinitions = new ColumnDefinitions(string.Join(",", Enumerable.Repeat("Auto", columns))),
            Margin = new Thickness(0, 0, 0, 14),
        };

        var rowIndex = 0;
        foreach (var row in table.OfType<TableRow>())
        {
            grid.RowDefinitions.Add(new RowDefinition(GridLength.Auto));
            var nextColumn = 0;
            foreach (var cell in row.OfType<TableCell>())
            {
                var column = cell.ColumnIndex >= 0 ? cell.ColumnIndex : nextColumn;
                nextColumn = column + 1;

                var content = new StackPanel();
                foreach (var child in cell)
                {
                    var rendered = RenderBlock(child, session);
                    if (rendered is not null)
                        content.Children.Add(rendered);
                }

                var frame = new Border
                {
                    BorderBrush = palette.Border,
                    BorderThickness = new Thickness(1, 1, 0, 0),
                    Background = row.IsHeader ? palette.Surface : Brushes.Transparent,
                    Padding = new Thickness(10, 6, 10, 6),
                    Child = content,
                };

                Grid.SetRow(frame, rowIndex);
                Grid.SetColumn(frame, Math.Clamp(column, 0, columns - 1));
                grid.Children.Add(frame);
            }

            rowIndex++;
        }

        // Close the open right and bottom edges left by drawing each cell with
        // only its top/left border.
        return new Border
        {
            BorderBrush = palette.Border,
            BorderThickness = new Thickness(0, 0, 1, 1),
            Child = grid,
            HorizontalAlignment = HorizontalAlignment.Left,
        };
    }

    private static void BuildInlines(ContainerInline? container,
                                      InlineCollection target,
                                      RenderSession session,
                                      bool italic,
                                      bool bold,
                                      bool skipTaskList = false)
    {
        if (container is null)
            return;

        var palette = session.Palette;

        foreach (var inline in container)
        {
            switch (inline)
            {
                case LiteralInline literal:
                    target.Add(StyledRun(literal.Content.ToString(), italic, bold, palette.Text));
                    break;

                case CodeInline code:
                    target.Add(StyledRun(code.Content, italic: false, bold: false, palette.CodeText, mono: true));
                    break;

                case LineBreakInline lineBreak:
                    // A soft break is just a newline in the source file; only two
                    // trailing spaces (or a backslash) make it a real line break.
                    if (lineBreak.IsHard)
                        target.Add(new LineBreak());
                    else
                        target.Add(new Run(" "));
                    break;

                case HtmlEntityInline entity:
                    target.Add(StyledRun(entity.Transcoded.ToString(), italic, bold, palette.Text));
                    break;

                case EmphasisInline emphasis:
                    var isBold = emphasis.DelimiterCount >= 2;
                    BuildInlines(emphasis,
                                 target,
                                 session,
                                 italic || !isBold,
                                 bold || isBold,
                                 skipTaskList);
                    break;

                case LinkInline link when link.IsImage:
                    target.Add(new InlineUIContainer(BuildImage(link, session)));
                    break;

                case LinkInline link:
                    target.Add(new InlineUIContainer(BuildLink(link.Url ?? string.Empty,
                                                               LinkText(link),
                                                               palette)));
                    break;

                case TaskList task:
                    if (skipTaskList)
                        break;

                    // The same drawn box the list marker uses, for a task list
                    // that appears inside a paragraph rather than at the head
                    // of a list item.
                    var box = Icons.CheckBox(task.Checked, palette.Accent, palette.OnAccent, palette.Border);
                    box.VerticalAlignment = Avalonia.Layout.VerticalAlignment.Center;
                    box.Margin = new Thickness(0, 0, 4, 0);
                    target.Add(new InlineUIContainer(box));
                    break;

                case ContainerInline nested:
                    BuildInlines(nested, target, session, italic, bold, skipTaskList);
                    break;
            }
        }
    }

    private static Run StyledRun(string text,
                                 bool italic,
                                 bool bold,
                                 IBrush foreground,
                                 bool mono = false)
    {
        var run = new Run(text) { Foreground = foreground };
        if (bold)
            run.FontWeight = FontWeight.Bold;
        if (italic)
            run.FontStyle = FontStyle.Italic;
        if (mono)
            run.FontFamily = new FontFamily(MonoFont);
        return run;
    }

    private static string LinkText(LinkInline link)
    {
        var builder = new System.Text.StringBuilder();
        AppendPlain(link, builder);
        var text = builder.ToString();
        return string.IsNullOrWhiteSpace(text) ? link.Url ?? string.Empty : text;
    }

    private static void AppendPlain(ContainerInline container, System.Text.StringBuilder builder)
    {
        foreach (var child in container)
        {
            switch (child)
            {
                case LiteralInline literal:
                    builder.Append(literal.Content.ToString());
                    break;
                case CodeInline code:
                    builder.Append(code.Content);
                    break;
                case ContainerInline nested:
                    AppendPlain(nested, builder);
                    break;
            }
        }
    }

    private static Control BuildLink(string url, string text, MarkdownPalette palette)
    {
        var label = new SelectableTextBlock
        {
            Text = text,
            Foreground = palette.Accent,
            TextDecorations = TextDecorations.Underline,
            Cursor = new Avalonia.Input.Cursor(Avalonia.Input.StandardCursorType.Hand),
            VerticalAlignment = VerticalAlignment.Center,
        };

        label.PointerPressed += (_, _) => ShellLink.Open(url);
        return label;
    }

    private static Control BuildImage(LinkInline link, RenderSession session)
    {
        var source = link.Url ?? string.Empty;
        var path = ResolvePath(source, session.BaseDirectory);

        try
        {
            if (path is not null && File.Exists(path))
            {
                if (!session.Decoded.TryGetValue(path, out var bitmap))
                {
                    bitmap = new Bitmap(path);
                    session.Decoded[path] = bitmap;
                    session.Images.Add(bitmap);
                }

                return new Image
                {
                    Source = bitmap,
                    MaxWidth = 640,
                    Stretch = Stretch.Uniform,
                    Margin = new Thickness(0, 4, 0, 4),
                };
            }
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException or ArgumentException)
        {
            // Unreadable image: fall through to the alt text so the document
            // still shows what was meant to be there.
        }

        return new TextBlock
        {
            Text = string.IsNullOrEmpty(link.Title) ? source : link.Title,
            Foreground = session.Palette.Muted,
            FontStyle = FontStyle.Italic,
        };
    }

    private static string? ResolvePath(string url, string? baseDirectory)
    {
        if (string.IsNullOrWhiteSpace(url))
            return null;

        if (Uri.TryCreate(url, UriKind.Absolute, out var uri) && uri.IsFile)
            return uri.LocalPath;

        if (Path.IsPathRooted(url))
            return url;

        return baseDirectory is null ? null : Path.GetFullPath(Path.Combine(baseDirectory, url));
    }
}
