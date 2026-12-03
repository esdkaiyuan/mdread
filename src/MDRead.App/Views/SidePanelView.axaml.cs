using Avalonia;
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Interactivity;
using Avalonia.Layout;
using Avalonia.Markup.Xaml;
using Avalonia.Media;
using Avalonia.Threading;
using MDRead.App.Localization;
using MDRead.App.Services;
using MDRead.Core.Markdown;
using MDRead.Core.Search;

namespace MDRead.App.Views;

public enum PanelKind
{
    Files,
    Outline,
    Search,
}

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
    EmptyFolder,
}

/// <summary>
/// The left side: a file tree, the outline of the current document, and search.
/// </summary>
public partial class SidePanelView : UserControl
{
    private static readonly string[] MarkdownExtensions = [".md", ".markdown", ".mdown", ".txt"];

    private static readonly string[] SkippedDirectories =
        [".git", ".svn", ".vs", "node_modules", "bin", "obj", "packages", ".idea"];

    private readonly List<Button> _tabButtons = [];
    private readonly DispatcherTimer _liveSearch;
    private readonly List<OutlineNode> _outline = [];
    private PanelKind _kind = PanelKind.Files;
    private string? _root;
    private string _filter = string.Empty;
    private FilesState _filesState = FilesState.NoFolder;
    private bool _suppressActivation;
    private int _activeLine;

    public SidePanelView()
    {
        InitializeComponent();

        OpenFolderButton.Click += (_, _) => Commands?.OpenFolder();
        FilesEmptyButton.Click += (_, _) => Commands?.OpenFolder();
        CollapseButton.Click += (_, _) => CollapseRequested?.Invoke(this, EventArgs.Empty);

        // Typing in the box searches for what is in it, a beat after the last key.
        // Without the delay a folder-wide search would start on every character.
        _liveSearch = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(250) };
        _liveSearch.Tick += (_, _) =>
        {
            _liveSearch.Stop();
            RaiseSearch();
        };

