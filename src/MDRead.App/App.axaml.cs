using Avalonia;
using Avalonia.Controls.ApplicationLifetimes;
using Avalonia.Markup.Xaml;
using Avalonia.Media.Imaging;
using Avalonia.Styling;
using MDRead.App.Localization;
using MDRead.App.Services;
using MDRead.App.Views;

namespace MDRead.App;

public partial class App : Application
{
    public override void Initialize()
    {
        AvaloniaXamlLoader.Load(this);
    }

    public override void OnFrameworkInitializationCompleted()
    {
        AppState.Load();

        var theme = LaunchOptions.ThemeOverride ?? AppState.Settings.Theme;
        RequestedThemeVariant = theme switch
        {
            "light" => ThemeVariant.Light,
            "dark" => ThemeVariant.Dark,
            _ => ThemeVariant.Default,
        };

        Localizer.Initialize(AppState.Settings.Language);

        switch (ApplicationLifetime)
        {
            case IClassicDesktopStyleApplicationLifetime desktop:
                var window = new MainWindow();
                desktop.MainWindow = window;
                desktop.ShutdownRequested += (_, _) => AppState.Save();

                if (LaunchOptions.DocumentToOpen is { } document)
                    window.OpenInitialDocument(document);

                if (LaunchOptions.ScreenshotPath is { } shot)
                    CaptureAndExit(window, shot);

                if (LaunchOptions.PdfPath is { } pdf)
                    ExportPdfAndExit(window, pdf);

                break;

            case ISingleViewApplicationLifetime singleView:
                // Android and iOS host one view instead of a window; the same view
                // holds the whole interface.
                singleView.MainView = new MainView();
                break;
        }

        base.OnFrameworkInitializationCompleted();
    }

    /// <summary>
    /// Exports the open document as a PDF and quits. It exists so the export path
    /// can be exercised without opening a dialog, which is what a build script
    /// needs to check that the PDF writer still produces a readable file.
    /// </summary>
    private static async void ExportPdfAndExit(MainWindow window, string path)
    {
        await Task.Delay(1200);

        try
        {
            Directory.CreateDirectory(Path.GetDirectoryName(path)!);
            if (window.ExportPdf(path))
                Console.WriteLine($"exported -> {path}");
            else
                Console.Error.WriteLine("nothing to export");
        }
        catch (Exception ex)
        {
            Console.Error.WriteLine($"pdf export failed: {ex.Message}");
        }

        window.Close();
    }

    /// <summary>
    /// Renders the window to a PNG and quits. Used by the build script to check
    /// layout without a person watching.
    /// </summary>
    private static async void CaptureAndExit(MainWindow window, string path)
    {
        // Give the first layout pass, the preview render and the font fallback
        // chain time to finish before the frame is taken.
        await Task.Delay(1800);

        try
        {
            var size = new PixelSize(
                Math.Max(1, (int)Math.Ceiling(window.Bounds.Width)),
                Math.Max(1, (int)Math.Ceiling(window.Bounds.Height)));

            using var bitmap = new RenderTargetBitmap(size, new Vector(96, 96));
            bitmap.Render(window);

            Directory.CreateDirectory(Path.GetDirectoryName(path)!);
            using var stream = File.Create(path);
#pragma warning disable CS0618 // the replacement overload takes encoder options this call does not need
            bitmap.Save(stream);
#pragma warning restore CS0618

            Console.WriteLine($"captured {size.Width}x{size.Height} -> {path}");
        }
        catch (Exception ex)
        {
            Console.Error.WriteLine($"capture failed: {ex.Message}");
        }

        window.Close();
    }
}
