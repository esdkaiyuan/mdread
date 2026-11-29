using System.Text;
using System.Text.RegularExpressions;
using Avalonia;
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Interactivity;
using Avalonia.Markup.Xaml;
using Avalonia.Media;
using Avalonia.Platform.Storage;
using Avalonia.Styling;
using Avalonia.Threading;
using MDRead.App.Dialogs;
using MDRead.App.Localization;
using MDRead.App.Services;
using MDRead.Core.Documents;
using MDRead.Core.Export;
using MDRead.Core.Markdown;
using MDRead.Core.Search;
using MDRead.Core.Settings;

namespace MDRead.App.Views;

/// <summary>
/// The application shell: open documents, the commands every surface calls, and
/// the wiring between the editor, the preview and the side panel.
/// </summary>
public partial class MainView : UserControl, IMainCommands
{
    private readonly List<MarkdownDocument> _documents = [];
    private readonly DispatcherTimer _refresh;

    private MarkdownDocument? _active;
    private ViewMode _viewMode = ViewMode.SplitVertical;
    private int _untitledCounter;
    private bool _compact;

    public MainView()
    {
        InitializeComponent();

        _refresh = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(200) };
        _refresh.Tick += (_, _) =>
        {
            _refresh.Stop();
            RefreshPreview();
        };

