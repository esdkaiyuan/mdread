using Avalonia;
using Avalonia.Controls;
using Avalonia.Markup.Xaml;
using Avalonia.Markup.Xaml.Styling;

namespace MDRead.App.Localization;

/// <summary>
/// Swaps the string dictionary at runtime.
/// </summary>
/// <remarks>
/// The UI references text as <c>{DynamicResource Key}</c>. Replacing the merged
/// dictionary is enough to repaint every one of those lookups, so switching
/// language needs no view to be rebuilt and no string to be pushed by hand.
/// </remarks>
public static class Localizer
{
    public const string English = "en";
    public const string Chinese = "zh";

    private static ResourceInclude? s_current;

    public static string Current { get; private set; } = Chinese;

    public static event EventHandler? LanguageChanged;

    /// <summary>
    /// The languages the chooser offers, Chinese first because it is the one the
    /// application starts in.
    /// </summary>
    public static IReadOnlyList<(string Code, string Label)> Available { get; } =
    [
        (Chinese, "简体中文"),
        (English, "English"),
    ];

    /// <summary>
    /// The BCP 47 tag for the current language, for documents that carry one —
    /// an exported page needs it to pick the right fonts and line breaking.
    /// </summary>
    public static string DocumentLanguage => Current == Chinese ? "zh-CN" : "en";

    public static void Initialize(string language)
    {
        Apply(language, notify: false);
    }

    /// <summary>Switches language. Unknown codes fall back to Chinese.</summary>
    public static void SetLanguage(string language)
    {
        if (string.Equals(language, Current, StringComparison.Ordinal))
            return;

        Apply(language, notify: true);
    }

    private static void Apply(string language, bool notify)
    {
        var code = Available.Any(l => l.Code == language) ? language : Chinese;
        var application = Application.Current;
        if (application is null)
        {
            Current = code;
            return;
        }

        var uri = new Uri($"avares://MDRead.App/Strings/Strings.{code}.axaml");
        var include = new ResourceInclude(uri) { Source = uri };
        if (include.Loaded is null)
            return;

        if (s_current is not null)
            application.Resources.MergedDictionaries.Remove(s_current);

        s_current = include;
        application.Resources.MergedDictionaries.Add(include);
        Current = code;

        if (notify)
            LanguageChanged?.Invoke(null, EventArgs.Empty);
    }

    /// <summary>Looks a string up for code-behind, e.g. dialog titles and messages.</summary>
    public static string T(string key)
    {
        if (Application.Current is { } app && app.TryFindResource(key, out var value) && value is string text)
            return text;

        return key;
    }

    public static string Format(string key, params object[] args)
    {
        try
        {
            return string.Format(T(key), args);
        }
        catch (FormatException)
        {
            return T(key);
        }
    }
}
