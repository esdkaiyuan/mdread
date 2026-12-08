namespace MDRead.App.Services;

/// <summary>
/// Command-line switches the desktop head understands.
/// </summary>
/// <remarks>
/// <c>--shot</c> renders the window once and exits. It exists so the interface can
/// be checked from a build script without a human looking at the screen, which is
/// the only way to catch layout regressions in a headless run.
/// </remarks>
public static class LaunchOptions
{
    /// <summary>When set, the window is captured to this path and the app quits.</summary>
    public static string? ScreenshotPath { get; set; }

    /// <summary>"light", "dark", or null to follow the saved preference.</summary>
    public static string? ThemeOverride { get; set; }

    /// <summary>A document to open at startup.</summary>
    public static string? DocumentToOpen { get; set; }

    /// <summary>Window size override, for checking the layout at phone dimensions.</summary>
    public static double? Width { get; set; }

    public static double? Height { get; set; }

    /// <summary>Opens the side panel at startup; used to photograph the sheet layout.</summary>
    public static bool OpenPanel { get; set; }

    /// <summary>
    /// Starts with the side panel closed, without saving that as the preference.
    /// The collapsed state is the one a screenshot cannot reach otherwise: it is
    /// the absence of a column, and the only way to see whether the space came
    /// back is to start without it.
    /// </summary>
    public static bool HidePanel { get; set; }

    /// <summary>When set, the document is exported as a PDF here and the app quits.</summary>
    public static string? PdfPath { get; set; }

    /// <summary>When set, the document is exported as an HTML page here and the app quits.</summary>
    public static string? HtmlPath { get; set; }

    /// <summary>
    /// Draws dialogs inside the view instead of opening a window, which is what a
    /// phone does. Used to photograph the card on a desktop.
    /// </summary>
    public static bool OverlayDialogs { get; set; }

    /// <summary>Opens this dialog at startup; see <c>--dialog</c>.</summary>
    public static string? Dialog { get; set; }

    /// <summary>Dismisses the start-up dialog after this many milliseconds.</summary>
    public static int? CloseDialogAfter { get; set; }

    /// <summary>Opens this ribbon tab at startup; see <c>--tab</c>.</summary>
    public static string? Tab { get; set; }

    /// <summary>
    /// Opens this page of the side panel at startup; see <c>--panel-tab</c>.
    /// </summary>
    public static string? PanelTab { get; set; }

    /// <summary>
    /// Puts a folder in the side panel at startup; see <c>--workspace</c>.
    /// </summary>
    public static string? Workspace { get; set; }

    /// <summary>
    /// Fills the file filter at startup; see <c>--filter</c>.
    /// </summary>
    public static string? Filter { get; set; }

    /// <summary>
    /// Puts the caret on this line of the open document, counting from one.
    /// Used to photograph what the interface does when the cursor is in a
    /// particular part of the text.
    /// </summary>
    public static int? CaretLine { get; set; }

    /// <summary>
    /// Opens this many empty buffers at startup; see <c>--new</c>. The names
    /// they are given are the thing being looked at.
    /// </summary>
    public static int? NewDocuments { get; set; }

    /// <summary>
    /// Types one character into the open document so the unsaved state can be
    /// photographed. It never saves, and it is meant for a scratch copy.
    /// </summary>
    public static bool MakeDirty { get; set; }

    /// <summary>
    /// Starts in this language without saving it as the preference. Chinese
    /// labels are shorter than English ones and the band has to be checked in
    /// both, so the screenshots can switch without touching the settings file.
    /// </summary>
    public static string? Language { get; set; }

    public static void Parse(IEnumerable<string> args)
    {
        foreach (var arg in args)
        {
            if (arg.StartsWith("--shot=", StringComparison.Ordinal))
                ScreenshotPath = arg["--shot=".Length..];
            else if (arg.StartsWith("--pdf=", StringComparison.Ordinal))
                PdfPath = arg["--pdf=".Length..];
            else if (arg.StartsWith("--html=", StringComparison.Ordinal))
                HtmlPath = arg["--html=".Length..];
            else if (arg.StartsWith("--dialog=", StringComparison.Ordinal))
                Dialog = arg["--dialog=".Length..];
            else if (arg.StartsWith("--dialog-close=", StringComparison.Ordinal))
                CloseDialogAfter = int.TryParse(arg["--dialog-close=".Length..], out var ms) ? ms : null;
            else if (arg.StartsWith("--tab=", StringComparison.Ordinal))
                Tab = arg["--tab=".Length..];
            else if (arg.StartsWith("--panel-tab=", StringComparison.Ordinal))
                PanelTab = arg["--panel-tab=".Length..];
            else if (arg.StartsWith("--workspace=", StringComparison.Ordinal))
                Workspace = arg["--workspace=".Length..];
            else if (arg.StartsWith("--filter=", StringComparison.Ordinal))
                Filter = arg["--filter=".Length..];
            else if (arg.StartsWith("--caret=", StringComparison.Ordinal))
                CaretLine = int.TryParse(arg["--caret=".Length..], out var line) ? line : null;
            else if (arg.StartsWith("--new=", StringComparison.Ordinal))
                NewDocuments = int.TryParse(arg["--new=".Length..], out var count) ? count : null;
            else if (arg == "--dirty")
                MakeDirty = true;
            else if (arg.StartsWith("--lang=", StringComparison.Ordinal))
                Language = arg["--lang=".Length..];
            else if (arg.StartsWith("--theme=", StringComparison.Ordinal))
                ThemeOverride = arg["--theme=".Length..];
            else if (arg.StartsWith("--width=", StringComparison.Ordinal))
                Width = double.TryParse(arg["--width=".Length..], out var w) ? w : null;
            else if (arg.StartsWith("--height=", StringComparison.Ordinal))
                Height = double.TryParse(arg["--height=".Length..], out var h) ? h : null;
            else if (arg == "--panel")
                OpenPanel = true;
            else if (arg == "--no-panel")
                HidePanel = true;
            else if (arg == "--overlay")
                OverlayDialogs = true;
            else if (!arg.StartsWith('-'))
                DocumentToOpen = arg;
        }
    }
}
