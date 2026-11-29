using Avalonia;
using Avalonia.Controls;
using Avalonia.Layout;
using Avalonia.Media;
using Avalonia.Media.Imaging;
using Avalonia.Platform;
using MDRead.App.Controls;
using MDRead.Core.Export;
using MDRead.Core.Markdown;

namespace MDRead.App.Export;

/// <summary>
/// Writes the document as a PDF, using the same renderer that draws the preview.
/// </summary>
/// <remarks>
/// Each page is laid out at A4 width, rendered at 150 dpi and embedded as an
/// image. That is what makes the PDF identical to what the user sees, including
/// Chinese text and emoji, without shipping a font subsetter or a text layout
/// engine. The alternative — a vector writer over the standard fonts — cannot
/// draw anything outside Latin-1.
/// </remarks>
public static class PdfExporter
{
    /// <summary>Print resolution. 150 dpi is crisp on paper and still small.</summary>
    private const double Dpi = 150;

    /// <summary>Margins in points (1/72 inch).</summary>
    private const double MarginPt = 54;

    public static void Export(string markdown, string? baseDirectory, string path, ExportTheme theme)
    {
        var pages = RenderPages(markdown, baseDirectory, theme);
        File.WriteAllBytes(path, PdfWriter.ToBytes(pages, PdfWriter.A4Width, PdfWriter.A4Height));
    }

    /// <summary>Lays the document out and rasterises every page.</summary>
    public static List<PdfPage> RenderPages(string markdown, string? baseDirectory, ExportTheme theme)
    {
        // DIPs are 1/96 inch; the page box is in points, the bitmap in pixels.
        var scale = Dpi / 96.0;
        var pageWidthDip = PdfWriter.A4Width / 72.0 * 96.0;
        var pageHeightDip = PdfWriter.A4Height / 72.0 * 96.0;
        var marginDip = MarginPt / 72.0 * 96.0;
        var contentWidthDip = pageWidthDip - marginDip * 2;
        var contentHeightDip = pageHeightDip - marginDip * 2;

        var palette = theme == ExportTheme.Dark ? MarkdownPalette.Dark : MarkdownPalette.Light;
        var session = new RenderSession(baseDirectory, palette, forPrint: true);
        var content = MarkdownRenderer.Render(MarkdownService.Parse(markdown), session);

        content.Measure(new Size(contentWidthDip, double.PositiveInfinity));
        var totalHeight = Math.Max(content.DesiredSize.Height, 1);

        // The explicit size and the top/left alignment matter: without them the
        // page arranges the content into one page's worth of space, the content's
        // bounds say so, and the rest of the document gets culled away.
        content.Width = contentWidthDip;
        content.Height = totalHeight;
        content.HorizontalAlignment = HorizontalAlignment.Left;
        content.VerticalAlignment = VerticalAlignment.Top;
        content.Arrange(new Rect(0, 0, contentWidthDip, totalHeight));

        var pageCount = Math.Max(1, (int)Math.Ceiling(totalHeight / contentHeightDip));
        var pixelWidth = (int)Math.Round(pageWidthDip * scale);
        var pixelHeight = (int)Math.Round(pageHeightDip * scale);

        // Three nested boxes: the sheet of paper, the window the text may occupy,
        // and the whole document, which is slid up one window at a time. Without
        // the middle box each page would show the previous page's last line
        // bleeding into its top margin.
        var document = new Border
        {
            Width = contentWidthDip,
            Height = totalHeight,
            Child = content,
            HorizontalAlignment = HorizontalAlignment.Left,
            VerticalAlignment = VerticalAlignment.Top,
        };

        var textArea = new Border
        {
            Width = contentWidthDip,
            Height = contentHeightDip,
            ClipToBounds = true,
            Child = document,
            HorizontalAlignment = HorizontalAlignment.Left,
            VerticalAlignment = VerticalAlignment.Top,
        };

        var page = new Border
        {
            Width = pageWidthDip,
            Height = pageHeightDip,
            Padding = new Thickness(marginDip),
            Background = new SolidColorBrush(MarkdownPalette.Background(theme)),
            Child = textArea,
        };

        page.Measure(new Size(pageWidthDip, pageHeightDip));
        page.Arrange(new Rect(0, 0, pageWidthDip, pageHeightDip));

        var pages = new List<PdfPage>(pageCount);

        try
        {
            for (var index = 0; index < pageCount; index++)
            {
                // One page at a time: a single bitmap of a long document would run
                // past what the GPU will allocate as a texture.
                document.RenderTransform = new TranslateTransform(0, -index * contentHeightDip);
                pages.Add(RenderPage(page, pixelWidth, pixelHeight));
            }
        }
        finally
        {
            foreach (var image in session.Images)
            {
                image.Dispose();
            }
        }

        return pages;
    }

    private static PdfPage RenderPage(Visual page, int pixelWidth, int pixelHeight)
    {
        using var bitmap = new RenderTargetBitmap(new PixelSize(pixelWidth, pixelHeight), new Vector(Dpi, Dpi));
        bitmap.Render(page);

        // Rendering to a framebuffer is the only way to read the pixels back; the
        // bitmap's own Save() writes a PNG, which a PDF would then have to decode.
        using var readable = new WriteableBitmap(new PixelSize(pixelWidth, pixelHeight),
                                                new Vector(96, 96),
                                                PixelFormat.Bgra8888,
                                                AlphaFormat.Premul);

        using (var frame = readable.Lock())
            bitmap.CopyPixels(frame);

        var rgb = new byte[pixelWidth * pixelHeight * 3];
        ReadPixels(readable, rgb);
        return new PdfPage(pixelWidth, pixelHeight, rgb);
    }

    /// <summary>Turns the premultiplied BGRA buffer into the RGB the PDF wants.</summary>
    private static void ReadPixels(WriteableBitmap bitmap, byte[] rgb)
    {
        using var frame = bitmap.Lock();
        var rowBytes = frame.RowBytes;
        var width = frame.Size.Width;
        var height = frame.Size.Height;

        var buffer = new byte[rowBytes * height];
        System.Runtime.InteropServices.Marshal.Copy(frame.Address, buffer, 0, buffer.Length);

        var target = 0;
        for (var y = 0; y < height; y++)
        {
            var row = y * rowBytes;
            for (var x = 0; x < width; x++)
            {
                var pixel = row + x * 4;
                var alpha = buffer[pixel + 3];

                // The page background is opaque, so alpha is normally 255; a
                // half-transparent pixel is composited over the page colour.
                if (alpha == 255)
                {
                    rgb[target++] = buffer[pixel + 2];
                    rgb[target++] = buffer[pixel + 1];
                    rgb[target++] = buffer[pixel];
                }
                else
                {
                    var factor = alpha / 255.0;
                    var white = 255 * (1 - factor);
                    rgb[target++] = (byte)(buffer[pixel + 2] + white);
                    rgb[target++] = (byte)(buffer[pixel + 1] + white);
                    rgb[target++] = (byte)(buffer[pixel] + white);
                }
            }
        }
    }
}
