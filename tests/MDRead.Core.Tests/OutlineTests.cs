using MDRead.Core.Markdown;
using Xunit;

namespace MDRead.Core.Tests;

public class OutlineTests
{
    [Fact]
    public void HeadingsAreNestedByLevel()
    {
        const string markdown = """
            # Title

            ## Part one

            ### Detail

            ## Part two

            # Second title
            """;

        var outline = MarkdownService.ExtractOutline(markdown);

        Assert.Equal(2, outline.Count);
        Assert.Equal("Title", outline[0].Text);
        Assert.Equal(2, outline[0].Children.Count);
        Assert.Equal("Detail", outline[0].Children[0].Children.Single().Text);
        Assert.Equal("Second title", outline[1].Text);
    }

    [Fact]
    public void HeadingsInsideFencedCodeAreIgnored()
    {
        const string markdown = """
            # Real heading

            ```bash
            # this is a shell comment, not a heading
            ```

            ## Another real heading
            """;

        var outline = MarkdownService.ExtractOutline(markdown);

        Assert.Single(outline);
        Assert.Single(outline[0].Children);
        Assert.Equal("Another real heading", outline[0].Children[0].Text);
    }

    [Fact]
    public void SetextHeadingsAreRecognised()
    {
        const string markdown = """
            Document title
            ==============

            Section
            -------
            """;

        var outline = MarkdownService.ExtractOutline(markdown);

        Assert.Single(outline);
        Assert.Equal("Document title", outline[0].Text);
        Assert.Equal(1, outline[0].Level);
        Assert.Equal("Section", outline[0].Children.Single().Text);
        Assert.Equal(2, outline[0].Children.Single().Level);
    }

    [Fact]
    public void LineNumbersAreOneBasedAndPointAtTheHeading()
    {
        const string markdown = "# First\n\ntext\n\n## Second\n";

        var outline = MarkdownService.ExtractOutline(markdown);

        Assert.Equal(1, outline[0].Line);
        Assert.Equal(5, outline[0].Children.Single().Line);
    }

    [Fact]
    public void EmphasisInsideAHeadingIsFlattened()
    {
        var outline = MarkdownService.ExtractOutline("## A **bold** and `coded` title");

        Assert.Equal("A bold and coded title", outline.Single().Text);
    }

    [Fact]
    public void ADocumentWithoutHeadingsHasAnEmptyOutline()
    {
        Assert.Empty(MarkdownService.ExtractOutline("Just a paragraph.\n\nAnd another."));
    }
}
