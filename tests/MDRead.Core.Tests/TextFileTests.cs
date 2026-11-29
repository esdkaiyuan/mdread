using System.Text;
using MDRead.Core.Documents;
using Xunit;

namespace MDRead.Core.Tests;

public class TextFileTests
{
    [Fact]
    public void Utf8WithoutBomIsDetected()
    {
        var bytes = new UTF8Encoding(false).GetBytes("# Hello\nworld");

        var decoded = TextFile.Decode(bytes);

        Assert.Equal("# Hello\nworld", decoded.Text);
        Assert.Equal(TextEncodingInfo.Utf8, decoded.Encoding);
    }

    [Fact]
    public void Utf8WithBomIsDetectedAndTheBomIsNotPartOfTheText()
    {
        var bytes = new UTF8Encoding(true).GetPreamble()
            .Concat(new UTF8Encoding(false).GetBytes("héllo"))
            .ToArray();

        var decoded = TextFile.Decode(bytes);

        Assert.Equal("héllo", decoded.Text);
        Assert.Equal(TextEncodingInfo.Utf8Bom, decoded.Encoding);
        Assert.False(decoded.Text.StartsWith('\uFEFF'));
    }

    [Fact]
    public void Utf16LittleEndianIsDetected()
    {
        var bytes = new UnicodeEncoding(false, true).GetPreamble()
            .Concat(new UnicodeEncoding(false, false).GetBytes("wide text"))
            .ToArray();

        var decoded = TextFile.Decode(bytes);

        Assert.Equal("wide text", decoded.Text);
        Assert.Equal(TextEncodingInfo.Utf16Le, decoded.Encoding);
    }

    [Fact]
    public void InvalidUtf8FallsBackToALegacyCodePageInsteadOfReplacementCharacters()
    {
        TextFile.EnsureCodePagesRegistered();

        // 0xC4 0xE3 is "你" in GB18030 and is not valid UTF-8.
        var bytes = new byte[] { 0xC4, 0xE3, 0xBA, 0xC3 };

        var decoded = TextFile.Decode(bytes);

        if (!TextEncodingInfo.Gb18030.IsAvailable)
            return; // no code page provider on this machine

        Assert.Equal("你好", decoded.Text);
        Assert.Equal(TextEncodingInfo.Gb18030, decoded.Encoding);
        Assert.DoesNotContain('\uFFFD', decoded.Text);
    }

    [Fact]
    public void SaveKeepsTheOriginalEncodingAndLineEnding()
    {
        var directory = Directory.CreateTempSubdirectory("mdread-tests-");
        var path = Path.Combine(directory.FullName, "note.md");

        try
        {
            var original = new DecodedText("first\r\nsecond\r\n", TextEncodingInfo.Utf8Bom, LineEnding.CrLf);
            TextFile.Write(path, original.Text, original.Encoding, original.LineEnding);

            var raw = File.ReadAllBytes(path);
            Assert.Equal(new byte[] { 0xEF, 0xBB, 0xBF }, raw.Take(3).ToArray());

            var reloaded = TextFile.Read(path);
            Assert.Equal(LineEnding.CrLf, reloaded.LineEnding);
            Assert.Equal(TextEncodingInfo.Utf8Bom, reloaded.Encoding);

            // The terminator survives a write that was handed a normalised copy.
            Assert.Contains("\r\n", File.ReadAllText(path));
        }
        finally
        {
            directory.Delete(recursive: true);
        }
    }

    [Fact]
    public void DocumentRoundTripPreservesEncodingAndContent()
    {
        var directory = Directory.CreateTempSubdirectory("mdread-tests-");
        var path = Path.Combine(directory.FullName, "round-trip.md");

        try
        {
            TextFile.Write(path, "# 标题\n\n正文内容\n", TextEncodingInfo.Utf8Bom, LineEnding.CrLf);

            var document = MarkdownDocument.FromFile(path);

            // The text keeps the file's own terminators; the editor tolerates
            // CRLF and a save writes them back unchanged.
            Assert.Equal("# 标题\r\n\r\n正文内容\r\n", document.Text);
            Assert.Equal(TextEncodingInfo.Utf8Bom, document.Encoding);
            Assert.False(document.IsModified);

            document.Text = document.Text + "\nmore text";
            Assert.True(document.IsModified);

            Assert.True(document.Save());

            var reloaded = MarkdownDocument.FromFile(path);
            Assert.Contains("more text", reloaded.Text);
            Assert.Equal(TextEncodingInfo.Utf8Bom, reloaded.Encoding);
        }
        finally
        {
            directory.Delete(recursive: true);
        }
    }
}

public class LineEndingTests
{
    [Theory]
    [InlineData("one\ntwo\n", LineEnding.Lf)]
    [InlineData("one\r\ntwo\r\n", LineEnding.CrLf)]
    [InlineData("one\rtwo\r", LineEnding.Cr)]
    public void DetectionUsesTheFirstTerminator(string text, LineEnding expected)
    {
        Assert.Equal(expected, LineEndings.Detect(text));
    }

    [Fact]
    public void NormalisationRewritesMixedTerminators()
    {
        var mixed = "a\nb\r\nc\rd";

        Assert.Equal("a\nb\nc\nd", LineEndings.Normalize(mixed, LineEnding.Lf));
        Assert.Equal("a\r\nb\r\nc\r\nd", LineEndings.Normalize(mixed, LineEnding.CrLf));
        Assert.Equal("a\rb\rc\rd", LineEndings.Normalize(mixed, LineEnding.Cr));
    }

    [Fact]
    public void NormalisationIsIdempotent()
    {
        var once = LineEndings.Normalize("a\r\nb\nc", LineEnding.CrLf);
        Assert.Equal(once, LineEndings.Normalize(once, LineEnding.CrLf));
    }
}
