using System;
using Avalonia;
using MDRead.App.Services;

namespace MDRead.Desktop;

internal static class Program
{
    [STAThread]
    public static void Main(string[] args)
    {
        LaunchOptions.Parse(args);

        BuildAvaloniaApp().StartWithClassicDesktopLifetime(args);
    }

    /// <summary>Also used by the XAML designer; keep the signature.</summary>
    public static AppBuilder BuildAvaloniaApp()
        => AppBuilder.Configure<MDRead.App.App>()
            .UsePlatformDetect()
            .WithInterFont()
            .LogToTrace();
}
