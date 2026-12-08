using System.Text;
using Avalonia;
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Interactivity;
using Avalonia.Markup.Xaml;
using Avalonia.Media;
using Avalonia.Platform.Storage;
using Avalonia.Styling;
using Avalonia.Threading;
using MDRead.App.Controls;
using MDRead.App.Dialogs;
using MDRead.App.Export;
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
    private bool _compact;
    private CancellationTokenSource? _folderSearch;
    private DialogHost? _dialogs;
    private int _wordCount;
    private int _charCount;

    /// <summary>
    /// How much of the split the editor takes, as a fraction of the two panes.
    /// </summary>
    private double _editorSplit = 0.5;

    public MainView()
    {
        InitializeComponent();

        // On a phone this is the root of the whole interface, so the setting
        // belongs here as well as on the desktop window.
        TextRendering.UseGreyAntialiasing(this);

        _refresh = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(200) };
        _refresh.Tick += (_, _) =>
        {
            _refresh.Stop();
            RefreshPreview();
        };

        WireUp();
        ApplySettings();
        EditorView.SetPlaceholder(Localizer.T("Editor.Placeholder"));
        NewDocument();
        RestoreWorkspace();

        if (LaunchOptions.OpenPanel)
        {
            // After the first layout pass, otherwise the responsive rule that runs
            // on that pass would fold the panel away again.
            Dispatcher.UIThread.Post(() => SetPanelVisible(true, persist: false),
                                     DispatcherPriority.Loaded);
        }

        if (LaunchOptions.Dialog is { } startupDialog)
        {
            // Same reason: the card needs the view measured to size itself.
            Dispatcher.UIThread.Post(() => ShowStartupDialog(startupDialog),
                                     DispatcherPriority.Loaded);
        }
    }

    /// <summary>
    /// Closes whatever dialog is in front, as the cancel button would. Exposed so
    /// the screenshot harness can prove a card can be dismissed and the document
    /// underneath still works.
    /// </summary>
    public void DismissTopDialog() => Dialogs?.DismissTop();

    /// <summary>
    /// Opens one dialog from the command line. It exists so the in-view card can
    /// be photographed without a person clicking through to it, which is the only
    /// way to check the phone layout from a build script.
    /// </summary>
    private void ShowStartupDialog(string name)
    {
        switch (name)
        {
            case "about":
                ShowAbout();
                break;
            case "settings":
                OpenSettings();
                break;
            case "export":
                ExportDocument();
                break;
            case "recent":
                ShowRecentFiles();
                break;
            case "shortcuts":
                ShowShortcuts();
                break;
            case "language":
                ShowLanguageChooser();
                break;
            case "unsaved":
                // Draws the same three-button card the close path uses, without
                // dirtying a real buffer — a probe that edits a document can end
                // up saving it, and a screenshot run must not write anything.
                if (Dialogs is { } unsavedHost)
                {
                    var label = _active?.DisplayName ?? Localizer.T("Status.Untitled");
                    _ = DialogKit.AskAsync(unsavedHost,
                        Localizer.T("Dlg.UnsavedTitle"),
                        $"{label}\n\n{Localizer.T("Dlg.UnsavedBody")}",
                        new DialogButton(Localizer.T("Dlg.Save"), "save", IsDefault: true, IsAccent: true),
                        new DialogButton(Localizer.T("Dlg.Discard"), "discard", IsDanger: true),
                        new DialogButton(Localizer.T("Dlg.Cancel"), "cancel"));
                }

                break;
        }
    }

    /// <summary>
    /// The host that can show a file picker. It is the window on a desktop and
    /// the single view on a phone, which is why the pickers do not go through
    /// <see cref="Dialogs"/> — that would leave Open and Save dead on a phone.
    /// </summary>
    private TopLevel? Host => TopLevel.GetTopLevel(this);

    /// <summary>
    /// Where dialogs go. Built on first use: the control has no top level until
    /// it is attached, and on a phone that top level is a view rather than a
    /// window, which is what makes the host draw cards instead of opening one.
    /// </summary>
    private DialogHost? Dialogs
    {
        get
        {
            if (_dialogs is not null)
                return _dialogs;

            if (TopLevel.GetTopLevel(this) is not { } host)
                return null;

            _dialogs = new DialogHost(host, DialogLayer,
                preferLayer: LaunchOptions.OverlayDialogs);

            return _dialogs;
        }
    }

    /// <summary>Named columns do not generate fields, so the first one is reached by index.</summary>
    private ColumnDefinition PanelColumn => ShellGrid.ColumnDefinitions[0];

    // ---------------------------------------------------------------- wiring

    private void WireUp()
    {
        Ribbon.Commands = this;
        Ribbon.Rebuild();

        SidePanel.Commands = this;
        SidePanel.Rebuild();
        SidePanel.CollapseRequested += (_, _) => ToggleFilePanel();
        SidePanel.FileActivated += OpenFile;
        SidePanel.HeadingActivated += OnHeadingActivated;
        SidePanel.SearchRequested += OnSearchRequested;
        SidePanel.ReplaceAllRequested += OnReplaceAll;
        SidePanel.ResultActivated += OnResultActivated;
        SidePanel.PanelChanged += OnPanelChanged;

        EditorView.TextEdited += (_, _) => ScheduleRefresh();
        EditorView.CaretMoved += (_, _) =>
        {
            UpdateStatus();
            FollowOutlineWithCaret();
        };

        Status.EncodingButtonClicked += ShowEncodingMenu;
        Status.LineEndingButtonClicked += ShowLineEndingMenu;
        Status.ViewModeButtonClicked += ShowViewModeMenu;

        Localizer.LanguageChanged += (_, _) => RebuildTexts();

        // In compact mode the panel is a sheet, so tapping the scrim behind it
        // has to be what closes it.
        PanelScrim.PointerPressed += (_, _) => SetPanelVisible(false, persist: false);
        PanelSplitter.PointerReleased += OnPanelSplitterMoved;
        EditorSplitter.PointerReleased += (_, _) => RememberEditorSplit();

        AddHandler(KeyDownEvent, OnWindowKeyDown, RoutingStrategies.Tunnel);
        SizeChanged += (_, e) => ApplyResponsiveLayout(e.NewSize.Width);

        if (LaunchOptions.Tab is { } tab)
        {
            // After the responsive pass has run: it decides whether the band is
            // folded, and folding it here would undo the tab that was asked for.
            Dispatcher.UIThread.Post(() => Ribbon.SelectTab(tab), DispatcherPriority.Loaded);
        }

        if (LaunchOptions.MakeDirty)
        {
            // After the document is open. This edits the buffer and nothing else,
            // which is why it is only ever pointed at a scratch copy.
            Dispatcher.UIThread.Post(() => EditorView.InsertText(" "), DispatcherPriority.Loaded);
        }

        if (LaunchOptions.PanelTab is { } panelTab)
        {
            // After the responsive pass has run, for the same reason the ribbon
            // tab is applied there. Asking for a page implies asking for the
            // panel, so the two switches do not have to be given together.
            Dispatcher.UIThread.Post(() => OpenPanelOn(ParsePanelKind(panelTab)),
                                     DispatcherPriority.Loaded);
        }

        if (LaunchOptions.CaretLine is { } caretLine)
        {
            // Moving the caret is what the outline follows, so this is how the
            // two are photographed together.
            Dispatcher.UIThread.Post(() => EditorView.ScrollToLine(caretLine),
                                     DispatcherPriority.Loaded);
        }

        if (LaunchOptions.Filter is { } filter)
        {
            // As if the reader had typed it, so the tree is filtered the same
            // way and the empty state is the one a real filter would produce.
            Dispatcher.UIThread.Post(() => SidePanel.SetFilter(filter),
                                     DispatcherPriority.Loaded);
        }

        if (LaunchOptions.NewDocuments is { } count and > 1)        {
            // After the first document has been dealt with, so that opening a
            // file does not swallow the empty buffers.
            Dispatcher.UIThread.Post(() =>
            {
                for (var i = 1; i < count; i++)
                    NewDocument();
            }, DispatcherPriority.Loaded);
        }
    }

    private static PanelKind ParsePanelKind(string name) => name switch
    {
        "outline" => PanelKind.Outline,
        "search" => PanelKind.Search,
        _ => PanelKind.Files,
    };

    private void ApplySettings()
    {
        EditorView.ApplySettings(AppState.Settings);
        _viewMode = AppState.Settings.ViewMode;
        ApplyViewMode();

        // The page the panel was last on is remembered, so it comes back the way
        // the user left it instead of always starting on the files.
        SidePanel.Show(AppState.Settings.PanelPage);
        SetPanelVisible(LaunchOptions.HidePanel ? false : AppState.Settings.ShowFilePanel,
                        persist: false);

        Ribbon.ViewMode = _viewMode;
        // Built once more so the View tab opens on the mode that was just read,
        // not on the default the band was first built with.
        Ribbon.Rebuild();
    }

    private void RestoreWorkspace()
    {
        // A folder given on the command line stands in for the saved one
        // without being written to the settings file.
        var workspace = LaunchOptions.Workspace ?? AppState.Settings.WorkspaceDirectory;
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
        EditorView.SetPlaceholder(Localizer.T("Editor.Placeholder"));
        RelabelUntitledDocuments();
        RebuildTabs();
    }

    // ------------------------------------------------------------- documents

    public void NewDocument()
    {
        var document = new MarkdownDocument(displayName: NextUntitledName());
        _documents.Add(document);
        Activate(document);
        EditorView.FocusEditor();
    }

    /// <summary>
    /// The name for a new empty buffer. The numbers go to the buffers that are
    /// actually open, so saving "Untitled 2" to a file hands that number back
    /// to the pool instead of leaving a gap in the sequence.
    /// </summary>
    private string NextUntitledName()
    {
        var label = Localizer.T("Status.Untitled");

        return UntitledNaming.Next(
            label,
            _documents.Where(d => d.IsUntitled).Select(d => d.DisplayName));
    }

    /// <summary>
    /// Puts the unsaved buffers into the language that is selected now.
    /// </summary>
    /// <remarks>
    /// A buffer's name is fixed when it is created, so switching language used
    /// to leave "未命名 2" sitting in an English interface. The number is kept:
    /// it belongs to the buffer, not to the word in front of it.
    /// </remarks>
    private void RelabelUntitledDocuments()
    {
        var label = Localizer.T("Status.Untitled");

        foreach (var document in _documents)
        {
            if (!document.IsUntitled)
                continue;

            var current = document.DisplayName;
            var space = current.LastIndexOf(' ');

            document.DisplayName = space > 0 && int.TryParse(current[(space + 1)..], out var number)
                ? $"{label} {number}"
                : label;
        }
    }

    public void OpenDocument() => _ = OpenDocumentAsync();

    private async Task OpenDocumentAsync()
    {
        if (Host is not { } host)
            return;

        var files = await host.StorageProvider.OpenFilePickerAsync(new FilePickerOpenOptions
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
            DismissCompactPanel();
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            // Without a top level there is nowhere to put the message (during
            // shutdown, say); the file simply does not open.
            if (Dialogs is { } dialogs)
            {
                _ = DialogKit.AskAsync(dialogs, "MDRead", ex.Message,
                    new DialogButton(Localizer.T("Dlg.Close"), "ok", IsDefault: true, IsAccent: true));
            }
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

        // Whatever brought the reader here — a tab, a search result, the
        // keyboard — the file tree follows, so the panel always says which note
        // is on screen.
        SidePanel.SetActiveFile(document.FilePath);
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

        // On a phone this used to bail out for want of a window, which turned a
        // close into silent data loss. The host draws a card now, so the
        // question can always be asked.
        if (Dialogs is not { } dialogs)
            return true;

        var choice = await DialogKit.AskAsync(
            dialogs,
            Localizer.T("Dlg.UnsavedTitle"),
            $"{document.DisplayName}\n\n{Localizer.T("Dlg.UnsavedBody")}",
            new DialogButton(Localizer.T("Dlg.Save"), "save", IsDefault: true, IsAccent: true),
            new DialogButton(Localizer.T("Dlg.Discard"), "discard", IsDanger: true),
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
            if (Host is not { } host)
                return false;

            var file = await host.StorageProvider.SaveFilePickerAsync(new FilePickerSaveOptions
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
            if (Dialogs is { } dialogs)
            {
                await DialogKit.AskAsync(dialogs, "MDRead", ex.Message,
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

        PreviewView.Render(_active.Text, _active.DirectoryPath, keepScrollPosition: !force, force: force);

        var outline = MarkdownService.ExtractOutline(_active.Text);
        SidePanel.SetOutline(outline);

        // The outline was rebuilt, so the row that marks the current section
        // has to be marked again against the caret's present position.
        SidePanel.SetActiveHeading(EditorView.CaretLine);

        UpdateCounts();
        UpdateStatus();
    }

    /// <summary>
    /// The outline has to work whichever pane is on screen. Scrolling only the
    /// editor left the command silently doing nothing in preview mode.
    /// </summary>
    private void OnHeadingActivated(OutlineNode heading)
    {
        if (EditorHost.IsVisible)
            EditorView.ScrollToLine(heading.Line);

        if (PreviewHost.IsVisible)
            PreviewView.ScrollToHeading(heading.Text);

        DismissCompactPanel();
    }

    /// <summary>
    /// Keeps the outline pointing at the section the caret is in. The outline
    /// is a map of the document, and a map that does not say where you are
    /// makes the reader count lines to find out.
    /// </summary>
    private void FollowOutlineWithCaret()
    {
        SidePanel.SetActiveHeading(EditorView.CaretLine);
    }

    /// <summary>
    /// Counts the words and characters in the open document.
    /// </summary>
    /// <remarks>
    /// The counting itself lives in <see cref="TextStatistics"/>, where it can
    /// be tested. What matters here is that it does not run on every move of
    /// the caret: the caret moves far more often than the text changes.
    /// </remarks>
    private void UpdateCounts()
    {
        if (_active is null)
        {
            _wordCount = 0;
            _charCount = 0;
        }
        else
        {
            var (words, characters) = TextStatistics.Count(_active.Text);
            _wordCount = words;
            _charCount = characters;
        }

        Status.SetCounts(_wordCount, _charCount);
    }

    private void UpdateStatus()
    {
        if (_active is null)
            return;

        Status.SetCaret(EditorView.CaretLine, EditorView.CaretColumn);
        Status.SetDocument(_active.DisplayName, _active.Encoding, _active.LineEnding, _active.IsModified);

        // The counts are put up from the last count rather than counted again:
        // the caret moves far more often than the text changes.
        Status.SetCounts(_wordCount, _charCount);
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
            };

            var row = new StackPanel
            {
                Orientation = Avalonia.Layout.Orientation.Horizontal,
                Spacing = 6,
                Children = { label },
            };

            // The look of a tab is in Styles/Controls.axaml, so the ribbon, the
            // panel and the document strip cannot drift apart.
            var tab = new Button
            {
                Content = row,
                Classes = { "documentTab" },
            };

            if (ReferenceEquals(document, _active))
                tab.Classes.Add("active");

            ToolTip.SetTip(tab, document.FilePath ?? document.DisplayName);
            tab.Click += (_, _) => Activate(document);

            var close = new Button
            {
                Content = Icons.Mark(Icons.Cross(), size: 10, thickness: 1.3),
                Classes = { "tabClose" },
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
        // The View tab lights the button for the mode in use. The band is built
        // from the values it is given, so without this the buttons kept showing
        // the mode that was current when the tab was last built.
        Ribbon.Rebuild();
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

        Ribbon.SetCompact(compact);
        Status.SetCompact(compact);

        // Widening the window brings back the panel the user had open; narrowing
        // it starts from the document, because a sheet over the text on launch
        // would be the first thing they have to dismiss.
        SetPanelVisible(compact ? false : AppState.Settings.ShowFilePanel, persist: false);
        ApplyViewMode();
    }

    /// <summary>
    /// Shows or hides the side panel, in whichever shape the current window can
    /// afford: a column with a splitter on a desktop, a sheet over the document
    /// when there is no room for two columns.
    /// </summary>
    private void SetPanelVisible(bool show, bool persist)
    {
        if (_compact)
        {
            // The sheet sits above the document, so the column it lives in keeps
            // no width of its own. Its minimum has to go too, or the column stays
            // 200 wide and the centred panel hangs off the left edge.
            PanelColumn.MinWidth = 0;
            PanelColumn.Width = new GridLength(0);
            PanelSplitter.IsVisible = false;
            PanelScrim.IsVisible = show;

            SidePanel.HorizontalAlignment = Avalonia.Layout.HorizontalAlignment.Left;
            SidePanel.Width = Math.Clamp((Bounds.Width > 0 ? Bounds.Width : 420) * 0.86, 240, 360);
            SidePanel.IsVisible = show;
        }
        else
        {
            PanelScrim.IsVisible = false;
            SidePanel.HorizontalAlignment = Avalonia.Layout.HorizontalAlignment.Stretch;
            SidePanel.Width = double.NaN;
            PanelSplitter.IsVisible = show;
            SidePanel.IsVisible = show;

            // The minimum belongs to the panel, not to the column. Left on a
            // hidden panel it clamped the zero width back up to 200 and the
            // document sat behind a blank gutter exactly as wide as the panel
            // that was supposed to have gone.
            PanelColumn.MinWidth = show ? 200 : 0;

            var width = Math.Clamp(AppState.Settings.PanelWidth, 200, 520);
            PanelColumn.Width = show ? new GridLength(width) : new GridLength(0);
        }

        if (persist)
            AppState.Update(s => s.ShowFilePanel = show);

        SyncPanelState();
    }

    /// <summary>
    /// Puts the panel's state on the ribbon. The ribbon has one button per page
    /// and lights the one that matches, so the two cannot drift apart: the
    /// ribbon says what is on screen, and the panel says the same thing.
    /// </summary>
    private void SyncPanelState()
    {
        PanelKind? page = SidePanel.IsVisible ? SidePanel.CurrentPanel : null;
        if (Ribbon.PanelPage == page)
            return;

        Ribbon.PanelPage = page;
        Ribbon.Rebuild();
    }

    /// <summary>
    /// A page was chosen from inside the panel. The ribbon follows, and the
    /// choice is remembered.
    /// </summary>
    private void OnPanelChanged(PanelKind kind)
    {
        // Writing the file is only worth it when the page really moved.
        if (AppState.Settings.PanelPage != kind)
            AppState.Update(s => s.PanelPage = kind);

        SyncPanelState();
    }

    /// <summary>Closes the overlay after a pick, which is what a sheet is for.</summary>
    private void DismissCompactPanel()
    {
        if (_compact && SidePanel.IsVisible && PanelScrim.IsVisible)
            SetPanelVisible(false, persist: false);
    }

    private void OnPanelSplitterMoved(object? sender, PointerReleasedEventArgs e)
    {
        if (_compact)
            return;

        var width = PanelColumn.Width.Value;
        if (double.IsNaN(width) || width <= 0)
            return;

        // Stored inside the range the column can actually take, so a drag that
        // overshot the edge does not come back as a width the layout refuses.
        AppState.Update(s => s.PanelWidth = Math.Clamp(width, 200, 520));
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
        EditorDivider.IsVisible = split;

        ApplyEditorSplit(showEditor, showPreview);

        WorkArea.ColumnDefinitions[1].Width = split ? new GridLength(4) : new GridLength(0);

        Ribbon.ViewMode = _viewMode;
        // The status bar reports what is on screen, which on a narrow window is
        // the editor alone even when the saved preference is a split.
        Status.SetViewMode(_compact ? ViewMode.Editor : _viewMode);
    }

    /// <summary>
    /// Writes the two panes at the proportion the reader dragged them to.
    /// </summary>
    /// <remarks>
    /// A <see cref="GridSplitter"/> leaves the columns it moved as pixel widths,
    /// which then stay put while the window changes size: the divider the reader
    /// put at the middle of a wide window ends up at a quarter of a narrow one.
    /// Stars keep the proportion instead, so the split follows the window. A pane
    /// that is not on screen still gets no width at all — a star column shares
    /// out the space whether or not anything is in it.
    /// </remarks>
    private void ApplyEditorSplit(bool showEditor, bool showPreview)
    {
        WorkArea.ColumnDefinitions[0].Width =
            showEditor ? new GridLength(_editorSplit, GridUnitType.Star) : new GridLength(0);
        WorkArea.ColumnDefinitions[2].Width =
            showPreview ? new GridLength(1 - _editorSplit, GridUnitType.Star) : new GridLength(0);
    }

    /// <summary>
    /// Reads the proportion back out of the layout after a drag. The widths are
    /// taken from what was laid out rather than from the column definitions,
    /// because the splitter has just rewritten those in pixels.
    /// </summary>
    private void RememberEditorSplit()
    {
        if (!EditorSplitter.IsVisible)
            return;

        var left = WorkArea.ColumnDefinitions[0].ActualWidth;
        var right = WorkArea.ColumnDefinitions[2].ActualWidth;
        if (left <= 0 || right <= 0)
            return;

        _editorSplit = Math.Clamp(left / (left + right), 0.15, 0.85);
        ApplyEditorSplit(showEditor: true, showPreview: true);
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
        if (Dialogs is not { } dialogs)
            return;

        var request = await InsertDialogs.ShowImageAsync(dialogs);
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
        if (Dialogs is not { } dialogs)
            return;

        var request = await InsertDialogs.ShowTableAsync(dialogs);
        if (request is null)
            return;

        var builder = new StringBuilder();

        var header = Enumerable.Range(1, request.Columns)
            .Select(i => " " + Localizer.Format("Dlg.Table.Column", i) + " ");
        builder.Append('|').Append(string.Join('|', header)).AppendLine("|");
        builder.Append('|').Append(string.Join('|', Enumerable.Repeat(" --- ", request.Columns))).AppendLine("|");

        var bodyRows = request.HeaderRow ? request.Rows - 1 : request.Rows;
        for (var r = 0; r < Math.Max(0, bodyRows); r++)
            builder.Append('|').Append(string.Join('|', Enumerable.Repeat("     ", request.Columns))).AppendLine("|");

        builder.AppendLine();
        EditorView.InsertBlock(builder.ToString());
    }

    public void InsertCodeBlock()
    {
        var selected = EditorView.SelectedText;
        EditorView.InsertBlock($"```\n{(string.IsNullOrEmpty(selected) ? string.Empty : selected)}\n```\n");
    }

    public void InsertHorizontalRule() => EditorView.InsertBlock("---\n");

    public void InsertDate() => EditorView.InsertText(DateTime.Now.ToString("yyyy-MM-dd"));

    public void OpenFolder() => _ = OpenFolderAsync();

    private async Task OpenFolderAsync()
    {
        if (Host is not { } host)
            return;

        var folders = await host.StorageProvider.OpenFolderPickerAsync(new FolderPickerOpenOptions
        {
            Title = Localizer.T("FilePicker.ChooseFolder"),
            AllowMultiple = false,
        });

        var path = folders.Count > 0 ? folders[0].TryGetLocalPath() : null;
        if (string.IsNullOrEmpty(path))
            return;

        SidePanel.SetRoot(path);
        SidePanel.Show(PanelKind.Files);
        SetPanelVisible(true, persist: false);
        AppState.Update(s =>
        {
            s.WorkspaceDirectory = path;
            s.ShowFilePanel = true;
        });
    }

    /// <summary>
    /// Shows or hides the side panel, keeping whichever page it was on. This is
    /// what Ctrl+0 does.
    /// </summary>
    public void ToggleFilePanel()
    {
        SetPanelVisible(!SidePanel.IsVisible, persist: !_compact);
    }

    /// <summary>
    /// Brings a page of the side panel to the front. Pressing the button for the
    /// page that is already showing closes the panel, so the ribbon's page
    /// buttons work as the switches they look like.
    /// </summary>
    public void ShowPanel(PanelKind kind)
    {
        if (SidePanel.IsVisible && SidePanel.CurrentPanel == kind)
        {
            SetPanelVisible(false, persist: !_compact);
            return;
        }

        OpenPanelOn(kind);
    }

    /// <summary>
    /// Opens the panel on a page. Unlike the ribbon's button this never closes
    /// anything: asking for a page is not asking for a toggle.
    /// </summary>
    private void OpenPanelOn(PanelKind kind)
    {
        SidePanel.Show(kind);
        SetPanelVisible(true, persist: !_compact);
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
        // preview and the syntax colours have to be produced again. The preview
        // has to be forced: the text did not change, only the palette did.
        EditorView.RefreshTheme();

        // The ribbon's group separators are built in code, and code cannot
        // follow a theme change on its own. Rebuilding is the cheapest way to
        // let them pick up the new palette.
        Ribbon.Rebuild();

        if (_active is not null)
            PreviewView.Render(_active.Text, _active.DirectoryPath, keepScrollPosition: true, force: true);
    }

    public void ShowLanguageChooser() => _ = ShowLanguageAsync();

    private async Task ShowLanguageAsync()
    {
        if (Dialogs is not { } dialogs)
            return;

        var code = await LanguageDialog.ShowAsync(dialogs);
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
        if (Dialogs is not { } dialogs)
            return;

        var previousTheme = AppState.Settings.Theme;
        var previousLanguage = AppState.Settings.Language;

        // The dialog edits the live settings object, so a cancelled dialog would
        // otherwise leave unsaved changes behind that the exit handler writes out.
        var snapshot = AppState.Settings.ToJson();

        var updated = await SettingsDialog.ShowAsync(dialogs, AppState.Settings);
        if (updated is null)
        {
            AppState.Replace(AppSettings.FromJson(snapshot));
            return;
        }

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
        if (Dialogs is { } dialogs)
            await AboutDialog.ShowAsync(dialogs);
    }

    public void ShowShortcuts() => _ = ShowShortcutsAsync();

    private async Task ShowShortcutsAsync()
    {
        if (Dialogs is not { } dialogs)
            return;

        await DialogKit.AskAsync(dialogs, Localizer.T("Dlg.Shortcuts"), Localizer.T("Dlg.Shortcuts.List"),
            new DialogButton(Localizer.T("Dlg.Close"), "ok", IsDefault: true, IsAccent: true));
    }

    public void ShowRecentFiles() => _ = ShowRecentFilesAsync();

    private async Task ShowRecentFilesAsync()
    {
        if (Dialogs is not { } dialogs)
            return;

        var path = await RecentDialog.ShowAsync(dialogs, AppState.Settings.RecentFiles);
        if (string.IsNullOrEmpty(path))
            return;

        if (!File.Exists(path))
        {
            // A remembered path that has since been deleted should stop being
            // offered rather than fail silently every time it is chosen.
            AppState.Update(s => s.RecentFiles.RemoveAll(p =>
                string.Equals(p, path, StringComparison.OrdinalIgnoreCase)));

            await DialogKit.AskAsync(dialogs, Localizer.T("Dlg.Recent"),
                $"{path}\n\n{Localizer.T("Panel.NoFilesHint")}",
                new DialogButton(Localizer.T("Dlg.Close"), "ok", IsDefault: true, IsAccent: true));
            return;
        }

        OpenPath(path);
    }

    public void ReloadDocument() => _ = ReloadAsync();

    private async Task ReloadAsync()
    {
        if (_active is null || Dialogs is not { } dialogs)
            return;

        if (_active.FilePath is null)
        {
            await DialogKit.AskAsync(dialogs, Localizer.T("Dlg.Reload.Title"),
                Localizer.T("Dlg.Reload.Missing"),
                new DialogButton(Localizer.T("Dlg.Close"), "ok", IsDefault: true, IsAccent: true));
            return;
        }

        if (_active.IsModified)
        {
            var choice = await DialogKit.AskAsync(dialogs, Localizer.T("Dlg.Reload.Title"),
                $"{_active.DisplayName}\n\n{Localizer.T("Dlg.Reload.Body")}",
                new DialogButton(Localizer.T("Dlg.Discard"), "reload", IsDefault: true, IsDanger: true),
                new DialogButton(Localizer.T("Dlg.Cancel"), "cancel"));

            if (choice != "reload")
                return;
        }

        try
        {
            _active.Reload();
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            await DialogKit.AskAsync(dialogs, Localizer.T("Dlg.Reload.Title"), ex.Message,
                new DialogButton(Localizer.T("Dlg.Close"), "ok", IsDefault: true, IsAccent: true));
            return;
        }

        EditorView.Attach(_active);
        RefreshPreview(force: true);
        UpdateStatus();
    }

    public void ExportDocument() => _ = ExportAsync();

    /// <summary>Exports the open document as a PDF without a dialog. Used by the smoke test.</summary>
    public bool ExportPdf(string path)
    {
        if (_active is null)
            return false;

        PdfExporter.Export(_active.Text, _active.DirectoryPath, path, ExportTheme.Light);
        return true;
    }

    /// <summary>
    /// Exports the open document as a standalone HTML page without a dialog.
    /// Used by the smoke test, so that the exported palette can be checked
    /// without a person opening the file.
    /// </summary>
    public bool ExportHtml(string path, ExportTheme theme = ExportTheme.Light)
    {
        if (_active is null)
            return false;

        var html = HtmlExporter.ToStandaloneHtml(
            _active.Text, _active.DisplayName, theme, Localizer.DocumentLanguage);

        File.WriteAllText(path, html, new UTF8Encoding(false));
        return true;
    }

    private async Task ExportAsync()
    {
        if (_active is null || Dialogs is not { } dialogs)
            return;

        var request = await ExportDialog.ShowAsync(dialogs, _active.FilePath, _active.DisplayName);
        if (request is null)
            return;

        try
        {
            switch (request.Format)
            {
                case ExportFormat.Pdf:
                    // Rendering has to happen on the UI thread; the exporter owns
                    // the page loop and writes the file itself.
                    await Task.Yield();
                    PdfExporter.Export(_active.Text, _active.DirectoryPath, request.Path, request.Theme);
                    break;

                case ExportFormat.Html:
                    var html = HtmlExporter.ToStandaloneHtml(
                        _active.Text, _active.DisplayName, request.Theme, Localizer.DocumentLanguage);
                    await File.WriteAllTextAsync(request.Path, html, new UTF8Encoding(false));
                    break;

                default:
                    await File.WriteAllTextAsync(request.Path, _active.Text, new UTF8Encoding(false));
                    break;
            }
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException or ArgumentException)
        {
            await DialogKit.AskAsync(dialogs, Localizer.T("Dlg.Export"), ex.Message,
                new DialogButton(Localizer.T("Dlg.Close"), "ok", IsDefault: true, IsAccent: true));
        }
    }

    // ------------------------------------------------------------ search

    private void OnSearchRequested(string query, SearchOptions options, SearchScope scope)
    {
        if (_active is null)
            return;

        // Whatever was running is now superseded, whichever scope this query is in.
        _folderSearch?.Cancel();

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

        var cancellation = new CancellationTokenSource();
        _folderSearch = cancellation;
        SidePanel.SetSearchBusy(true);
        _ = SearchFolderAsync(root, query, options, cancellation);
    }

    /// <summary>
    /// A folder-wide search touches every file, so it runs off the UI thread.
    /// Results from a query the user has already replaced are dropped rather than
    /// shown, which is what keeps typing from filling the list with stale hits.
    /// </summary>
    private async Task SearchFolderAsync(string root, string query, SearchOptions options,
                                         CancellationTokenSource cancellation)
    {
        IReadOnlyList<FileSearchHit> hits;
        try
        {
            hits = await Task.Run(
                () => SearchService.SearchFolder(root, query, options,
                                                 cancellationToken: cancellation.Token),
                cancellation.Token);
        }
        catch (OperationCanceledException)
        {
            return;
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            hits = [];
        }

        if (cancellation.IsCancellationRequested)
            return;

        var results = hits
            .Select(h => new SearchResultItem(
                Path.GetFileName(h.FilePath),
                $"{h.Line}: {h.LineText}",
                h.FilePath,
                h.Line,
                h.Offset,
                h.Length))
            .ToList();

        SidePanel.SetSearchBusy(false);
        SidePanel.SetSearchResults(results);
        SidePanel.UpdateSearchSummary(hits.Count);
    }

    private void OnResultActivated(SearchResultItem item)
    {
        var opened = true;
        if (!string.IsNullOrEmpty(item.FilePath))
        {
            OpenPath(item.FilePath);
            opened = string.Equals(_active?.FilePath, item.FilePath, StringComparison.OrdinalIgnoreCase);
        }

        if (_active is null)
            return;

        // Jumping to a match needs the editor on screen; a preview-only window
        // would swallow the navigation.
        if (item.Length > 0 && opened && !EditorHost.IsVisible)
            CycleViewMode(ViewMode.SplitVertical);

        if (item.Length > 0 && opened)
            EditorView.SelectRange(item.Offset, item.Length);
        else
            EditorView.ScrollToLine(item.Line);

        DismissCompactPanel();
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

    private void ShowEncodingMenu(Button anchor)
    {
        if (_active is null)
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
                // An unsaved buffer has no bytes on disk to read again, so the
                // choice is the encoding it will be written with. Without this
                // the control did nothing at all until the file was saved.
                if (_active.FilePath is null)
                {
                    _active.SetEncoding(encoding);
                    UpdateStatus();
                    return;
                }

                _active.ReloadWithEncoding(encoding);
                EditorView.Attach(_active);
                RefreshPreview(force: true);
                UpdateStatus();
            };

            flyout.Items.Add(item);
        }

        flyout.ShowAt(anchor);
    }

    private void ShowLineEndingMenu(Button anchor)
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

        flyout.ShowAt(anchor);
    }

    /// <summary>
    /// The same kind of menu the other two status-bar buttons open.
    /// </summary>
    /// <remarks>
    /// This button used to step through the three modes, which put it out of
    /// step with its two neighbours and gave the reader no way to say which mode
    /// they wanted without landing on the other two first. Ctrl+Shift+P still
    /// steps, for anyone who wants the short way round.
    /// </remarks>
    private void ShowViewModeMenu(Button anchor)
    {
        if (_active is null)
            return;

        var flyout = new MenuFlyout();
        foreach (var (mode, key) in new[]
                 {
                     (ViewMode.Editor, "Btn.EditorOnly"),
                     (ViewMode.SplitVertical, "Btn.Split"),
                     (ViewMode.Preview, "Btn.PreviewOnly"),
                 })
        {
            var item = new MenuItem
            {
                Header = Localizer.T(key),
                ToggleType = MenuItemToggleType.Radio,
                IsChecked = _viewMode == mode,
            };

            item.Click += (_, _) => CycleViewMode(mode);
            flyout.Items.Add(item);
        }

        flyout.ShowAt(anchor);
    }

    // ------------------------------------------------------------ shortcuts

    private void OnWindowKeyDown(object? sender, KeyEventArgs e)
    {
        // A card in front owns the keyboard. Escape dismisses it; everything else
        // belongs to the card, because a command run while a card is up acts on a
        // document nobody can see — Ctrl+N opened a buffer behind the settings
        // card, and F1 stacked a second card on the first.
        if (Dialogs is { HasOpenDialog: true } dialogs)
        {
            if (e.Key == Key.Escape)
            {
                dialogs.DismissTop();
                e.Handled = true;
            }

            return;
        }

        // F1 opens the About card on its own, the way every other program
        // does. The list of shortcuts offers it, so it has to work.
        if (e.Key == Key.F1)
        {
            ShowAbout();
            e.Handled = true;
            return;
        }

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
            case Key.OemTilde:
                // The backtick, which is where the inline-code shortcut lives.
                ToggleInlineCode();
                break;
            case Key.F:
                // Opening search is a change of mind about the panel, so it is
                // remembered: leaving it out meant the panel came back closed
                // on the next start even though the reader had just asked for it.
                SetPanelVisible(true, persist: !_compact);
                SidePanel.Show(PanelKind.Search);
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
                    CycleViewMode();
                    break;
                }

                return;
            default:
                return;
        }

        e.Handled = true;
    }
}
