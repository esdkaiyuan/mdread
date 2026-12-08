using System.Text.Json;
using System.Text.Json.Serialization;

namespace MDRead.Core.Settings;

/// <summary>How the editor is split between source and preview.</summary>
public enum ViewMode
{
    Editor,
    Preview,
    SplitVertical,
    SplitHorizontal,
}

/// <summary>Which page the side panel is showing.</summary>
/// <remarks>
/// It lives beside <see cref="ViewMode"/> because it is the same kind of thing:
/// a choice the user makes, that survives a restart, and that both the ribbon
/// and the panel have to agree about.
/// </remarks>
public enum PanelKind
{
    Files,
    Outline,
    Search,
}

/// <summary>
/// Everything that survives a restart. Plain mutable properties so it can be
/// round-tripped with System.Text.Json without ceremony.
/// </summary>
public sealed class AppSettings
{
    public string Theme { get; set; } = "system";

    /// <summary>
    /// The interface language. Simplified Chinese is the default: the application
    /// is written for a Chinese-speaking user, and English is a switch away
    /// rather than the language a first run happens to land on.
    /// </summary>
    public string Language { get; set; } = "zh";

    public string EditorFontFamily { get; set; } = "Cascadia Mono, Consolas, Menlo, monospace";

    public double EditorFontSize { get; set; } = 14;

    public int TabWidth { get; set; } = 4;

    public bool WordWrap { get; set; } = true;

    public bool ShowLineNumbers { get; set; } = true;

    public bool ShowFilePanel { get; set; } = true;

    /// <summary>The page the side panel was on when it was last closed.</summary>
    public PanelKind PanelPage { get; set; } = PanelKind.Files;

    /// <summary>Where the user left the splitter between the side panel and the editor.</summary>
    public double PanelWidth { get; set; } = 264;

    public ViewMode ViewMode { get; set; } = ViewMode.SplitVertical;

    public string? WorkspaceDirectory { get; set; }

    public List<string> RecentFiles { get; set; } = [];

    public double WindowWidth { get; set; } = 1280;

    public double WindowHeight { get; set; } = 820;

    public bool WindowMaximized { get; set; }

    private static readonly JsonSerializerOptions SerializerOptions = new()
    {
        WriteIndented = true,
        DefaultIgnoreCondition = JsonIgnoreCondition.WhenWritingNull,
        Converters = { new JsonStringEnumConverter() },
    };

    public string ToJson() => JsonSerializer.Serialize(this, SerializerOptions);

    public static AppSettings FromJson(string json)
    {
        try
        {
            return JsonSerializer.Deserialize<AppSettings>(json, SerializerOptions) ?? new AppSettings();
        }
        catch (JsonException)
        {
            // A hand-edited or truncated settings file must not stop the app from
            // starting; defaults are always a valid configuration.
            return new AppSettings();
        }
    }
}
