using System.IO.Compression;
using System.Text;

namespace MDRead.Core.Export;

/// <summary>
/// One page of a PDF, already rasterised: 8 bits per channel, RGB, top row first.
/// </summary>
/// <remarks>
/// Raster rather than vector on purpose. A vector writer would need a font
/// embedder, subsetting and a text layout engine of its own; the page the user
/// sees is already laid out by the same renderer that draws the preview, so
/// photographing it keeps the export faithful for every script the preview can
/// show, including Chinese and emoji.
/// </remarks>
public sealed class PdfPage
{
    public PdfPage(int width, int height, byte[] rgb)
    {
        ArgumentOutOfRangeException.ThrowIfLessThan(width, 1);
        ArgumentOutOfRangeException.ThrowIfLessThan(height, 1);

        if (rgb is null || rgb.Length != width * height * 3)
        {
            throw new ArgumentException(
                $"Expected {width * height * 3} bytes of RGB data, got {rgb?.Length ?? 0}.",
                nameof(rgb));
        }

        Width = width;
        Height = height;
        Rgb = rgb;
    }

    public int Width { get; }

    public int Height { get; }

    public byte[] Rgb { get; }
}

/// <summary>
/// Writes the smallest PDF that can hold raster pages.
/// </summary>
/// <remarks>
/// No third-party licence, no native dependency, and the output opens in every
/// viewer because it uses nothing but <c>/FlateDecode</c> images and a standard
/// page tree. The file is written with ISO-8859-1 so one character is one byte,
/// which is what makes the cross-reference offsets exact.
/// </remarks>
public static class PdfWriter
{
    /// <summary>A4, in points (1/72 inch).</summary>
    public const double A4Width = 595.276;

    public const double A4Height = 841.89;

    public static byte[] ToBytes(IReadOnlyList<PdfPage> pages, double pageWidth = A4Width, double pageHeight = A4Height)
    {
        ArgumentNullException.ThrowIfNull(pages);
        if (pages.Count == 0)
            throw new ArgumentException("A PDF needs at least one page.", nameof(pages));

        using var buffer = new MemoryStream();
        var offsets = new List<long> { 0 }; // object 0 is the free-list head

        Write(buffer, "%PDF-1.4\n");
        // A comment with high bytes is the conventional "this file is binary" flag.
        Write(buffer, "%\u00E2\u00E3\u00CF\u00D3\n");

        // Object numbering: 1 catalog, 2 page tree, then three objects per page.
        var pageIds = new List<int>(pages.Count);
        offsets.Add(StartObject(buffer, 1));
        Write(buffer, "<</Type/Catalog/Pages 2 0 R>>\nendobj\n");

        var kids = string.Join(" ", Enumerable.Range(0, pages.Count).Select(i => $"{3 + i * 3} 0 R"));
        offsets.Add(StartObject(buffer, 2));
        Write(buffer, $"<</Type/Pages/Count {pages.Count}/Kids[{kids}]>>\nendobj\n");

        for (var i = 0; i < pages.Count; i++)
        {
            var pageId = 3 + i * 3;
            pageIds.Add(pageId);

            offsets.Add(StartObject(buffer, pageId));
            Write(buffer,
                $"<</Type/Page/Parent 2 0 R/MediaBox[0 0 {Number(pageWidth)} {Number(pageHeight)}]" +
                $"/Resources<</XObject<</Im0 {pageId + 2} 0 R>>>>/Contents {pageId + 1} 0 R>>\nendobj\n");

            offsets.Add(StartObject(buffer, pageId + 1));
            WriteStream(buffer, string.Empty,
                $"q {Number(pageWidth)} 0 0 {Number(pageHeight)} 0 0 cm /Im0 Do Q\n");

            var page = pages[i];
            var compressed = Deflate(page.Rgb);
            offsets.Add(StartObject(buffer, pageId + 2));
            Write(buffer,
                $"<</Type/XObject/Subtype/Image/Width {page.Width}/Height {page.Height}" +
                $"/ColorSpace/DeviceRGB/BitsPerComponent 8/Filter/FlateDecode/Length {compressed.Length}>>\nstream\n");
            buffer.Write(compressed);
            Write(buffer, "\nendstream\nendobj\n");
        }

        var objectCount = 3 + pages.Count * 3;
        var xrefOffset = buffer.Length;

        Write(buffer, $"xref\n0 {objectCount}\n");
        Write(buffer, "0000000000 65535 f \n");
        for (var id = 1; id < objectCount; id++)
            Write(buffer, $"{offsets[id]:D10} 00000 n \n");

        Write(buffer, $"trailer\n<</Size {objectCount}/Root 1 0 R>>\nstartxref\n{xrefOffset}\n%%EOF\n");

        return buffer.ToArray();
    }

    public static void Write(Stream output, IReadOnlyList<PdfPage> pages,
                             double pageWidth = A4Width, double pageHeight = A4Height)
    {
        ArgumentNullException.ThrowIfNull(output);
        var bytes = ToBytes(pages, pageWidth, pageHeight);
        output.Write(bytes, 0, bytes.Length);
    }

    /// <summary>Records where an object starts and emits its header.</summary>
    private static long StartObject(Stream buffer, int id)
    {
        var offset = buffer.Length;
        Write(buffer, $"{id} 0 obj\n");
        return offset;
    }

    /// <summary>An uncompressed stream, used for the one-line page content.</summary>
    private static void WriteStream(Stream buffer, string dictionary, string content)
    {
        var bytes = Encoding.Latin1.GetBytes(content);
        Write(buffer, $"<<{dictionary}/Length {bytes.Length}>>\nstream\n");
        buffer.Write(bytes);
        Write(buffer, "\nendstream\nendobj\n");
    }

    private static byte[] Deflate(byte[] data)
    {
        using var compressed = new MemoryStream(data.Length / 2 + 64);
        using (var zlib = new ZLibStream(compressed, CompressionLevel.Optimal, leaveOpen: true))
            zlib.Write(data);

        return compressed.ToArray();
    }

    /// <summary>PDF only accepts a dot for the decimal separator.</summary>
    private static string Number(double value) =>
        value.ToString("0.###", System.Globalization.CultureInfo.InvariantCulture);

    private static void Write(Stream buffer, string ascii)
    {
        var bytes = Encoding.Latin1.GetBytes(ascii);
        buffer.Write(bytes, 0, bytes.Length);
    }
}
