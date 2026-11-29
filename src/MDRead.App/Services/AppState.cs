using MDRead.Core.Settings;

namespace MDRead.App.Services;

/// <summary>
/// Process-wide state: the settings object every view reads and the store that
/// persists it.
/// </summary>
/// <remarks>
/// A deliberate singleton. The alternative — threading a settings object through
/// every view model and dialog — buys nothing here: there is exactly one user,
/// one window, and one settings file. Keeping it in one place also means the
/// "save on exit" path cannot be forgotten by a view.
/// </remarks>
public static class AppState
{
    public static SettingsStore Store { get; } = new();

    public static AppSettings Settings { get; private set; } = new();

    public static void Load()
    {
        Core.Documents.TextFile.EnsureCodePagesRegistered();
        Settings = Store.Load();
    }

    public static void Save() => Store.Save(Settings);

    /// <summary>Puts back a settings object that was captured earlier.</summary>
    public static void Replace(AppSettings settings) => Settings = settings;

    /// <summary>Applies a change and persists it, keeping call sites short.</summary>
    public static void Update(Action<AppSettings> change)
    {
        change(Settings);
        Save();
    }
}
