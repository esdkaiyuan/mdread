using Avalonia;
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Interactivity;
using Avalonia.Layout;
using Avalonia.Markup.Xaml;
using Avalonia.Media;
using Avalonia.Threading;
using Avalonia.VisualTree;
using MDRead.App.Localization;
using MDRead.App.Services;
using MDRead.App.Controls;
using MDRead.Core.Markdown;
using MDRead.Core.Search;
using MDRead.Core.Settings;

namespace MDRead.App.Views;

public enum SearchScope
{
    Document,
    Folder,
}

/// <summary>One row in the search result list.</summary>
public sealed record SearchResultItem(
    string Title,
    string Detail,
    string? FilePath,
    int Line,
    int Offset,
    int Length);

/// <summary>What the Files page should say when the tree is not showing.</summary>
public enum FilesState
{
    NoFolder,

    /// <summary>The folder holds no Markdown at all.</summary>
    EmptyFolder,

    /// <summary>The folder has notes, but the filter is hiding every one of them.</summary>
    NoMatches,

    /// <summary>The tree is showing.</summary>
    HasFiles,
}

/// <summary>
/// The left side: a file tree, the outline of the current document, and search.
/// </summary>
public partial class SidePanelView : UserControl
{
    /// <summary>One folder or file in the tree, before it becomes a control.</summary>
    /// <remarks>
    /// Reading the disk produces these; turning them into tree items happens on
    /// the UI thread. Keeping the two apart is what lets the folder be read in
    /// the background without touching a control off the UI thread.
    /// </remarks>
    private sealed record FileNode(string Name, string FullPath, bool IsDirectory,
                                   List<FileNode> Children);

    private static readonly string[] MarkdownExtensions = [".md", ".markdown", ".mdown", ".txt"];

    private static readonly string[] SkippedDirectories =
        [".git", ".svn", ".vs", "node_modules", "bin", "obj", "packages", ".idea"];

    private readonly List<Button> _tabButtons = [];
    private readonly DispatcherTimer _liveSearch;
    private readonly DispatcherTimer _filterTimer;
    private readonly List<OutlineNode> _outline = [];
    private PanelKind _kind = PanelKind.Files;
    private string? _root;
    private string _filter = string.Empty;
    private FilesState _filesState = FilesState.NoFolder;
    private bool _suppressActivation;
    private int _activeLine;
    private int _treeGeneration;

    /// <summary>The document on show, so the tree can say where the reader is.</summary>
    private string? _activePath;

    /// <summary>Every file row in the tree, by full path.</summary>
    private readonly Dictionary<string, TreeViewItem> _fileRows = new(StringComparer.OrdinalIgnoreCase);

    /// <summary>Each row's folder, so the folders above a file can be opened to show it.</summary>
    private readonly Dictionary<TreeViewItem, TreeViewItem> _folders = [];

    /// <summary>Every row in the tree, folder or file, so one mark can be cleared for another.</summary>
    private readonly List<TreeViewItem> _rows = [];

    public SidePanelView()
    {
        InitializeComponent();

        // The four marks are drawn rather than typed. ‹ ↵ ⇄ ＋ all sit in the
        // range a system font may hand to a symbol or an emoji face, which is
        // how a grey interface ends up with a coloured button in it, and at
        // twelve pixels the chevron was five pixels of ink that read as a speck.
        CollapseButton.Content = Icons.Mark(Icons.ChevronLeft());
        OpenFolderButton.Content = Icons.Mark(Icons.Plus());
        SearchButton.Content = Icons.Mark(Icons.Enter());
        ReplaceAllButton.Content = Icons.Mark(Icons.Exchange());

        OpenFolderButton.Click += (_, _) => Commands?.OpenFolder();
        FilesEmptyButton.Click += (_, _) => OnEmptyButtonClicked();
        CollapseButton.Click += (_, _) => CollapseRequested?.Invoke(this, EventArgs.Empty);

        // Typing in the box searches for what is in it, a beat after the last key.
        // Without the delay a folder-wide search would start on every character.
        _liveSearch = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(250) };
        _liveSearch.Tick += (_, _) =>
        {
            _liveSearch.Stop();
            RaiseSearch();
        };

