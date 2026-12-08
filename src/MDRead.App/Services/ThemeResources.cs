using Avalonia;
using Avalonia.Media;
using Avalonia.Styling;

namespace MDRead.App.Services;

/// <summary>
/// Looks a themed brush up for controls that are built in code.
/// </summary>
/// <remarks>
/// XAML gets this from <c>{DynamicResource}</c>, which code-built controls cannot
/// use without a lot of ceremony. Reading the brush at build time is enough here
/// because every view that does it is rebuilt when the theme changes.
/// </remarks>
public static class ThemeResources
{
    public static IBrush Brush(string key, Color fallback)
    {
        if (Application.Current is { } app
            && app.Resources.TryGetResource(key, app.ActualThemeVariant, out var value)
            && value is IBrush brush)
        {
            return brush;
        }

        return new SolidColorBrush(fallback);
    }

    public static Color Color(string key, Color fallback)
    {
        if (Application.Current is { } app
            && app.Resources.TryGetResource(key, app.ActualThemeVariant, out var value)
            && value is Color color)
        {
            return color;
        }

        return fallback;
    }

    /// <summary>
    /// Looks a numeric token up, so a control built in code takes the same size
    /// as one declared in markup instead of repeating the number.
    /// </summary>
    public static double Double(string key, double fallback)
    {
        if (Application.Current is { } app
            && app.Resources.TryGetResource(key, app.ActualThemeVariant, out var value)
            && value is double number)
        {
            return number;
        }

        return fallback;
    }
}
