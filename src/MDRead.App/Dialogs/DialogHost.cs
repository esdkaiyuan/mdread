using Avalonia;
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Interactivity;
using Avalonia.Layout;
using Avalonia.Media;
using Avalonia.Platform.Storage;
using Avalonia.Threading;
using MDRead.App.Services;

namespace MDRead.App.Dialogs;

/// <summary>
/// A dialog built as controls, before anything has decided where it will appear.
/// </summary>
/// <remarks>
/// The card owns its content and its footer row; a <see cref="DialogHost"/> owns
/// the decision of putting it in a window or on the in-app layer. That split is
/// what lets the same dialog code work on a phone, where there is no second
/// window to open.
/// </remarks>
public sealed class DialogCard
{
    private readonly TaskCompletionSource<object?> _closed =
        new(TaskCreationOptions.RunContinuationsAsynchronously);

    internal DialogCard(string title, double width)
    {
        Title = title;
        Width = width;
    }

    public string Title { get; }

    /// <summary>Preferred width on a screen that has room for it.</summary>
    public double Width { get; }

    /// <summary>
    /// The rows of the dialog. The gap between them is set here rather than on
    /// each row, so a form in one dialog is spaced exactly like a form in the
    /// next; <see cref="DialogKit"/> puts the larger gap above a heading.
    /// </summary>
    public StackPanel Content { get; } = new() { Spacing = DialogKit.RowSpacing };

    public StackPanel? Footer { get; internal set; }

    /// <summary>Completes with the pressed button's result, or null when dismissed.</summary>
    public Task<object?> Result => _closed.Task;

    public bool IsClosed => _closed.Task.IsCompleted;

    /// <summary>
    /// Settles the dialog. Safe to call more than once: the first call wins, so a
    /// button press followed by the window closing does not report twice.
    /// </summary>
    public void Close(object? result) => _closed.TrySetResult(result);
}

/// <summary>
/// Shows dialog cards. On a desktop that is a modal window; inside a single view
/// (the phone heads) it is a card on a layer of its own, because there is no
/// second window to open there.
/// </summary>
public sealed class DialogHost
{
    private readonly TopLevel _topLevel;
    private readonly Panel? _layer;
    private readonly bool _useLayer;
    private readonly List<DialogCard> _open = [];

    public DialogHost(TopLevel topLevel, Panel? layer, bool preferLayer = false)
    {
        _topLevel = topLevel;
        _layer = layer;

        // A phone has exactly one view, so `TopLevel` is not a Window. Asking the
        // type is how the eleven dialogs stay free of platform checks.
        _useLayer = preferLayer || topLevel is not Window || layer is null;
    }

    /// <summary>Where a dialog's own file pickers should be raised.</summary>
    public IStorageProvider? Storage => _topLevel.StorageProvider;

    public async Task<object?> ShowAsync(DialogCard card)
    {
        _open.Add(card);
        try
        {
            // A phone has no second window to put a dialog in, so the card goes on
            // a layer inside the single view instead.
            return _useLayer ? await ShowOnLayerAsync(card) : await ShowInWindowAsync(card);
        }
        finally
        {
            _open.Remove(card);
        }
    }

    /// <summary>True while a card is waiting for an answer.</summary>
    public bool HasOpenDialog => _open.Count > 0;

    /// <summary>
    /// Dismisses the frontmost card as if it had been cancelled. Called for
    /// Escape from the shell, so the key still works when focus sits somewhere
    /// the card cannot see.
    /// </summary>
    public void DismissTop()
    {
        if (_open.Count == 0)
            return;

        _open[^1].Close(null);
    }

    // ------------------------------------------------------------- window

