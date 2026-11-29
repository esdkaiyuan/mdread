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

    /// <summary>When set, the document is exported as a PDF here and the app quits.</summary>
    public static string? PdfPath { get; set; }

    public static void Parse(IEnumerable<string> args)
    {
        foreach (var arg in args)
        {
            if (arg.StartsWith("--shot=", StringComparison.Ordinal))
                ScreenshotPath = arg["--shot=".Length..];
            else if (arg.StartsWith("--pdf=", StringComparison.Ordinal))
                PdfPath = arg["--pdf=".Length..];
            else if (arg.StartsWith("--theme=", StringComparison.Ordinal))
                ThemeOverride = arg["--theme=".Length..];
            else if (arg.StartsWith("--width=", StringComparison.Ordinal))
                Width = double.TryParse(arg["--width=".Length..], out var w) ? w : null;
            else if (arg.StartsWith("--height=", StringComparison.Ordinal))
                Height = double.TryParse(arg["--height=".Length..], out var h) ? h : null;
            else if (arg == "--panel")
                OpenPanel = true;
            else if (!arg.StartsWith('-'))
                DocumentToOpen = arg;
        }
    }
}