        WireUp();
        ApplySettings();
        NewDocument();
        RestoreWorkspace();
    }

    private Window? Owner => TopLevel.GetTopLevel(this) as Window;

    // ---------------------------------------------------------------- wiring

    private void WireUp()
    {
        Ribbon.Commands = this;
        Ribbon.Rebuild();

        SidePanel.Commands = this;
        SidePanel.Rebuild();
        SidePanel.CollapseRequested += (_, _) => ToggleFilePanel();
        SidePanel.FileActivated += OpenFile;
        SidePanel.HeadingActivated += line => EditorView.ScrollToLine(line);
        SidePanel.SearchRequested += OnSearchRequested;
        SidePanel.ReplaceAllRequested += OnReplaceAll;
        SidePanel.ResultActivated += OnResultActivated;

        EditorView.TextEdited += (_, _) => ScheduleRefresh();
        EditorView.CaretMoved += (_, _) => UpdateStatus();

        Status.EncodingButtonClicked += (_, _) => ShowEncodingMenu();
        Status.LineEndingButtonClicked += (_, _) => ShowLineEndingMenu();
        Status.ViewModeButtonClicked += (_, _) => CycleViewMode();

        Localizer.LanguageChanged += (_, _) => RebuildTexts();

        AddHandler(KeyDownEvent, OnWindowKeyDown, RoutingStrategies.Tunnel);
        SizeChanged += (_, e) => ApplyResponsiveLayout(e.NewSize.Width);
    }

    private void ApplySettings()
    {
        EditorView.ApplySettings(AppState.Settings);
        _viewMode = AppState.Settings.ViewMode;
        ApplyViewMode();

        SidePanel.IsVisible = AppState.Settings.ShowFilePanel;
        Ribbon.FilePanelVisible = AppState.Settings.ShowFilePanel;
        Ribbon.OutlinePanelVisible = AppState.Settings.ShowOutlinePanel;
        Ribbon.ViewMode = _viewMode;
    }

    private void RestoreWorkspace()
    {
        var workspace = AppState.Settings.WorkspaceDirectory;
        if (!string.IsNullOrEmpty(workspace) && Directory.Exists(workspace))
            SidePanel.SetRoot(workspace);
        else
            SidePanel.SetRoot(null);
    }

    private void RebuildTexts()
    {
        Ribbon.Rebuild();
        SidePanel.Rebuild();
        Status.Rebuild();
        RebuildTabs();
    }

    // ------------------------------------------------------------- documents

    public void NewDocument()
    {
        _untitledCounter++;
        var name = _untitledCounter == 1
            ? Localizer.T("Status.Untitled")
            : $"{Localizer.T("Status.Untitled")} {_untitledCounter}";

        var document = new MarkdownDocument(displayName: name);
        _documents.Add(document);
        Activate(document);
        EditorView.FocusEditor();
    }

    public void OpenDocument() => _ = OpenDocumentAsync();

    private async Task OpenDocumentAsync()
    {
        if (Owner is not { } owner)
            return;

        var files = await owner.StorageProvider.OpenFilePickerAsync(new FilePickerOpenOptions
        {
            Title = Localizer.T("FilePicker.OpenMarkdown"),
            AllowMultiple = true,
            FileTypeFilter =
            [
                new FilePickerFileType(Localizer.T("FilePicker.MarkdownFilter"))
                {
                    Patterns = ["*.md", "*.markdown", "*.mdown", "*.txt"],
                },
            ],
        });

        foreach (var file in files)
        {
            var path = file.TryGetLocalPath();
            if (!string.IsNullOrEmpty(path))
                OpenPath(path);
        }
    }

    public void OpenFile(string path) => OpenPath(path);

    private void OpenPath(string path)
    {
        var existing = _documents.FirstOrDefault(
            d => string.Equals(d.FilePath, path, StringComparison.OrdinalIgnoreCase));
        if (existing is not null)
        {
            Activate(existing);
            return;
        }

        try
        {
            var document = MarkdownDocument.FromFile(path);

            // Opening the first file should not leave a blank "Untitled" tab
            // behind; the untouched buffer is what that tab was for.
            var blank = _documents.Count == 1
                        && _documents[0].IsUntitled
                        && !_documents[0].IsModified
                        && _documents[0].Text.Length == 0
                ? _documents[0]
                : null;

            _documents.Add(document);
            if (blank is not null)
                _documents.Remove(blank);

            Activate(document);

            SettingsStore.RememberRecentFile(AppState.Settings, path);
            AppState.Save();
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            _ = DialogKit.AskAsync(Owner!, "MDRead", ex.Message,
                new DialogButton(Localizer.T("Dlg.Close"), "ok", IsDefault: true, IsAccent: true));
        }
    }

    private void Activate(MarkdownDocument document)
    {
        _active = document;
        EditorView.Attach(document);
        RebuildTabs();
        RefreshPreview(force: true);
        EditorView.RefreshTheme();
        UpdateStatus();
    }

    public void CloseDocument()
    {
        if (_active is not null)
            _ = CloseAsync(_active);
    }

    private async Task CloseAsync(MarkdownDocument document)
    {
        if (!await EnsureSavedAsync(document))
            return;

        _documents.Remove(document);

        if (_documents.Count == 0)
        {
            _untitledCounter = 0;
            NewDocument();
            return;
        }

        if (ReferenceEquals(_active, document))
            Activate(_documents[^1]);
        else
            RebuildTabs();
    }

    private async Task<bool> EnsureSavedAsync(MarkdownDocument document)
    {
        if (!document.IsModified)
            return true;

        if (Owner is not { } owner)
            return true;

        var choice = await DialogKit.AskAsync(
            owner,
            Localizer.T("Dlg.UnsavedTitle"),
            $"{document.DisplayName}\n\n{Localizer.T("Dlg.UnsavedBody")}",
            new DialogButton(Localizer.T("Dlg.Save"), "save", IsDefault: true, IsAccent: true),
            new DialogButton(Localizer.T("Dlg.Discard"), "discard"),
            new DialogButton(Localizer.T("Dlg.Cancel"), "cancel"));

        return choice switch
        {
            "save" => await SaveAsync(document),
            "discard" => true,
            _ => false,
        };
    }

    public void SaveDocument() => _ = SaveAsync(_active);

    public void SaveDocumentAs() => _ = SaveAsync(_active, forcePicker: true);

    private async Task<bool> SaveAsync(MarkdownDocument? document, bool forcePicker = false)
    {
        if (document is null)
            return false;

        var path = document.FilePath;
        if (forcePicker || path is null)
        {
            if (Owner is not { } owner)
                return false;

            var file = await owner.StorageProvider.SaveFilePickerAsync(new FilePickerSaveOptions
            {
                Title = Localizer.T("FilePicker.SaveMarkdown"),
                SuggestedFileName = document.IsUntitled
                    ? "untitled.md"
                    : Path.GetFileName(document.FilePath),
                DefaultExtension = "md",
                FileTypeChoices =
                [
                    new FilePickerFileType(Localizer.T("FilePicker.MarkdownFilter"))
                    {
                        Patterns = ["*.md", "*.markdown"],
                    },
                ],
            });

            path = file?.TryGetLocalPath();
            if (string.IsNullOrEmpty(path))
                return false;
        }

        try
        {
            document.Save(path);
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            if (Owner is { } errorOwner)
            {
                await DialogKit.AskAsync(errorOwner, "MDRead", ex.Message,
                    new DialogButton(Localizer.T("Dlg.Close"), "ok", IsDefault: true, IsAccent: true));
            }

            return false;
        }

        SettingsStore.RememberRecentFile(AppState.Settings, path!);
        AppState.Save();
        RebuildTabs();
        UpdateStatus();
        return true;
    }

    /// <summary>Called by the window before it closes; false cancels the close.</summary>
    public async Task<bool> CanCloseAsync()
    {
        foreach (var document in _documents.ToList())
        {
            if (!await EnsureSavedAsync(document))
                return false;
        }

        return true;
    }

    // -------------------------------------------------------------- rendering

    private void ScheduleRefresh()
    {
        _refresh.Stop();
        _refresh.Start();
    }

    private void RefreshPreview(bool force = false)
    {
        if (_active is null)
            return;

        PreviewView.Render(_active.Text, _active.DirectoryPath, keepScrollPosition: !force);

        var outline = MarkdownService.ExtractOutline(_active.Text);
        SidePanel.SetOutline(outline);
        UpdateCounts();
        UpdateStatus();
    }

    private void UpdateCounts()
    {
        if (_active is null)
        {
            Status.SetCounts(0, 0);
            return;
        }

        var text = _active.Text;
        var words = Regex.Matches(text, @"[\p{L}\p{N}]+").Count;
        Status.SetCounts(words, text.Length);
    }

    private void UpdateStatus()
    {
        if (_active is null)
            return;

        Status.SetCaret(EditorView.CaretLine, EditorView.CaretColumn);
        Status.SetDocument(_active.DisplayName, _active.Encoding, _active.LineEnding, _active.IsModified);
        UpdateCounts();
    }

    private void RebuildTabs()
    {
        DocumentTabs.Children.Clear();

        foreach (var document in _documents)
        {
            var label = new TextBlock
            {
                Text = document.DisplayName + (document.IsModified ? " •" : string.Empty),
                VerticalAlignment = Avalonia.Layout.VerticalAlignment.Center,
                FontSize = 12.5,
            };

            var row = new StackPanel
            {
                Orientation = Avalonia.Layout.Orientation.Horizontal,
                Spacing = 6,
                Children = { label },
            };

            var tab = new Button
            {
                Content = row,
                Classes = { "documentTab" },
                Padding = new Thickness(10, 4),
            };

            if (ReferenceEquals(document, _active))
                tab.Classes.Add("active");

            ToolTip.SetTip(tab, document.FilePath ?? document.DisplayName);
            tab.Click += (_, _) => Activate(document);

            var close = new Button
            {
                Content = "×",
                Classes = { "tabClose" },
                FontSize = 13,
                Padding = new Thickness(3, 0),
                VerticalAlignment = Avalonia.Layout.VerticalAlignment.Center,
            };
            close.Click += (_, _) => _ = CloseAsync(document);
            row.Children.Add(close);

            DocumentTabs.Children.Add(tab);
        }
    }

    // ------------------------------------------------------------ view modes

    public void SetViewMode(ViewMode mode) => CycleViewMode(mode);

    private void CycleViewMode() => CycleViewMode(null);

    private void CycleViewMode(ViewMode? requested)
    {
        _viewMode = requested ?? _viewMode switch
        {
            ViewMode.Editor => ViewMode.SplitVertical,
            ViewMode.SplitVertical => ViewMode.Preview,
            _ => ViewMode.Editor,
        };

        ApplyViewMode();

        Ribbon.ViewMode = _viewMode;
        Status.SetViewMode(_viewMode);
        AppState.Update(s => s.ViewMode = _viewMode);
    }

    /// <summary>
    /// A narrow window only has room for one pane. The chosen view mode is kept,
    /// not overwritten, so widening the window brings the split back.
    /// </summary>
    private void ApplyResponsiveLayout(double width)
    {
        var compact = width < 780;
        if (compact == _compact)
            return;

        _compact = compact;

        SidePanel.IsVisible = !compact && AppState.Settings.ShowFilePanel;
        ApplyViewMode();
    }

    private void ApplyViewMode()
    {
        var mode = _compact ? ViewMode.Editor : _viewMode;
        var showEditor = mode is ViewMode.Editor or ViewMode.SplitVertical or ViewMode.SplitHorizontal;
        var showPreview = mode is ViewMode.Preview or ViewMode.SplitVertical or ViewMode.SplitHorizontal;
        var split = showEditor && showPreview;

        EditorHost.IsVisible = showEditor;
        PreviewHost.IsVisible = showPreview;
        EditorSplitter.IsVisible = split;
        EditorSplitter.Width = split ? 1 : 0;

        WorkArea.ColumnDefinitions[0].Width = showEditor ? new GridLength(1, GridUnitType.Star) : new GridLength(0);
        WorkArea.ColumnDefinitions[1].Width = split ? new GridLength(1) : new GridLength(0);
        WorkArea.ColumnDefinitions[2].Width = showPreview ? new GridLength(1, GridUnitType.Star) : new GridLength(0);

        Ribbon.ViewMode = _viewMode;
        // The status bar reports what is on screen, which on a narrow window is
        // the editor alone even when the saved preference is a split.
        Status.SetViewMode(_compact ? ViewMode.Editor : _viewMode);
    }

    // --------------------------------------------------------------- commands

    public void Undo() => EditorView.Undo();

    public void Redo() => EditorView.Redo();

    public void Cut() => EditorView.Cut();

    public void Copy() => EditorView.Copy();

    public void Paste() => EditorView.Paste();

    public void ToggleBold() => EditorView.WrapSelection("**", "**", "bold text");

    public void ToggleItalic() => EditorView.WrapSelection("*", "*", "italic text");

    public void ToggleStrikethrough() => EditorView.WrapSelection("~~", "~~", "struck text");

    public void ToggleInlineCode() => EditorView.WrapSelection("`", "`", "code");

    public void SetHeadingLevel(int level) => EditorView.SetHeadingLevel(level);

    public void ToggleBulletList() => EditorView.ToggleLinePrefix("- ");

    public void ToggleNumberedList() => EditorView.ToggleLinePrefix("1. ");

    public void ToggleTaskList() => EditorView.ToggleLinePrefix("- [ ] ");

    public void ToggleQuote() => EditorView.ToggleLinePrefix("> ");

    public void InsertLink()
    {
        var selected = EditorView.SelectedText;
        var text = string.IsNullOrEmpty(selected) ? "link text" : selected;
        EditorView.InsertText($"[{text}](https://)");
    }

    public void InsertImage() => _ = InsertImageAsync();

    private async Task InsertImageAsync()
    {
        if (Owner is not { } owner)
            return;

        var request = await InsertDialogs.ShowImageAsync(owner);
        if (request is null)
            return;

        var reference = MakeRelativeReference(request.Path);
        var alt = string.IsNullOrWhiteSpace(request.AltText) ? Path.GetFileNameWithoutExtension(request.Path) : request.AltText;
        EditorView.InsertText($"![{alt}]({reference})");
    }

    /// <summary>
    /// Turns an absolute path into one relative to the document, so a note and its
    /// images stay together when the folder moves.
    /// </summary>
    private string MakeRelativeReference(string absolutePath)
    {
        var directory = _active?.DirectoryPath;
        if (directory is null)
            return absolutePath;

        try
        {
            var relative = Path.GetRelativePath(directory, absolutePath).Replace('\\', '/');
            return relative.Contains(' ') ? $"<{relative}>" : relative;
        }
        catch (ArgumentException)
        {
            return absolutePath;
        }
    }

    public void InsertTable() => _ = InsertTableAsync();

    private async Task InsertTableAsync()
    {
        if (Owner is not { } owner)
            return;

        var request = await InsertDialogs.ShowTableAsync(owner);
        if (request is null)
            return;

        var builder = new StringBuilder();
        builder.AppendLine();

        var header = Enumerable.Range(1, request.Columns).Select(i => $" Column {i} ");
        builder.Append('|').Append(string.Join('|', header)).AppendLine("|");
        builder.Append('|').Append(string.Join('|', Enumerable.Repeat(" --- ", request.Columns))).AppendLine("|");

        var bodyRows = request.HeaderRow ? request.Rows - 1 : request.Rows;
        for (var r = 0; r < Math.Max(0, bodyRows); r++)
            builder.Append('|').Append(string.Join('|', Enumerable.Repeat("     ", request.Columns))).AppendLine("|");

        builder.AppendLine();
        EditorView.InsertText(builder.ToString());
    }

    public void InsertCodeBlock()
    {
        var selected = EditorView.SelectedText;
        EditorView.InsertText($"```\n{(string.IsNullOrEmpty(selected) ? string.Empty : selected)}\n```\n");
    }

    public void InsertHorizontalRule() => EditorView.InsertText("\n---\n");

    public void InsertDate() => EditorView.InsertText(DateTime.Now.ToString("yyyy-MM-dd"));

    public void OpenFolder() => _ = OpenFolderAsync();

    private async Task OpenFolderAsync()
    {
        if (Owner is not { } owner)
            return;

        var folders = await owner.StorageProvider.OpenFolderPickerAsync(new FolderPickerOpenOptions
        {
            Title = Localizer.T("FilePicker.ChooseFolder"),
            AllowMultiple = false,
        });

        var path = folders.Count > 0 ? folders[0].TryGetLocalPath() : null;
        if (string.IsNullOrEmpty(path))
            return;

        SidePanel.SetRoot(path);
        SidePanel.Show(PanelKind.Files);
        SidePanel.IsVisible = true;
        AppState.Update(s =>
        {
            s.WorkspaceDirectory = path;
            s.ShowFilePanel = true;
        });
        Ribbon.FilePanelVisible = true;
    }

    public void ToggleFilePanel()
    {
        var visible = !SidePanel.IsVisible || !AppState.Settings.ShowFilePanel;
        SidePanel.IsVisible = visible;
        Ribbon.FilePanelVisible = visible;
        AppState.Update(s => s.ShowFilePanel = visible);
        Ribbon.Rebuild();
    }

    public void ToggleOutlinePanel()
    {
        // If the panel is already showing the outline, the command hides it;
        // otherwise it brings the outline forward.
        var alreadyShowing = SidePanel.IsVisible && SidePanel.CurrentPanel == PanelKind.Outline;
        var visible = !alreadyShowing;

        SidePanel.IsVisible = visible;
        if (visible)
            SidePanel.Show(PanelKind.Outline);

        Ribbon.OutlinePanelVisible = visible;
        AppState.Update(s => s.ShowOutlinePanel = visible);
        Ribbon.Rebuild();
    }

    public void CycleTheme()
    {
        var next = AppState.Settings.Theme switch
        {
            "system" => "light",
            "light" => "dark",
            _ => "system",
        };

        AppState.Update(s => s.Theme = next);
        ApplyTheme();
    }

    private void ApplyTheme()
    {
        if (Application.Current is not { } app)
            return;

        app.RequestedThemeVariant = AppState.Settings.Theme switch
        {
            "light" => ThemeVariant.Light,
            "dark" => ThemeVariant.Dark,
            _ => ThemeVariant.Default,
        };

        // Colours resolved at render time are baked into the controls, so the
        // preview and the syntax colours have to be produced again.
        EditorView.RefreshTheme();
        RefreshPreview(force: true);
    }

    public void ShowLanguageChooser() => _ = ShowLanguageAsync();

    private async Task ShowLanguageAsync()
    {
        if (Owner is not { } owner)
            return;

        var code = await LanguageDialog.ShowAsync(owner);
        if (code is not null)
            SetLanguage(code);
    }

    public void SetLanguage(string language)
    {
        AppState.Update(s => s.Language = language);
        Localizer.SetLanguage(language);
    }

    public void OpenSettings() => _ = OpenSettingsAsync();

    private async Task OpenSettingsAsync()
    {
        if (Owner is not { } owner)
            return;

        var previousTheme = AppState.Settings.Theme;
        var previousLanguage = AppState.Settings.Language;

        var updated = await SettingsDialog.ShowAsync(owner, AppState.Settings);
        if (updated is null)
            return;

        AppState.Save();
        ApplySettings();

        if (updated.Theme != previousTheme)
            ApplyTheme();

        if (updated.Language != previousLanguage)
            Localizer.SetLanguage(updated.Language);

        EditorView.FocusEditor();
    }

    public void ShowAbout() => _ = ShowAboutAsync();

    private async Task ShowAboutAsync()
    {
        if (Owner is { } owner)
            await AboutDialog.ShowAsync(owner);
    }

    public void ShowShortcuts() => _ = ShowShortcutsAsync();

    private async Task ShowShortcutsAsync()
    {
        if (Owner is not { } owner)
            return;

        const string shortcuts = """
            Ctrl+N    New document
            Ctrl+O    Open file
            Ctrl+S    Save
            Ctrl+Shift+S  Save as
            Ctrl+E    Export
            Ctrl+B    Bold
            Ctrl+I    Italic
            Ctrl+`    Inline code
            Ctrl+F    Search
            Ctrl+1..3 Heading level
            Ctrl+Shift+P  Toggle preview
            Ctrl+0    Toggle side panel
            F1        About
            """;

        await DialogKit.AskAsync(owner, Localizer.T("Dlg.Shortcuts"), shortcuts,
            new DialogButton(Localizer.T("Dlg.Close"), "ok", IsDefault: true, IsAccent: true));
    }

    public void ExportDocument() => _ = ExportAsync();

    private async Task ExportAsync()
    {
        if (_active is null || Owner is not { } owner)
            return;

        var request = await ExportDialog.ShowAsync(owner, _active.FilePath, _active.DisplayName);
        if (request is null)
            return;

        try
        {
            if (request.AsHtml)
            {
                var html = HtmlExporter.ToStandaloneHtml(_active.Text, _active.DisplayName, request.Theme);
                await File.WriteAllTextAsync(request.Path, html, new UTF8Encoding(false));
            }
            else
            {
                await File.WriteAllTextAsync(request.Path, _active.Text, new UTF8Encoding(false));
            }
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            await DialogKit.AskAsync(owner, Localizer.T("Dlg.Export"), ex.Message,
                new DialogButton(Localizer.T("Dlg.Close"), "ok", IsDefault: true, IsAccent: true));
        }
    }

    // ------------------------------------------------------------ search

    private void OnSearchRequested(string query, SearchOptions options, SearchScope scope)
    {
        if (_active is null)
            return;

        if (scope == SearchScope.Document)
        {
            var matches = SearchService.FindAll(_active.Text, query, options);
            var items = matches
                .Select(m => new SearchResultItem(
                    $"{m.Line}: {m.LineText.Trim()}",
                    Localizer.T("Status.Line") + " " + m.Line,
                    null,
                    m.Line,
                    m.Start,
                    m.Length))
                .ToList();

            SidePanel.SetSearchResults(items);
            SidePanel.UpdateSearchSummary(matches.Count);
            return;
        }

        var root = AppState.Settings.WorkspaceDirectory;
        if (string.IsNullOrEmpty(root))
        {
            SidePanel.SetSearchResults([], Localizer.T("Panel.NoFolderSearch"));
            return;
        }

        var hits = SearchService.SearchFolder(root, query, options);
        var results = hits
            .Select(h => new SearchResultItem(
                Path.GetFileName(h.FilePath),
                $"{h.Line}: {h.LineText.Trim()}",
                h.FilePath,
                h.Line,
                0,
                query.Length))
            .ToList();

        SidePanel.SetSearchResults(results);
        SidePanel.UpdateSearchSummary(hits.Count);
    }

    private void OnResultActivated(SearchResultItem item)
    {
        if (!string.IsNullOrEmpty(item.FilePath))
            OpenPath(item.FilePath);

        if (_active is null)
            return;

        if (item.Length > 0)
            EditorView.SelectRange(item.Offset, item.Length);
        else
            EditorView.ScrollToLine(item.Line);
    }

    private void OnReplaceAll(string query, SearchOptions options)
    {
        if (_active is null || string.IsNullOrEmpty(query))
            return;

        var matches = SearchService.FindAll(_active.Text, query, options);
        if (matches.Count == 0)
            return;

        var replacement = SidePanel.ReplaceBoxText;
        var document = EditorView.InnerEditor.Document;

        // Replace from the end so earlier offsets stay valid, and do it on the
        // editor's document so the whole change is a single undo step.
        document.BeginUpdate();
        try
        {
            for (var i = matches.Count - 1; i >= 0; i--)
                document.Replace(matches[i].Start, matches[i].Length, replacement);
        }
        finally
        {
            document.EndUpdate();
        }

        SidePanel.SetSearchResults([]);
        RefreshPreview(force: true);
    }

    // --------------------------------------------------------- caret & menus

    private void ShowEncodingMenu()
    {
        if (_active is null || Owner is not { } owner)
            return;

        var flyout = new MenuFlyout();
        foreach (var encoding in TextEncodingInfo.All)
        {
            var available = encoding.IsAvailable;
            var item = new MenuItem
            {
                Header = encoding.Name,
                IsEnabled = available,
                ToggleType = MenuItemToggleType.Radio,
                IsChecked = encoding.CodePage == _active.Encoding.CodePage
                            && encoding.WritesBom == _active.Encoding.WritesBom,
            };

            item.Click += (_, _) =>
            {
                _active.ReloadWithEncoding(encoding);
                EditorView.Attach(_active);
                RefreshPreview(force: true);
                UpdateStatus();
            };

            flyout.Items.Add(item);
        }

        flyout.ShowAt(Status, true);
    }

    private void ShowLineEndingMenu()
    {
        if (_active is null)
            return;

        var flyout = new MenuFlyout();
        foreach (var (ending, name) in new[]
                 {
                     (LineEnding.Lf, "LF"),
                     (LineEnding.CrLf, "CRLF"),
                     (LineEnding.Cr, "CR"),
                 })
        {
            var item = new MenuItem
            {
                Header = name,
                ToggleType = MenuItemToggleType.Radio,
                IsChecked = _active.LineEnding == ending,
            };

            item.Click += (_, _) =>
            {
                var offset = EditorView.InnerEditor.CaretOffset;
                _active.SetLineEnding(ending);
                EditorView.Attach(_active);
                EditorView.SelectRange(offset, 0, focus: false);
                UpdateStatus();
            };

            flyout.Items.Add(item);
        }

        flyout.ShowAt(Status, true);
    }

    // ------------------------------------------------------------ shortcuts

    private void OnWindowKeyDown(object? sender, KeyEventArgs e)
    {
        if (!e.KeyModifiers.HasFlag(KeyModifiers.Control))
            return;

        var shift = e.KeyModifiers.HasFlag(KeyModifiers.Shift);

        switch (e.Key)
        {
            case Key.N:
                NewDocument();
                break;
            case Key.O:
                OpenDocument();
                break;
            case Key.S:
                if (shift)
                    SaveDocumentAs();
                else
                    SaveDocument();
                break;
            case Key.E:
                ExportDocument();
                break;
            case Key.B:
                ToggleBold();
                break;
            case Key.I:
                ToggleItalic();
                break;
            case Key.F:
                SidePanel.IsVisible = true;
                SidePanel.FocusSearch();
                break;
            case Key.D1:
                SetHeadingLevel(1);
                break;
            case Key.D2:
                SetHeadingLevel(2);
                break;
            case Key.D3:
                SetHeadingLevel(3);
                break;
            case Key.D0:
                ToggleFilePanel();
                break;
            case Key.P:
                if (shift)
                {
                    CycleViewMode(ViewMode.Editor);
                    break;
                }

                return;
            default:
                return;
        }

        e.Handled = true;
    }
}
