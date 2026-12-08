using Avalonia.Controls;
using Avalonia.Markup.Xaml;
using MDRead.App.Services;

namespace MDRead.App.Views;

/// <summary>
/// The desktop window. All behaviour lives in <see cref="MainView"/>; this class
/// only restores the window geometry and intercepts the close so unsaved work can
/// be dealt with first.
/// </summary>
public partial class MainWindow : Window
{
    private bool _closeConfirmed;

    public MainWindow()
    {
        InitializeComponent();

        // Grey antialiasing, so no glyph carries a colour fringe.
        TextRendering.UseGreyAntialiasing(this);

        var savedWidth = LaunchOptions.Width ?? AppState.Settings.WindowWidth;
        var savedHeight = LaunchOptions.Height ?? AppState.Settings.WindowHeight;

        Width = Math.Max(MinWidth, savedWidth);
        Height = Math.Max(MinHeight, savedHeight);

        // A run that asked for a size wants that size. Maximising over it made
        // every phone-layout screenshot come out at the monitor's width, so the
        // narrow layouts were never actually looked at.
        if (AppState.Settings.WindowMaximized
            && LaunchOptions.Width is null
            && LaunchOptions.Height is null)
        {
            WindowState = WindowState.Maximized;
        }

        Closing += OnClosing;
    }

    /// <summary>Opens a document passed on the command line.</summary>
    public void OpenInitialDocument(string path) => Shell.OpenFile(path);

    /// <summary>Exports the open document as a PDF; used by the headless smoke test.</summary>
    public bool ExportPdf(string path) => Shell.ExportPdf(path);

    /// <summary>Exports the open document as an HTML page; used by the headless smoke test.</summary>
    public bool ExportHtml(string path) => Shell.ExportHtml(path);

    /// <summary>Closes the dialog in front; used by the headless smoke test.</summary>
    public void DismissTopDialog() => Shell.DismissTopDialog();

    private async void OnClosing(object? sender, WindowClosingEventArgs e)
    {
        if (_closeConfirmed)
            return;

        // The check needs to ask the user, which cannot happen synchronously; the
        // close is cancelled and re-issued once the answer is in.
        e.Cancel = true;

        if (!await Shell.CanCloseAsync())
            return;

        _closeConfirmed = true;
        Close();
    }

    protected override void OnClosed(EventArgs e)
    {
        // A run that forced its own size — a screenshot, a smoke test — must not
        // write that size back as the user's preference.
        if (LaunchOptions.Width is null && LaunchOptions.Height is null)
        {
            AppState.Update(s =>
            {
                s.WindowMaximized = WindowState == WindowState.Maximized;
                if (WindowState == WindowState.Normal)
                {
                    s.WindowWidth = Width;
                    s.WindowHeight = Height;
                }
            });
        }

        base.OnClosed(e);
    }
}