        FilterBox.TextChanged += (_, _) =>
        {
            _filter = FilterBox.Text ?? string.Empty;
            RebuildTree();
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

    /// <summary>The three texts the Files page shows when there is no tree to show.</summary>
    private void ApplyFilesState(FilesState state)
    {
        _filesState = state;
        var empty = state == FilesState.EmptyFolder;

        FilesEmptyTitle.Text = Localizer.T(empty ? "Panel.NoFiles" : "Panel.NoFolder");
        FilesEmptyHint.Text = Localizer.T(empty ? "Panel.NoFilesHint" : "Panel.NoFolderHint");
        FilesEmptyButton.Content = Localizer.T(empty ? "Panel.ChangeFolder" : "Panel.OpenFolder");
    }

    public void Show(PanelKind kind)
    {
        _kind = kind;
        FilesPage.IsVisible = kind == PanelKind.Files;
        OutlinePage.IsVisible = kind == PanelKind.Outline;
        SearchPage.IsVisible = kind == PanelKind.Search;

        for (var i = 0; i < _tabButtons.Count; i++)
            _tabButtons[i].Classes.Set("active", i == (int)kind);
    }

    public void FocusSearch()
    {
        Show(PanelKind.Search);
        SearchBox.Focus();
        SearchBox.SelectAll();
    }

    /// <summary>Points the tree at a folder; null shows the empty state.</summary>
    public void SetRoot(string? directory)
    {
        _root = directory;
        RebuildTree();
        UpdateFolderLabel();

        // Searching a folder that is not open is not a thing the caller can ask
        // for, so the scope is offered only when there is something to search.
        SetFolderSearchAvailable(directory is not null);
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
    }

    private void UpdateFolderLabel()
    {
        FolderLabel.Text = _root is null
            ? Localizer.T("Panel.NoFolder")
            : Path.GetFileName(_root.TrimEnd(Path.DirectorySeparatorChar));
    }

    private void RebuildTree()
    {
        FileTree.Items.Clear();
        var hasRoot = !string.IsNullOrEmpty(_root) && Directory.Exists(_root);

        if (!hasRoot)
        {
            ApplyFilesState(FilesState.NoFolder);
            FilesEmpty.IsVisible = true;
            FileTree.IsVisible = false;
            FilesHeader.IsVisible = false;
            return;
        }

        var rootNode = BuildDirectoryNode(new DirectoryInfo(_root!), isRoot: true);
        var hasFiles = rootNode is not null && rootNode.ItemsSource?.Cast<object>().Any() == true;

        // A folder with no markdown in it used to render an empty tree with no
        // explanation, which reads as a broken panel.
        if (!hasFiles)
            ApplyFilesState(FilesState.EmptyFolder);

        FilesEmpty.IsVisible = !hasFiles;
        FileTree.IsVisible = hasFiles;
        FilesHeader.IsVisible = hasFiles;

        if (!hasFiles)
            return;

        rootNode!.IsExpanded = true;
        FileTree.Items.Add(rootNode);
    }

    /// <summary>
    /// Builds one folder's nodes. Folders that contain no markdown are pruned so
    /// the tree shows notes rather than every build artefact on disk.
    /// </summary>
    private TreeViewItem? BuildDirectoryNode(DirectoryInfo directory, bool isRoot)
    {
        var children = new List<TreeViewItem>();

        IEnumerable<DirectoryInfo> directories;
        IEnumerable<FileInfo> files;
        try
        {
            directories = directory.EnumerateDirectories()
                .Where(d => !d.Attributes.HasFlag(FileAttributes.Hidden)
                            && !SkippedDirectories.Contains(d.Name, StringComparer.OrdinalIgnoreCase))
                .OrderBy(d => d.Name, StringComparer.OrdinalIgnoreCase)
                .ToList();

            files = directory.EnumerateFiles()
                .Where(f => MarkdownExtensions.Contains(f.Extension, StringComparer.OrdinalIgnoreCase))
                .Where(MatchesFilter)
                .OrderBy(f => f.Name, StringComparer.OrdinalIgnoreCase)
                .ToList();
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            return null;
        }

        foreach (var child in directories)
        {
            var node = BuildDirectoryNode(child, isRoot: false);
            if (node is not null)
                children.Add(node);
        }

        foreach (var file in files)
            children.Add(BuildFileNode(file));

        if (children.Count == 0 && !isRoot)
            return null;

        var item = new TreeViewItem
        {
            Header = BuildNodeHeader(isDirectory: true, directory.Name, isRoot),
            ItemsSource = children,
            IsExpanded = isRoot,
        };

        return item;
    }

    private TreeViewItem BuildFileNode(FileInfo file)
    {
        var item = new TreeViewItem
        {
            Header = BuildNodeHeader(isDirectory: false, Path.GetFileNameWithoutExtension(file.Name), false),
            Tag = file.FullName,
        };

        item.DoubleTapped += (_, _) => FileActivated?.Invoke(file.FullName);
        item.KeyDown += (_, e) =>
        {
            if (e.Key is Key.Enter or Key.Space)
            {
                e.Handled = true;
                FileActivated?.Invoke(file.FullName);
            }
        };

        return item;
    }

    private static Control BuildNodeHeader(bool isDirectory, string name, bool isRoot)
    {
        var stack = new StackPanel
        {
            Orientation = Orientation.Horizontal,
            Spacing = 6,
            VerticalAlignment = VerticalAlignment.Center,
        };

        stack.Children.Add(new TextBlock
        {
            Text = isDirectory ? (isRoot ? "▾" : "▸") : "·",
            Classes = { "caption" },
            FontSize = isDirectory ? 10 : 14,
            VerticalAlignment = VerticalAlignment.Center,
        });

        stack.Children.Add(new TextBlock
        {
            Text = name,
            FontWeight = isDirectory ? FontWeight.SemiBold : FontWeight.Normal,
            VerticalAlignment = VerticalAlignment.Center,
        });

        return stack;
    }

    private bool MatchesFilter(FileInfo file) =>
        _filter.Length == 0
        || file.Name.Contains(_filter, StringComparison.OrdinalIgnoreCase);

    private static void Flatten(IEnumerable<OutlineNode> nodes, List<OutlineNode> target)
    {
        foreach (var node in nodes)
        {
            target.Add(node);
            Flatten(node.Children, target);
        }
    }
}
