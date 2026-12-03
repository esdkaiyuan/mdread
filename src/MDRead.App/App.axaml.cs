using System;
using System.Collections;
using System.Collections.Generic;
using System.Linq;
using Avalonia;
using Avalonia.Controls;
using Avalonia.Controls.ApplicationLifetimes;
using Avalonia.Markup.Xaml;
using Avalonia.Media;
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

        Localizer.Initialize(LaunchOptions.Language ?? AppState.Settings.Language);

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

                if (LaunchOptions.HtmlPath is { } html)
                    ExportHtmlAndExit(window, html);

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
    /// Exports the open document as a standalone HTML page and quits. It is the
    /// counterpart of the PDF export, and it exists for the same reason: the
    /// exported palette has to be checkable without a person opening the file.
    /// </summary>
    private static async void ExportHtmlAndExit(MainWindow window, string path)
    {
        await Task.Delay(1200);

        try
        {
            Directory.CreateDirectory(Path.GetDirectoryName(path)!);
            if (window.ExportHtml(path))
                Console.WriteLine($"exported -> {path}");
            else
                Console.Error.WriteLine("nothing to export");
        }
        catch (Exception ex)
        {
            Console.Error.WriteLine($"html export failed: {ex.Message}");
        }

        window.Close();
    }

    /// <summary>
    /// Renders the window to a PNG and quits. Used by the build script to check
    /// layout without a person watching.
    /// </summary>
    /// <remarks>
    /// A dialog opened as its own window is not part of the main window's visual
    /// tree, so it would be missing from the frame. When one is open it is
    /// captured alongside, to a file with a "-dialog" suffix.
    /// </remarks>
    private static async void CaptureAndExit(MainWindow window, string path)
    {
        // Give the first layout pass, the preview render and the font fallback
        // chain time to finish before the frame is taken.
        await Task.Delay(1800);

        // Proving that a card can be dismissed needs the dismissal to happen
        // before the frame, not after it: the shot then shows the document with
        // no card and no scrim on top of it.
        if (LaunchOptions.CloseDialogAfter is { } closeAfter)
        {
            await Task.Delay(Math.Max(0, closeAfter));
            window.DismissTopDialog();
            await Task.Delay(300);
        }

        Save(window, path);

        if (window.OwnedWindows.FirstOrDefault(w => w.IsVisible) is { } dialog)
        {
            var directory = Path.GetDirectoryName(path) ?? ".";
            var name = Path.GetFileNameWithoutExtension(path);
            Save(dialog, Path.Combine(directory, name + "-dialog" + Path.GetExtension(path)));
        }

        window.Close();
    }

    private static void Save(TopLevel target, string path)
    {
        try
        {
            var size = new PixelSize(
                Math.Max(1, (int)Math.Ceiling(target.Bounds.Width)),
                Math.Max(1, (int)Math.Ceiling(target.Bounds.Height)));

            using var bitmap = new RenderTargetBitmap(size, new Vector(96, 96));
            bitmap.Render(target);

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
    }
}