        // The same idea for the file filter: reading the folder costs a walk of
        // the disk, and doing that on every letter makes the tree lag behind the
        // keyboard.
        _filterTimer = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(180) };
        _filterTimer.Tick += (_, _) =>
        {
            _filterTimer.Stop();
            _ = RefreshTreeAsync();
        };

        FilterBox.TextChanged += (_, _) =>
        {
            _filter = FilterBox.Text ?? string.Empty;
            _filterTimer.Stop();
            _filterTimer.Start();
        };

        SearchBox.TextChanged += (_, _) =>
        {
            _liveSearch.Stop();
            if (string.IsNullOrEmpty(SearchBox.Text))
            {
                ClearSearchResults();
                return;
            }

            UpdateSearchSummary();
            _liveSearch.Start();
        };

        SearchBox.KeyDown += (_, e) =>
        {
            if (e.Key == Key.Enter)
            {
                e.Handled = true;
                _liveSearch.Stop();
                RaiseSearch();
            }
        };

        ReplaceBox.KeyDown += (_, e) =>
        {
            if (e.Key == Key.Enter)
            {
                e.Handled = true;
                RaiseReplaceAll();
            }
        };

        SearchButton.Click += (_, _) => RaiseSearch();
        ReplaceAllButton.Click += (_, _) => RaiseReplaceAll();

        ScopeDocument.Click += (_, _) => SetScope(SearchScope.Document);
        ScopeFolder.Click += (_, _) => SetScope(SearchScope.Folder);

        OutlineList.SelectionChanged += (_, _) =>
        {
            // A row selected because the caret moved into its section is not a
            // request to scroll the editor, and answering it would fight the
            // reader for the scroll position.
            if (_suppressActivation)
                return;

            if (OutlineList.SelectedItem is ListBoxItem { Tag: OutlineNode node })
                HeadingActivated?.Invoke(node);
        };

        ResultList.SelectionChanged += (_, _) =>
        {
            if (ResultList.SelectedItem is ListBoxItem { Tag: SearchResultItem item })
                ResultActivated?.Invoke(item);
        };
    }

    public IMainCommands? Commands { get; set; }

    public event EventHandler? CollapseRequested;

    public event Action<string>? FileActivated;

    public event Action<OutlineNode>? HeadingActivated;

    public event Action<SearchResultItem>? ResultActivated;

    /// <summary>Raised when the panel switches to another page.</summary>
    public event Action<PanelKind>? PanelChanged;

    public event Action<string, SearchOptions, SearchScope>? SearchRequested;

    public event Action<string, SearchOptions>? ReplaceAllRequested;

    public SearchScope Scope { get; private set; } = SearchScope.Document;

    public string ReplaceBoxText => ReplaceBox.Text ?? string.Empty;

    public PanelKind CurrentPanel => _kind;

    public SearchOptions Options => new(CaseToggle.IsChecked == true,
                                        WordToggle.IsChecked == true,
                                        RegexToggle.IsChecked == true);

    /// <summary>Rebuilds labels after a language switch.</summary>
    public void Rebuild()
    {
        BuildPanelTabs();
        ApplyFilesState(_filesState);
        OutlineTitle.Text = Localizer.T("Panel.Outline");
        OutlineEmptyTitle.Text = Localizer.T("Panel.NoHeadings");
        OutlineEmptyHint.Text = Localizer.T("Panel.NoHeadingsHint");
        FilterBox.PlaceholderText = Localizer.T("Panel.Filter");
        SearchBox.PlaceholderText = Localizer.T("Panel.SearchPlaceholder");
        ReplaceBox.PlaceholderText = Localizer.T("Panel.ReplacePlaceholder");
        ScopeDocument.Content = Localizer.T("Panel.InDocument");
        ScopeFolder.Content = Localizer.T("Panel.InFolder");
        ToolTip.SetTip(CaseToggle, Localizer.T("Panel.MatchCase"));
        ToolTip.SetTip(WordToggle, Localizer.T("Panel.WholeWord"));
        ToolTip.SetTip(RegexToggle, Localizer.T("Panel.Regex"));
        ToolTip.SetTip(OpenFolderButton, Localizer.T("Panel.OpenFolder"));
        ToolTip.SetTip(SearchButton, Localizer.T("Panel.Search"));
        ToolTip.SetTip(ReplaceAllButton, Localizer.T("Panel.ReplaceAll"));
        ToolTip.SetTip(CollapseButton, Localizer.T("Panel.Hide"));
        UpdateSearchSummary();
        UpdateFolderLabel();
    }

    /// <summary>
    /// The three texts the Files page shows when there is no tree to show.
    /// </summary>
    /// <remarks>
    /// A filter that hides every file is a state of its own: the folder is
    /// there and the notes are in it, so telling the reader the folder is empty
    /// would be a lie, and the way out is to clear the filter.
    /// </remarks>
    private void ApplyFilesState(FilesState state)
    {
        _filesState = state;

        FilesEmptyTitle.Text = Localizer.T(state switch
        {
            FilesState.EmptyFolder => "Panel.NoFiles",
            FilesState.NoMatches => "Panel.NoMatches",
            _ => "Panel.NoFolder",
        });

        FilesEmptyHint.Text = Localizer.T(state switch
        {
            FilesState.EmptyFolder => "Panel.NoFilesHint",
            FilesState.NoMatches => "Panel.NoMatchesHint",
            _ => "Panel.NoFolderHint",
        });

        FilesEmptyButton.Content = Localizer.T(state switch
        {
            FilesState.EmptyFolder => "Panel.ChangeFolder",
            FilesState.NoMatches => "Panel.ClearFilter",
            _ => "Panel.OpenFolder",
        });
    }

    /// <summary>
    /// The button under the empty tree. What it offers depends on why the tree
    /// is empty: a folder with nothing in it wants another folder, and a filter
    /// that matches nothing wants to be cleared.
    /// </summary>
    private void OnEmptyButtonClicked()
    {
        if (_filesState == FilesState.NoMatches)
        {
            FilterBox.Text = string.Empty;
            return;
        }

        Commands?.OpenFolder();
    }

    public void Show(PanelKind kind)
    {
        if (_kind == kind)
            return;

        _kind = kind;
        FilesPage.IsVisible = kind == PanelKind.Files;
        OutlinePage.IsVisible = kind == PanelKind.Outline;
        SearchPage.IsVisible = kind == PanelKind.Search;

        ApplyTabHighlight();

        // The ribbon has a button for every page, and those buttons light up for
        // the page on show. A page changed from inside the panel has to be
        // reported, or the ribbon keeps showing a page that is no longer there.
        PanelChanged?.Invoke(kind);
    }

    /// <summary>
    /// Lights the tab for the page that is showing.
    /// </summary>
    /// <remarks>
    /// Shared by <see cref="Show"/> and <see cref="BuildPanelTabs"/>: the tabs
    /// are thrown away and made again on every language switch, and <see
    /// cref="Show"/> returns early when the page has not moved, so a rebuild
    /// that did not restore the highlight left all three tabs unlit.
    /// </remarks>
    private void ApplyTabHighlight()
    {
        for (var i = 0; i < _tabButtons.Count; i++)
            _tabButtons[i].Classes.Set("active", i == (int)_kind);
    }

    public void FocusSearch()
    {
        Show(PanelKind.Search);
        SearchBox.Focus();
        SearchBox.SelectAll();
    }

    /// <summary>Fills the file filter, exactly as if the reader had typed it.</summary>
    public void SetFilter(string filter) => FilterBox.Text = filter;

    /// <summary>
    /// Marks the file the reader is reading, and opens the folders that hold it.
    /// </summary>
    /// <remarks>
    /// A tree that does not say which note is on screen can only be used one
    /// way: click a file, see it open. Switching by a tab, by the keyboard or by
    /// a search result left the tree pointing at whatever was clicked last, so
    /// the panel stopped being a map of the document. Selecting the row here
    /// asks nothing of anyone: opening is done by the tap handler, so marking a
    /// row cannot open the file again.
    /// </remarks>
    public void SetActiveFile(string? path)
    {
        _activePath = path;
        ApplyActiveFile();
    }

    private void ApplyActiveFile()
    {
        TreeViewItem? target = null;
        if (_activePath is not null)
            _fileRows.TryGetValue(_activePath, out target);

        // One mark at a time. Selecting a row from code does not unselect the
        // row that was selected before it — the platform only does that for a
        // click — and a change of tab has no click, so the note the reader just
        // left stayed marked beside the one they came to.
        foreach (var row in _rows)
        {
            var selected = ReferenceEquals(row, target);
            if (row.IsSelected != selected)
                row.IsSelected = selected;
        }

        if (target is null)
            return;

        // A file inside a folded folder is marked and invisible, which is the
        // same as not being marked. The folders above it open, and only those.
        for (var folder = _folders.GetValueOrDefault(target);
             folder is not null;
             folder = _folders.GetValueOrDefault(folder))
        {
            folder.IsExpanded = true;
        }

        target.BringIntoView();
    }

    /// <summary>Points the tree at a folder; null shows the empty state.</summary>
    public void SetRoot(string? directory)    {
        _root = directory;
        UpdateFolderLabel();

        // Searching a folder that is not open is not a thing the caller can ask
        // for, so the scope is offered only when there is something to search.
        SetFolderSearchAvailable(directory is not null);

        _ = RefreshTreeAsync();
    }

    public void SetOutline(IReadOnlyList<OutlineNode> outline)
    {
        OutlineList.Items.Clear();

        _outline.Clear();
        Flatten(outline, _outline);

        foreach (var node in _outline)
        {
            var item = new ListBoxItem
            {
                Content = node.Text,
                Tag = node,
                Padding = new Thickness(8 + (node.Level - 1) * 14, 4, 8, 4),
                FontSize = node.Level <= 2 ? 13 : 12,
                FontWeight = node.Level == 1 ? FontWeight.SemiBold : FontWeight.Normal,
            };

            ToolTip.SetTip(item, node.Text);

            // SelectionChanged does not fire when the row is already selected, so
            // clicking the same heading twice — the common case when you scroll
            // away and come back — would do nothing.
            item.AddHandler(InputElement.TappedEvent,
                            (_, _) => HeadingActivated?.Invoke(node),
                            RoutingStrategies.Bubble,
                            handledEventsToo: true);

            OutlineList.Items.Add(item);
        }

        OutlineEmpty.IsVisible = _outline.Count == 0;
        OutlineList.IsVisible = _outline.Count > 0;

        // Rebuilding the list drops the selection, so the row that marks the
        // section the caret is in has to be marked again.
        SelectActiveRow();
    }

    /// <summary>
    /// Marks the heading the caret is under. An outline that does not say where
    /// you are is only half a map: the reader has to count the lines to work
    /// out which section the cursor is in.
    /// </summary>
    /// <param name="line">The line the caret is on, counting from one.</param>
    public void SetActiveHeading(int line)
    {
        _activeLine = line;
        SelectActiveRow();
    }

    /// <summary>
    /// Selects the row for the section the caret is in, if the caret is inside
    /// one. The selection is set without telling anyone about it: the caret
    /// moving is not a request to scroll the editor.
    /// </summary>
    private void SelectActiveRow()
    {
        if (_outline.Count == 0 || OutlineList.Items.Count != _outline.Count)
            return;

        var index = -1;
        for (var i = 0; i < _outline.Count; i++)
        {
            if (_outline[i].Line <= _activeLine)
                index = i;
            else
                break;
        }

        // Above the first heading there is no section to be in.
        if (index < 0)
            return;

        if (OutlineList.SelectedIndex == index)
            return;

        _suppressActivation = true;
        try
        {
            OutlineList.SelectedIndex = index;
        }
        finally
        {
            _suppressActivation = false;
        }
    }

    public void SetSearchResults(IReadOnlyList<SearchResultItem> results, string? emptyMessage = null)
    {
        ResultList.Items.Clear();
        foreach (var result in results)
        {
            var content = new StackPanel { Spacing = 1 };
            content.Children.Add(new TextBlock
            {
                Text = result.Title,
                TextTrimming = TextTrimming.CharacterEllipsis,
                FontSize = 12.5,
            });
            content.Children.Add(new TextBlock
            {
                Text = result.Detail,
                Classes = { "caption" },
                TextTrimming = TextTrimming.CharacterEllipsis,
                FontSize = 11.5,
            });

            var item = new ListBoxItem
            {
                Content = content,
                Tag = result,
                Padding = new Thickness(8, 4, 8, 4),
            };

            item.AddHandler(InputElement.TappedEvent,
                            (_, _) => ResultActivated?.Invoke(result),
                            RoutingStrategies.Bubble,
                            handledEventsToo: true);

            ResultList.Items.Add(item);
        }

        var empty = results.Count == 0;
        SearchEmpty.IsVisible = empty;
        SearchEmpty.Text = emptyMessage ?? Localizer.T("Panel.NoResults");
        ResultList.IsVisible = !empty;
        UpdateSearchSummary();
    }

    public void SetFolderSearchAvailable(bool available)
    {
        ScopeFolder.IsEnabled = available;
        if (!available && Scope == SearchScope.Folder)
            SetScope(SearchScope.Document);
    }

    /// <summary>Mirrors the current match count into the summary line.</summary>
    public void UpdateSearchSummary(int? matchCount = null)
    {
        var query = SearchBox.Text;
        if (string.IsNullOrEmpty(query))
        {
            SearchSummary.Text = string.Empty;
            return;
        }

        SearchSummary.Text = matchCount is null
            ? string.Empty
            : $"{Localizer.T("Panel.Results")}: {matchCount}";
    }

    /// <summary>Shows that a folder search is running instead of leaving a stale list.</summary>
    public void SetSearchBusy(bool busy)
    {
        if (busy)
            SearchSummary.Text = Localizer.T("Panel.Searching");
        else
            UpdateSearchSummary();
    }

    private void SetScope(SearchScope scope)
    {
        Scope = scope;
        ScopeDocument.IsChecked = scope == SearchScope.Document;
        ScopeFolder.IsChecked = scope == SearchScope.Folder;
        RaiseSearch();
    }

    private void RaiseSearch()
    {
        var query = SearchBox.Text ?? string.Empty;
        if (query.Length == 0)
        {
            ClearSearchResults();
            return;
        }

        if (Scope == SearchScope.Folder && _root is null)
        {
            SetSearchResults([], Localizer.T("Panel.NoFolderSearch"));
            return;
        }

        SearchRequested?.Invoke(query, Options, Scope);
    }

    /// <summary>Empties the list without claiming the document has no matches.</summary>
    public void ClearSearchResults()
    {
        ResultList.Items.Clear();
        ResultList.IsVisible = false;
        SearchEmpty.IsVisible = false;
        SearchEmpty.Text = string.Empty;
        SearchSummary.Text = string.Empty;
    }

    private void RaiseReplaceAll()
    {
        var query = SearchBox.Text ?? string.Empty;
        if (query.Length == 0)
            return;

        ReplaceAllRequested?.Invoke(query, Options);
    }

    private void BuildPanelTabs()
    {
        PanelTabs.Children.Clear();
        _tabButtons.Clear();

        (PanelKind Kind, string Key)[] tabs =
        [
            (PanelKind.Files, "Panel.Files"),
            (PanelKind.Outline, "Panel.Outline"),
            (PanelKind.Search, "Panel.Search"),
        ];

        foreach (var (kind, key) in tabs)
        {
            var button = new Button
            {
                Content = Localizer.T(key),
                Classes = { "panelTab" },
                FontSize = 12,
                Padding = new Thickness(9, 4),
            };
            button.Click += (_, _) => Show(kind);
            PanelTabs.Children.Add(button);
            _tabButtons.Add(button);
        }

        ApplyTabHighlight();
    }

    private void UpdateFolderLabel()
    {
        FolderLabel.Text = _root is null
            ? Localizer.T("Panel.NoFolder")
            : Path.GetFileName(_root.TrimEnd(Path.DirectorySeparatorChar));
    }

    /// <summary>
    /// Reads the folder and puts the tree on screen. The walk of the disk is the
    /// slow part and it touches no control, so it happens off the UI thread and
    /// the tree is assembled when it comes back.
    /// </summary>
    private async Task RefreshTreeAsync()
    {
        // Every request takes a number. A request whose number has been
        // overtaken by a newer one is dropped: its answer describes a filter
        // the user has already typed past.
        var generation = ++_treeGeneration;
        var root = _root;

        FileNode? snapshot = null;
        if (!string.IsNullOrEmpty(root) && Directory.Exists(root))
            snapshot = await Task.Run(() => ScanDirectory(new DirectoryInfo(root!), isRoot: true));

        if (generation != _treeGeneration)
            return;

        RebuildTree(snapshot);
    }

    private void RebuildTree(FileNode? root)
    {
        FileTree.Items.Clear();
        _fileRows.Clear();
        _folders.Clear();
        _rows.Clear();

        if (root is null)
        {
            ApplyFilesState(FilesState.NoFolder);
            FilesEmpty.IsVisible = true;
            FileTree.IsVisible = false;
            FilesHeader.IsVisible = false;
            FilterBox.IsVisible = false;
            return;
        }

        // The header carries the folder name and the filter, so it stays put
        // even when the filter hides everything. Otherwise the one thing that
        // would undo the filter is the thing that disappeared.
        FilesHeader.IsVisible = true;

        var children = new List<TreeViewItem>();
        foreach (var child in root.Children)
        {
            if (child.IsDirectory)
            {
                if (BuildTreeItem(child) is { } folder)
                    children.Add(folder);
            }
            else if (MatchesFilter(child.Name))
            {
                children.Add(BuildFileNode(child));
            }
        }

        if (children.Count == 0)
        {
            // A folder with no markdown in it used to render an empty tree with
            // no explanation, which reads as a broken panel. A filter that
            // matches nothing is a different thing, and says so.
            ApplyFilesState(_filter.Length > 0 ? FilesState.NoMatches : FilesState.EmptyFolder);
            FilesEmpty.IsVisible = true;
            FileTree.IsVisible = false;
            FilterBox.IsVisible = _filter.Length > 0;
            return;
        }

        ApplyFilesState(FilesState.HasFiles);
        FilesEmpty.IsVisible = false;
        FileTree.IsVisible = true;
        FilterBox.IsVisible = true;

        var rootItem = BuildFolderNode(root.Name, children);
        rootItem.IsExpanded = true;

        FileTree.Items.Add(rootItem);

        // The tree was built from scratch, so the row that says which note is
        // open has to be picked out again — a filter typed over a marked file
        // used to leave the panel with no mark at all.
        ApplyActiveFile();
    }

    /// <summary>
    /// Builds one folder's nodes. Folders that end up with nothing in them are
    /// pruned, so the tree shows notes rather than every build artefact on disk.
    /// </summary>
    private TreeViewItem? BuildTreeItem(FileNode node)
    {
        var children = new List<TreeViewItem>();

        foreach (var child in node.Children)
        {
            if (child.IsDirectory)
            {
                if (BuildTreeItem(child) is { } folder)
                    children.Add(folder);
            }
            else if (MatchesFilter(child.Name))
            {
                children.Add(BuildFileNode(child));
            }
        }

        if (children.Count == 0)
            return null;

        return BuildFolderNode(node.Name, children);
    }

    /// <summary>
    /// Builds one folder row: the name, the mark that turns with it, and the
    /// click that folds it.
    /// </summary>
    /// <remarks>
    /// The whole row folds the folder, not just the mark beside the name. The
    /// platform's own chevron is hidden — the panel draws its own — and that
    /// chevron was the only thing that used to answer a click, so with the row
    /// left inert the folder could only be opened by hitting a mark fourteen
    /// pixels wide. A tap on a folder now does what a tap on a folder does
    /// everywhere else.
    /// </remarks>
    private TreeViewItem BuildFolderNode(string name, IEnumerable<TreeViewItem> children)
    {
        var item = new TreeViewItem { IsExpanded = false };
        item.Header = BuildNodeHeader(isDirectory: true, name, item);
        item.ItemsSource = children;

        // Remembering which folder holds which row is what lets the tree open
        // the way down to the note the reader is on.
        foreach (var child in children)
            _folders[child] = item;

        _rows.Add(item);

        item.AddHandler(InputElement.TappedEvent,
                        (_, e) =>
                        {
                            // A tap on a row inside this folder reaches this item
                            // on its way up. Only a tap on this folder's own row
                            // may fold it.
                            if (!IsOwnRow(item, e.Source as Visual))
                                return;

                            item.IsExpanded = !item.IsExpanded;
                        },
                        RoutingStrategies.Bubble,
                        handledEventsToo: true);

        return item;
    }

    /// <summary>
    /// Whether a routed event came from this item's own row rather than from a
    /// row inside it.
    /// </summary>
    /// <remarks>
    /// Every row handler is attached to the item, and events travel up the
    /// visual tree, so a click on a note inside a folder also arrives at every
    /// folder above it. Without this a click on a file would fold its folder as
    /// well as open the file.
    /// </remarks>
    private static bool IsOwnRow(TreeViewItem item, Visual? source)
    {
        for (var visual = source; visual is not null; visual = visual.GetVisualParent())
        {
            if (ReferenceEquals(visual, item))
                return true;

            if (visual is TreeViewItem)
                return false;
        }

        return false;
    }

    /// <summary>
    /// Reads one folder and the folders under it. This is the part that touches
    /// the disk, so it runs away from the UI thread.
    /// </summary>
    private static FileNode? ScanDirectory(DirectoryInfo directory, bool isRoot)
    {
        List<DirectoryInfo> directories;
        List<FileInfo> files;
        try
        {
            directories = directory.EnumerateDirectories()
                .Where(d => !d.Attributes.HasFlag(FileAttributes.Hidden)
                            && !SkippedDirectories.Contains(d.Name, StringComparer.OrdinalIgnoreCase))
                .OrderBy(d => d.Name, StringComparer.OrdinalIgnoreCase)
                .ToList();

            files = directory.EnumerateFiles()
                .Where(f => MarkdownExtensions.Contains(f.Extension, StringComparer.OrdinalIgnoreCase))
                .OrderBy(f => f.Name, StringComparer.OrdinalIgnoreCase)
                .ToList();
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            return null;
        }

        var children = new List<FileNode>();

        foreach (var child in directories)
        {
            var node = ScanDirectory(child, isRoot: false);
            if (node is not null)
                children.Add(node);
        }

        foreach (var file in files)
            children.Add(new FileNode(file.Name, file.FullName, IsDirectory: false, []));

        if (children.Count == 0 && !isRoot)
            return null;

        return new FileNode(directory.Name, directory.FullName, IsDirectory: true, children);
    }

    private TreeViewItem BuildFileNode(FileNode file)
    {
        var item = new TreeViewItem
        {
            Header = BuildNodeHeader(isDirectory: false, Path.GetFileNameWithoutExtension(file.Name)),
            Tag = file.FullPath,

            // A file is given one child that is never shown. The platform lays
            // an item that has children out differently from one that has none —
            // it reserves the expand column for the first and not the second —
            // and that is what left a file's name a few pixels out of line with
            // the folder's name beside it. With a child of its own the two rows
            // are laid out by the same rules. Nothing can expand it: the panel
            // draws no chevron on a file, and the placeholder has no height.
            ItemsSource = new[] { new TreeViewItem { IsVisible = false, Height = 0 } },
            IsExpanded = false,
        };

        // That placeholder child is also why a file has to be defended against
        // the platform twice. A TreeViewItem that has children folds itself on a
        // double tap in its header, and on Enter, and on the right arrow — so
        // every one of those was opening an empty node instead of the note. The
        // file is a leaf whatever the layout says, and it is put back.
        item.PropertyChanged += (_, e) =>
        {
            if (e.Property == TreeViewItem.IsExpandedProperty && item.IsExpanded)
                item.IsExpanded = false;
        };

        // A single tap opens the note, as it does in the outline and in the
        // search results. Opening on the second tap was both a different rule
        // from every other list in the app and, because the platform marks its
        // own header double tap handled, a rule that could not fire at all.
        item.AddHandler(InputElement.TappedEvent,
                        (_, _) => FileActivated?.Invoke(file.FullPath),
                        RoutingStrategies.Bubble,
                        handledEventsToo: true);

        item.AddHandler(InputElement.KeyDownEvent,
                        (_, e) =>
                        {
                            if (e.Key is not (Key.Enter or Key.Space))
                                return;

                            if (!IsOwnRow(item, e.Source as Visual))
                                return;

                            e.Handled = true;
                            FileActivated?.Invoke(file.FullPath);
                        },
                        RoutingStrategies.Bubble,
                        handledEventsToo: true);

        _fileRows[file.FullPath] = item;
        _rows.Add(item);

        return item;
    }

    /// <summary>
    /// Builds a node's header, and for a folder keeps its mark in step with the
    /// node.
    /// </summary>
    /// <remarks>
    /// The mark used to be fixed when the row was built, so a folder that had
    /// been opened still drew the closed one: the tree said one thing and drew
    /// another, and the only way to tell a folder's state was to try it.
    /// </remarks>
    /// <summary>The width of the mark column in a tree row.</summary>
    private const double MarkWidth = 14;

    /// <summary>
    /// Builds the content of one tree row.
    /// </summary>
    /// <remarks>
    /// The mark is drawn rather than typed, for the same reason the gear is: the
    /// characters ▾ ▸ · sit in the range a system font may hand to a symbol face,
    /// and at ten pixels they were three specks of different sizes. A file has no
    /// mark at all — the empty column already says there is nothing to expand —
    /// but it keeps the column, so a file's name lines up with the folder's name
    /// beside it instead of starting a mark-width to the left.
    /// </remarks>
    private static Control BuildNodeHeader(bool isDirectory, string name,
                                           TreeViewItem? owner = null)
    {
        var stack = new StackPanel
        {
            Orientation = Orientation.Horizontal,
            Spacing = 4,
            VerticalAlignment = VerticalAlignment.Center,
        };

        if (isDirectory && owner is not null)
        {
            var mark = Icons.Mark(Icons.ChevronRight(), size: 10, thickness: 1.3);
            mark.Width = MarkWidth;
            mark.VerticalAlignment = VerticalAlignment.Center;

            var rotate = new RotateTransform { Angle = owner.IsExpanded ? 90 : 0 };
            mark.RenderTransform = rotate;

            // The chevron turns with the row. The platform's own chevron is
            // hidden, so this is the only mark, and it has to answer for itself.
            owner.PropertyChanged += (_, e) =>
            {
                if (e.Property == TreeViewItem.IsExpandedProperty)
                    rotate.Angle = owner.IsExpanded ? 90 : 0;
            };

            // The mark folds the folder because the row does: the tap that lands
            // on it reaches the item like any other tap on the row. It used to
            // fold the folder here as well, which meant a click on the mark
            // folded and unfolded the folder again and nothing moved.
            stack.Children.Add(mark);
        }
        else
        {
            // An empty mark rather than a spacer. A Border of the same width
            // measures a few pixels narrower inside the row than the path does,
            // which left a file's name a hair to the right of the folder's name
            // beside it; the same element with nothing drawn in it cannot.
            var blank = Icons.Mark(new PathGeometry(), size: 10, thickness: 1.3);
            blank.Width = MarkWidth;
            blank.VerticalAlignment = VerticalAlignment.Center;
            stack.Children.Add(blank);
        }

        stack.Children.Add(new TextBlock
        {
            Text = name,
            FontWeight = isDirectory ? FontWeight.SemiBold : FontWeight.Normal,
            VerticalAlignment = VerticalAlignment.Center,
        });

        return stack;
    }

    private bool MatchesFilter(string name) =>
        _filter.Length == 0
        || name.Contains(_filter, StringComparison.OrdinalIgnoreCase);

    private static void Flatten(IEnumerable<OutlineNode> nodes, List<OutlineNode> target)
    {
        foreach (var node in nodes)
        {
            target.Add(node);
            Flatten(node.Children, target);
        }
    }
}
