namespace MDRead.Core.Settings;

/// <summary>
/// Reads and writes <see cref="AppSettings"/> from the per-user configuration
/// folder. Best effort: a read-only profile still lets the app run, it just
/// forgets its preferences between sessions.
/// </summary>
public sealed class SettingsStore
{
    public SettingsStore(string? directory = null)
    {
        DirectoryPath = directory ?? Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData,
                                     Environment.SpecialFolderOption.Create),
            "MDRead");
    }

    public string DirectoryPath { get; }

    public string FilePath => Path.Combine(DirectoryPath, "settings.json");

    public AppSettings Load()
    {
        try
        {
            if (!File.Exists(FilePath))
                return new AppSettings();

            return AppSettings.FromJson(File.ReadAllText(FilePath));
        }
        catch (IOException)
        {
            return new AppSettings();
        }
        catch (UnauthorizedAccessException)
        {
            return new AppSettings();
        }
    }

    /// <summary>Returns false when the settings could not be persisted.</summary>
    public bool Save(AppSettings settings)
    {
        try
        {
            Directory.CreateDirectory(DirectoryPath);

            // Write beside the real file and swap, so a crash mid-write cannot
            // leave a half-written settings file behind.
            var temporary = FilePath + ".tmp";
            File.WriteAllText(temporary, settings.ToJson());
            File.Move(temporary, FilePath, overwrite: true);
            return true;
        }
        catch (IOException)
        {
            return false;
        }
        catch (UnauthorizedAccessException)
        {
            return false;
        }
    }

    /// <summary>Adds a path to the front of the recent list, keeping it de-duplicated.</summary>
    public static void RememberRecentFile(AppSettings settings, string path, int limit = 12)
    {
        settings.RecentFiles.RemoveAll(p => string.Equals(p, path, StringComparison.OrdinalIgnoreCase));
        settings.RecentFiles.Insert(0, path);

        while (settings.RecentFiles.Count > limit)
            settings.RecentFiles.RemoveAt(settings.RecentFiles.Count - 1);
    }
}
