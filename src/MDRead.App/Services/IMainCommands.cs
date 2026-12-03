using MDRead.Core.Settings;

namespace MDRead.App.Services;

/// <summary>
/// Everything the ribbon, the panels and the shortcuts can ask the window to do.
/// </summary>
/// <remarks>
/// The views call this instead of wiring a dozen events each. One interface also
/// means a command exists in exactly one place, which is what keeps the menu, the
/// keyboard and the ribbon from drifting apart.
/// </remarks>
public interface IMainCommands
{
    void NewDocument();

    void OpenDocument();

    void SaveDocument();

    void SaveDocumentAs();

    void ExportDocument();

    void CloseDocument();

    void OpenSettings();

    void ShowAbout();

    void ShowShortcuts();

    void ShowLanguageChooser();

    void Undo();

    void Redo();

    void Cut();

    void Copy();

    void Paste();

    void ToggleBold();

    void ToggleItalic();

    void ToggleStrikethrough();

    void ToggleInlineCode();

    void SetHeadingLevel(int level);

    void ToggleBulletList();

    void ToggleNumberedList();

    void ToggleTaskList();

    void ToggleQuote();

    void InsertLink();

    void InsertImage();

    void InsertTable();

    void InsertCodeBlock();

    void InsertHorizontalRule();

    void InsertDate();

    void ToggleFilePanel();

    /// <summary>Brings one page of the side panel to the front.</summary>
    void ShowPanel(PanelKind kind);

    void SetViewMode(ViewMode mode);

    void CycleTheme();

    void OpenFolder();

    void OpenFile(string path);

    void ShowRecentFiles();

    void ReloadDocument();
}
