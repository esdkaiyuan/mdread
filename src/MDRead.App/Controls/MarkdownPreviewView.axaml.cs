using Avalonia.Controls;
using Avalonia.Markup.Xaml;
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

    public MarkdownPreviewView()
    {
        InitializeComponent();
    }

    /// <summary>Re-renders the document. No-op when nothing changed.</summary>
    public void Render(string markdown, string? baseDirectory, bool keepScrollPosition = true)
    {
        if (markdown == _lastText && baseDirectory == _lastBaseDirectory)
            return;

        if (keepScrollPosition)
            _lastOffset = Scroller.Offset.Y;

        _lastText = markdown;
        _lastBaseDirectory = baseDirectory;

        var parsed = MarkdownService.Parse(markdown);
        Host.Content = MarkdownRenderer.Render(parsed, baseDirectory, MarkdownPalette.FromResources());

        if (keepScrollPosition)
        {
            // The new content has not been measured yet, so the offset has to be
            // applied after the next layout pass or it would be clamped to zero.
            Avalonia.Threading.Dispatcher.UIThread.Post(
                () => Scroller.Offset = Scroller.Offset.WithY(_lastOffset),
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

    private static Control? FindHeading(Control root, string text)
    {
        if (root is TextBlock block && block.Text == text && block.FontSize >= 17)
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

        return null;
    }
}
