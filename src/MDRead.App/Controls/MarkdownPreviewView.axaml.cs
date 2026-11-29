using Avalonia.Controls;
using Avalonia.Markup.Xaml;
using Avalonia.Media.Imaging;
using MDRead.Core.Markdown;

namespace MDRead.App.Controls;

/// <summary>
/// The rendered document. Re-rendering replaces the host's content; scroll
/// position is preserved unless the caller asks for the top.
/// </summary>
public partial class MarkdownPreviewView : UserControl
{
    private double _lastOffset;
    private string _lastText = string.Empty;
    private string? _lastBaseDirectory;
    private List<Bitmap> _images = [];

    public MarkdownPreviewView()
    {
        InitializeComponent();
    }

    /// <summary>
    /// Re-renders the document. Nothing happens when the text is unchanged, unless
    /// <paramref name="force"/> is set — a theme switch changes the colours without
    /// changing a single character, and the palette is baked into the controls.
    /// </summary>
    public void Render(string markdown, string? baseDirectory,
                       bool keepScrollPosition = true, bool force = false)
    {
        if (!force && markdown == _lastText && baseDirectory == _lastBaseDirectory)
            return;

        if (keepScrollPosition)
            _lastOffset = Scroller.Offset.Y;

        _lastText = markdown;
        _lastBaseDirectory = baseDirectory;

        var parsed = MarkdownService.Parse(markdown);
        var session = new RenderSession(baseDirectory, MarkdownPalette.FromResources());
        var content = MarkdownRenderer.Render(parsed, session);

        // The old tree goes first: only then is it safe to release the bitmaps it
        // was showing, which is what stops a preview of an image-heavy document
        // from growing by one decode per keystroke.
        var previous = _images;
        _images = session.Images;
        Host.Content = content;
        Release(previous);

        if (keepScrollPosition)
        {
            // The new content has not been measured yet, so the offset has to be
            // applied after the next layout pass or it would be clamped to zero.
            Avalonia.Threading.Dispatcher.UIThread.Post(
                () => Scroller.Offset = Scroller.Offset.WithY(_lastOffset),
                Avalonia.Threading.DispatcherPriority.Loaded);
        }
        else
        {
            // A different document starts at its beginning; replacing the content
            // would otherwise leave the new file scrolled to the old one's offset.
            _lastOffset = 0;
            Avalonia.Threading.Dispatcher.UIThread.Post(
                () => Scroller.Offset = Scroller.Offset.WithY(0),
                Avalonia.Threading.DispatcherPriority.Loaded);
        }
    }

    public void ScrollToTop()
    {
        Scroller.Offset = Scroller.Offset.WithY(0);
        _lastOffset = 0;
    }

    /// <summary>Scrolls to the heading whose text matches, for outline navigation.</summary>
    public bool ScrollToHeading(string text)
    {
        if (Host.Content is not Control root)
            return false;

        var target = FindHeading(root, text);
        if (target is null)
            return false;

        target.BringIntoView();
        return true;
    }

    private static void Release(List<Bitmap> images)
    {
        foreach (var image in images)
        {
            try
            {
                image.Dispose();
            }
            catch (ObjectDisposedException)
            {
                // Already released by an earlier render; nothing to do.
            }
        }

        images.Clear();
    }

    private static Control? FindHeading(Control root, string text)
    {
        if (root is TextBlock block && block.Text?.Trim() == text && block.FontSize >= 17)
            return block;

        if (root is Panel panel)
        {
            foreach (var child in panel.Children)
            {
                if (child is Control control && FindHeading(control, text) is { } found)
                    return found;
            }
        }

        if (root is Border { Child: Control inner })
            return FindHeading(inner, text);

        if (root is ContentControl { Content: Control content })
            return FindHeading(content, text);

        return null;
    }
}
