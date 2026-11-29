using Markdig;
using Markdig.Syntax;

namespace MDRead.Core.Markdown;

/// <summary>One heading in the document, with the 1-based line it starts on.</summary>
public sealed class OutlineNode
{
    public OutlineNode(int level, string text, int line)
    {
        Level = level;
        Text = text;
        Line = line;
    }

    public int Level { get; }

    public string Text { get; }

    public int Line { get; }

    public List<OutlineNode> Children { get; } = [];

    public override string ToString() => $"{new string('#', Level)} {Text} (line {Line})";
}

/// <summary>
/// The Markdig pipeline the whole app shares, plus the outline extraction built on it.
/// </summary>
public static class MarkdownService
{
    /// <summary>
    /// Advanced extensions cover what people actually write in notes: tables,
    /// task lists, footnotes, strikethrough, autolinks, definition lists.
    /// </summary>
    /// <remarks>
    /// A single newline inside a paragraph is a line break in the source file, not
    /// in the rendered text. Treating it as one would break every paragraph that
    /// was hard-wrapped at eighty columns.
    /// </remarks>
    public static MarkdownPipeline Pipeline { get; } =
        new MarkdownPipelineBuilder()
            .UseAdvancedExtensions()
            .Build();

    public static Markdig.Syntax.MarkdownDocument Parse(string text) =>
        Markdig.Markdown.Parse(text ?? string.Empty, Pipeline);

    /// <summary>
    /// Headings in document order, nested by level. Headings inside fenced code
    /// blocks are correctly ignored because this walks the parsed tree rather
    /// than scanning lines.
    /// </summary>
    public static IReadOnlyList<OutlineNode> ExtractOutline(string text)
    {
        var document = Parse(text);
        var roots = new List<OutlineNode>();
        // Stack of the most recent heading at each level, so a jump from h2 to h4
        // still nests under the right ancestor.
        var open = new List<OutlineNode>();

        foreach (var block in document.Descendants<HeadingBlock>())
        {
            var node = new OutlineNode(block.Level, PlainText(block), block.Line + 1);

            while (open.Count > 0 && open[^1].Level >= node.Level)
                open.RemoveAt(open.Count - 1);

            if (open.Count == 0)
                roots.Add(node);
            else
                open[^1].Children.Add(node);

            open.Add(node);
        }

        return roots;
    }

    /// <summary>
    /// Flattens the inline content of a heading. A heading can contain emphasis or
    /// code spans, whose literal syntax would be noise in the outline.
    /// </summary>
    private static string PlainText(HeadingBlock heading)
    {
        var builder = new System.Text.StringBuilder();
        AppendInline(heading.Inline, builder);
        return builder.ToString().Trim();
    }

    private static void AppendInline(Markdig.Syntax.Inlines.ContainerInline? container,
                                     System.Text.StringBuilder builder)
    {
        if (container is null)
            return;

        foreach (var inline in container)
        {
            switch (inline)
            {
                case Markdig.Syntax.Inlines.LiteralInline literal:
                    builder.Append(literal.Content.ToString());
                    break;
                case Markdig.Syntax.Inlines.CodeInline code:
                    builder.Append(code.Content);
                    break;
                case Markdig.Syntax.Inlines.LineBreakInline:
                    builder.Append(' ');
                    break;
                case Markdig.Syntax.Inlines.ContainerInline nested:
                    AppendInline(nested, builder);
                    break;
            }
        }
    }
}
