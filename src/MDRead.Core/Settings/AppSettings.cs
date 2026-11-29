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

/// <summary>
/// Everything that survives a restart. Plain mutable properties so it can be
/// round-tripped with System.Text.Json without ceremony.
/// </summary>
public sealed class AppSettings
{
    public string Theme { get; set; } = "system";

    public string Language { get; set; } = "en";

    public string EditorFontFamily { get; set; } = "Cascadia Mono, Consolas, Menlo, monospace";

    public double EditorFontSize { get; set; } = 14;

    public int TabWidth { get; set; } = 4;

    public bool WordWrap { get; set; } = true;

    public bool ShowLineNumbers { get; set; } = true;

    public bool ShowFilePanel { get; set; } = true;

    public bool ShowOutlinePanel { get; set; } = true;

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
