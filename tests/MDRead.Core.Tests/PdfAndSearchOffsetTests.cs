using System.Text;
using MDRead.Core.Export;
using MDRead.Core.Search;
using Xunit;

namespace MDRead.Core.Tests;

public class PdfWriterTests
{
    private static PdfPage SolidPage(int width, int height, byte r, byte g, byte b)
    {
        var pixels = new byte[width * height * 3];
        for (var i = 0; i < width * height; i++)
        {
            pixels[i * 3] = r;
            pixels[i * 3 + 1] = g;
            pixels[i * 3 + 2] = b;
        }

        return new PdfPage(width, height, pixels);
    }

    [Fact]
    public void OutputLooksLikeAPdf()
    {
        var bytes = PdfWriter.ToBytes([SolidPage(8, 8, 255, 0, 0)]);

        var text = Encoding.Latin1.GetString(bytes);
        Assert.StartsWith("%PDF-1.4", text);
        Assert.EndsWith("%%EOF\n", text);
    }

    [Fact]
    public void EveryPageIsCountedAndReferenced()
    {
        var bytes = PdfWriter.ToBytes(
        [
            SolidPage(4, 4, 0, 0, 0),
            SolidPage(4, 4, 255, 255, 255),
            SolidPage(4, 4, 0, 0, 255),
        ]);

        var text = Encoding.Latin1.GetString(bytes);
        Assert.Contains("/Count 3", text);
        Assert.Contains("/Kids[3 0 R 6 0 R 9 0 R]", text);
        Assert.Equal(3, CountOccurrences(text, "/Type/Page/"));
    }

    [Fact]
    public void TheCrossReferenceTablePointsAtRealObjects()
    {
        var bytes = PdfWriter.ToBytes([SolidPage(4, 4, 1, 2, 3)]);
        var text = Encoding.Latin1.GetString(bytes);

        var startIndex = text.LastIndexOf("startxref\n", StringComparison.Ordinal) + "startxref\n".Length;
        var end = text.IndexOf('\n', startIndex);
        var offset = int.Parse(text[startIndex..end]);

        // The table the trailer points at has to be exactly there.
        Assert.Equal("xref", text[offset..(offset + 4)]);

        // And each entry has to land on "N 0 obj".
        var lines = text[offset..].Split('\n');
        var objectCount = int.Parse(lines[1].Split(' ')[1]);
        for (var id = 1; id < objectCount; id++)
        {
            var entry = lines[2 + id];
            var objectOffset = int.Parse(entry[..10]);
            Assert.StartsWith($"{id} 0 obj", text[objectOffset..]);
        }
    }

    [Fact]
    public void PageSizeIsWrittenInPointsNotCultureDependentText()
    {
        var bytes = PdfWriter.ToBytes([SolidPage(4, 4, 0, 0, 0)], 595.276, 841.89);

        var text = Encoding.Latin1.GetString(bytes);
        Assert.Contains("/MediaBox[0 0 595.276 841.89]", text);
    }

    [Fact]
    public void ADocumentWithNoPagesIsRejected()
    {
        Assert.Throws<ArgumentException>(() => PdfWriter.ToBytes([]));
    }

    [Fact]
    public void ABufferOfTheWrongSizeIsRejected()
    {
        Assert.Throws<ArgumentException>(() => new PdfPage(10, 10, new byte[10]));
    }

    private static int CountOccurrences(string text, string needle)
    {
        var count = 0;
        var index = 0;
        while ((index = text.IndexOf(needle, index, StringComparison.Ordinal)) >= 0)
        {
            count++;
            index += needle.Length;
        }

        return count;
    }
}

public class FolderSearchOffsetTests
{
    [Fact]
    public void FolderHitsCarryTheOffsetOfTheWordThatMatched()
    {
        var directory = Directory.CreateTempSubdirectory("mdread-offset-");
        try
        {
            var file = Path.Combine(directory.FullName, "note.md");
            File.WriteAllText(file, "# Title\n\nsome shared word here\n");

            var hit = Assert.Single(SearchService.SearchFolder(directory.FullName, "shared", SearchOptions.Default));

            // Lines are 1-based: the title, then the blank separator, then the body.
            Assert.Equal(3, hit.Line);
            Assert.Equal("shared", File.ReadAllText(file).Substring(hit.Offset, hit.Length));
        }
        finally
        {
            directory.Delete(recursive: true);
        }
    }

    [Fact]
    public void ACancelledSearchReturnsWhatItHasAndStops()
    {
        var directory = Directory.CreateTempSubdirectory("mdread-cancel-");
        try
        {
            for (var i = 0; i < 20; i++)
                File.WriteAllText(Path.Combine(directory.FullName, $"n{i}.md"), "needle");

            using var cancellation = new CancellationTokenSource();
            cancellation.Cancel();

            var hits = SearchService.SearchFolder(directory.FullName, "needle", SearchOptions.Default,
                                                  cancellationToken: cancellation.Token);

            Assert.Empty(hits);
        }
        finally
        {
            directory.Delete(recursive: true);
        }
    }
}