    private async Task<object?> ShowInWindowAsync(DialogCard card)
    {
        if (_topLevel is not Window owner)
            return null;

        // The same card the phone draws on its layer, so a dialog is the same
        // shape wherever it appears. The only difference is the title: a window
        // already has one in its title bar, so the card leaves it out.
        var view = new DialogCardView { ShowTitle = false, Width = card.Width };
        view.Title = card.Title;
        view.Body = card.Content;
        view.Footer = card.Footer;

        var padding = new Thickness(20);

        var window = new Window
        {
            Title = card.Title,
            Width = card.Width + padding.Left + padding.Right,
            MaxHeight = Math.Max(240, owner.Bounds.Height - 80),
            SizeToContent = SizeToContent.Height,
            CanResize = false,
            ShowInTaskbar = false,
            WindowStartupLocation = WindowStartupLocation.CenterOwner,
            Background = ThemeResources.Brush("AppSurfaceAlt", Color.FromRgb(0xEC, 0xEC, 0xEC)),
            Content = new Border { Padding = padding, Child = view },
        };

        window.KeyDown += (_, e) => Dismiss(card, e);

        // A dialog is its own window, so it does not inherit the setting the
        // main window made.
        TextRendering.UseGreyAntialiasing(window);

        // Either end can happen first: a button closes the card and with it the
        // window, while the title bar's close button settles the card with null.
        window.Closed += (_, _) => card.Close(null);
        _ = card.Result.ContinueWith(
            _ => Dispatcher.UIThread.Post(() =>
            {
                if (window.IsVisible)
                    window.Close();
            }),
            TaskScheduler.Default);

        if (owner.IsVisible)
            await window.ShowDialog(owner);
        else
            window.Show();

        return await card.Result;
    }

    // -------------------------------------------------------------- overlay

    private async Task<object?> ShowOnLayerAsync(DialogCard card)
    {
        if (_layer is not { } layer)
            return null;

        // A card is given its width outright rather than being allowed to size to
        // its content. A scroll viewport measures what it holds with unbounded
        // width, so a long line keeps its natural size, pushes the card past the
        // screen and — because an oversized child is centred, not clipped — slides
        // the body out over the left padding.
        var width = Math.Max(240, Math.Min(card.Width, layer.Bounds.Width - 32));
        card.Content.MaxWidth = Math.Max(200, width - 48);

        var scrim = new Border
        {
            Background = ThemeResources.Brush("AppScrim", Color.FromArgb(0x66, 0, 0, 0)),
            Opacity = 0,
        };

        var view = new DialogCardView
        {
            Width = width,
            MaxHeight = Math.Max(200, layer.Bounds.Height - 48),
            Margin = new Thickness(16),
            Opacity = 0,
        };

        view.Title = card.Title;
        view.Body = card.Content;
        view.Footer = card.Footer;

        // A screenshot must not catch a card halfway through its fade. The
        // transition is a frame of animation; a build script wants the card as
        // it settles, so the harness path skips the fade entirely.
        var instant = LaunchOptions.ScreenshotPath is not null;
        if (instant)
            view.Transitions = null;

        view.CloseRequested += (_, _) => card.Close(null);

        // Tapping the dimmed area behind a sheet dismisses it, which on a phone is
        // the gesture people try first. Every dialog treats null as cancel.
        scrim.PointerPressed += (_, e) =>
        {
            e.Handled = true;
            card.Close(null);
        };

        var holder = new Grid { Children = { scrim, view } };
        holder.AddHandler(InputElement.KeyDownEvent, (_, e) => Dismiss(card, e), RoutingStrategies.Tunnel);

        layer.IsHitTestVisible = true;
        layer.Children.Add(holder);

        // The fade has to start from an attached control, or the transition never
        // runs and the card simply appears. The screenshot path skips it: there
        // the frame has to show the card as it settles, and a fade caught in
        // flight is a picture of a half-transparent dialog.
        if (instant)
        {
            scrim.Opacity = 1;
            view.Opacity = 1;
        }
        else
        {
            Dispatcher.UIThread.Post(() =>
            {
                scrim.Opacity = 1;
                view.Opacity = 1;
            }, DispatcherPriority.Background);
        }
        Dispatcher.UIThread.Post(() => view.FocusContent(), DispatcherPriority.Loaded);

        var result = await card.Result;

        scrim.Opacity = 0;
        view.Opacity = 0;
        await Task.Delay(120);

        layer.Children.Remove(holder);
        return result;
    }

    private static void Dismiss(DialogCard card, KeyEventArgs e)
    {
        if (e.Key != Key.Escape)
            return;

        e.Handled = true;
        card.Close(null);
    }
}
