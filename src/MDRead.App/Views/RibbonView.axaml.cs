using Avalonia;
using Avalonia.Controls;
using Avalonia.Layout;
using Avalonia.Markup.Xaml;
using Avalonia.Media;
using MDRead.App.Controls;
using MDRead.App.Localization;
using MDRead.App.Services;
using MDRead.Core.Settings;
using IconPath = Avalonia.Controls.Shapes.Path;

namespace MDRead.App.Views;

/// <summary>
/// The command band: a tab strip, and beneath it the groups that belong to the
/// selected tab.
/// </summary>
/// <remarks>
/// The content is built in code rather than declared in XAML because every label
/// has to come from the string dictionary. Rebuilding on a language change is
/// cheaper than binding a few dozen generated controls.
/// </remarks>
public partial class RibbonView : UserControl
{
    private readonly List<Button> _tabButtons = [];
    private int _selectedTab;
    private bool _compact;

    /// <summary>
    /// Whether the group band is showing. The single source for that question.
    /// </summary>
    /// <remarks>
    /// It used to be read back off <c>GroupBand.IsVisible</c>, which meant every
    /// rebuild re-derived it from the window width and folded away a band the
    /// reader had just opened on a narrow window. Changing page in the side
    /// panel, the theme and the language all rebuild the band.
    /// </remarks>
    private bool _bandOpen = true;

    public RibbonView()
    {
        InitializeComponent();

        // Drawn rather than typed: the gear character comes back from the
        // system as a colour emoji on some platforms, which puts a hue on a
        // screen that is meant to have none.
        SettingsButton.Content = new IconPath
        {
            Data = Icons.Gear(),
            Classes = { "icon" },
            Width = 16,
            Height = 16,
            Stretch = Stretch.Uniform,
        };

        SettingsButton.Click += (_, _) => Commands?.OpenSettings();
    }

    /// <summary>Set by the window before <see cref="Rebuild"/> is called.</summary>
    public IMainCommands? Commands { get; set; }

    /// <summary>Which view mode is current, so the View tab can show it.</summary>
    public ViewMode ViewMode { get; set; } = ViewMode.SplitVertical;

    /// <summary>
    /// The page the side panel is on, or null when the panel is closed.
    /// </summary>
    /// <remarks>
    /// One value rather than a flag per page: the pages are alternatives to one
    /// another, so two lit buttons at once would be a claim the panel cannot
    /// keep. The ribbon reads this to light the button that matches what is
    /// really on screen.
    /// </remarks>
    public PanelKind? PanelPage { get; set; }

    /// <summary>Rebuilds every label. Call once at startup and after a language switch.</summary>
    public void Rebuild()
    {
        BuildTabs();
        ToolTip.SetTip(SettingsButton, Localizer.T("Btn.Settings"));

        // The band keeps whatever state the reader left it in. A rebuild is a
        // relabel, not a decision about the layout.
        ApplyBandState();
        ShowTab(_selectedTab);
    }

    /// <summary>
    /// On a phone-sized window the command band costs more vertical space than it
    /// is worth, so the groups fold away and a tab tap brings them back. Without
    /// this the ribbon keeps a fifth of the screen for buttons.
    /// </summary>
    public void SetCompact(bool compact)
    {
        if (_compact == compact)
            return;

        _compact = compact;

        // A wide window always shows its commands; a narrow one starts folded,
        // because a band nobody asked for is the first thing to dismiss.
        _bandOpen = !compact;
        ApplyBandState();

        // The groups live in different containers in the two modes, so they have
        // to be built again for the one that is now in use.
        ShowTab(_selectedTab);
    }

    private void ApplyBandState()
    {
        GroupBand.IsVisible = _bandOpen;
        GroupHost.IsVisible = !_compact;
        CompactGroupHost.IsVisible = _compact;
    }

    private void BuildTabs()
    {
        TabStrip.Children.Clear();
        _tabButtons.Clear();

        string[] keys = ["Tab.File", "Tab.Home", "Tab.Insert", "Tab.View", "Tab.Help"];
        for (var i = 0; i < keys.Length; i++)
        {
            var index = i;
            var button = new Button
            {
                Content = Localizer.T(keys[i]),
                Classes = { "ribbonTab" },
                VerticalAlignment = VerticalAlignment.Center,
            };
            button.Click += (_, _) => OnTabClicked(index);
            TabStrip.Children.Add(button);
            _tabButtons.Add(button);
        }
    }

    private void OnTabClicked(int index)
    {
        if (_compact)
        {
            // A second tap on the same tab folds the band away again.
            if (index == _selectedTab && _bandOpen)
            {
                _bandOpen = false;
                ApplyBandState();
                return;
            }

            _bandOpen = true;
            ApplyBandState();
        }

        ShowTab(index);
    }

    private void ShowTab(int index)
    {
        _selectedTab = Math.Clamp(index, 0, _tabButtons.Count - 1);

        for (var i = 0; i < _tabButtons.Count; i++)
            _tabButtons[i].Classes.Set("active", i == _selectedTab);

        GroupHost.Children.Clear();
        CompactGroupHost.Children.Clear();
        switch (_selectedTab)
        {
            case 0:
                BuildFileTab();
                break;
            case 1:
                BuildHomeTab();
                break;
            case 2:
                BuildInsertTab();
                break;
            case 3:
                BuildViewTab();
                break;
            default:
                BuildHelpTab();
                break;
        }
    }

    /// <summary>
    /// Opens one tab by name. The screenshot harness needs it: checking the
    /// other four bands used to mean clicking, which a build script cannot do.
    /// </summary>
    public void SelectTab(string name)
    {
        string[] names = ["file", "home", "insert", "view", "help"];
        var index = Array.FindIndex(names, n => string.Equals(n, name, StringComparison.OrdinalIgnoreCase));
        if (index < 0)
            return;

        _bandOpen = true;
        ApplyBandState();
        ShowTab(index);
    }

    private void BuildFileTab()
    {
        // A single group does not need a caption: on this tab the caption would
        // read "File" directly under the lit "File" tab, which is the same word
        // twice and costs a line of height to say nothing.
        Group(null,
            Command("Btn.New", () => Commands?.NewDocument(), "Btn.NewTip"),
            Command("Btn.Open", () => Commands?.OpenDocument(), "Btn.OpenTip"),
            Command("Btn.Recent", () => Commands?.ShowRecentFiles(), "Btn.RecentTip"),
            Command("Btn.Save", () => Commands?.SaveDocument(), "Btn.SaveTip"),
            Command("Btn.SaveAs", () => Commands?.SaveDocumentAs()),
            Command("Btn.Export", () => Commands?.ExportDocument(), "Btn.ExportTip"));

        Group(null,
            Command("Btn.Reload", () => Commands?.ReloadDocument(), "Btn.ReloadTip"),
            Command("Btn.Close", () => Commands?.CloseDocument()));
    }

    private void BuildHomeTab()
    {
        Group("Grp.Clipboard",
            Command("Btn.Undo", () => Commands?.Undo()),
            Command("Btn.Redo", () => Commands?.Redo()),
            Command("Btn.Cut", () => Commands?.Cut()),
            Command("Btn.Copy", () => Commands?.Copy()),
            Command("Btn.Paste", () => Commands?.Paste()));

        Group("Grp.Format",
            Format("Btn.Heading1", "H1", () => Commands?.SetHeadingLevel(1)),
            Format("Btn.Heading2", "H2", () => Commands?.SetHeadingLevel(2)),
            Format("Btn.Heading3", "H3", () => Commands?.SetHeadingLevel(3)),
            Format("Btn.Bold", "B", () => Commands?.ToggleBold(), bold: true),
            Format("Btn.Italic", "I", () => Commands?.ToggleItalic(), italic: true),
            Format("Btn.Strikethrough", "S", () => Commands?.ToggleStrikethrough()),
            Format("Btn.Code", "</>", () => Commands?.ToggleInlineCode(), mono: true));

        Group("Grp.Paragraph",
            Command("Btn.BulletList", () => Commands?.ToggleBulletList()),
            Command("Btn.NumberedList", () => Commands?.ToggleNumberedList()),
            Command("Btn.TaskList", () => Commands?.ToggleTaskList()),
            Command("Btn.Quote", () => Commands?.ToggleQuote()));
    }

    private void BuildInsertTab()
    {
        Group(null,
            Command("Btn.Link", () => Commands?.InsertLink()),
            Command("Btn.Image", () => Commands?.InsertImage()),
            Command("Btn.Table", () => Commands?.InsertTable()),
            Command("Btn.CodeBlock", () => Commands?.InsertCodeBlock()),
            Command("Btn.HorizontalRule", () => Commands?.InsertHorizontalRule()),
            Command("Btn.Date", () => Commands?.InsertDate()));
    }

    private void BuildViewTab()
    {
        // The three pages of the side panel. They are one choice, not three, so
        // only the page on show is lit.
        Group("Grp.Workspace",
            Toggle("Btn.Files", () => Commands?.ShowPanel(PanelKind.Files), PanelPage == PanelKind.Files),
            Toggle("Btn.Outline", () => Commands?.ShowPanel(PanelKind.Outline), PanelPage == PanelKind.Outline),
            Toggle("Btn.Search", () => Commands?.ShowPanel(PanelKind.Search), PanelPage == PanelKind.Search));

        Group("Grp.ViewMode",
            Toggle("Btn.EditorOnly", () => Commands?.SetViewMode(ViewMode.Editor),
                   ViewMode == ViewMode.Editor),
            Toggle("Btn.Split", () => Commands?.SetViewMode(ViewMode.SplitVertical),
                   ViewMode is ViewMode.SplitVertical or ViewMode.SplitHorizontal),
            Toggle("Btn.PreviewOnly", () => Commands?.SetViewMode(ViewMode.Preview),
                   ViewMode == ViewMode.Preview));

        Group("Grp.Appearance",
            Command("Btn.Theme", () => Commands?.CycleTheme()),
            Command("Btn.Language", () => Commands?.ShowLanguageChooser()));
    }

    private void BuildHelpTab()
    {
        Group(null,
            Command("Btn.About", () => Commands?.ShowAbout()),
            Command("Btn.Shortcuts", () => Commands?.ShowShortcuts()));
    }

    /// <summary>
    /// One group: its buttons, and a caption underneath when there is more than
    /// one group on the tab to tell apart.
    /// </summary>
    private void Group(string? titleKey, params Control[] items)
    {
        Panel host = _compact ? CompactGroupHost : GroupHost;

        // The divider only makes sense between groups that are named. Wrapped
        // onto a second line it would sit at the start of that line like a
        // stray mark, so narrow layouts use spacing instead.
        if (! _compact && host.Children.Count > 0)
        {
            host.Children.Add(new Border
            {
                Width = 1,
                Margin = new Thickness(9, 4, 9, 4),
                // Resolved for the active variant. Looking it up on the
                // Application returned the light-theme value, which painted a
                // bright line across the dark ribbon. The fallback is a plain
                // grey: a hint of blue in a rule is exactly what the palette
                // is not allowed to have.
                Background = ThemeResources.Brush("AppBorder", Color.FromRgb(0xDC, 0xDC, 0xDC)),
            });
        }

        var buttons = new StackPanel
        {
            Orientation = Orientation.Horizontal,
            Spacing = 2,
            HorizontalAlignment = HorizontalAlignment.Center,
            VerticalAlignment = VerticalAlignment.Center,
        };
        foreach (var item in items)
            buttons.Children.Add(item);

        var group = new StackPanel
        {
            Spacing = 3,
            VerticalAlignment = VerticalAlignment.Center,
        };
        group.Children.Add(buttons);

        if (titleKey is not null && !_compact)
        {
            group.Children.Add(new TextBlock
            {
                Text = Localizer.T(titleKey),
                Classes = { "groupCaption" },
                HorizontalAlignment = HorizontalAlignment.Center,
            });
        }

        host.Children.Add(group);
    }

    private Button Command(string labelKey, Action action, string? tooltipKey = null)
    {
        var button = new Button
        {
            Content = Localizer.T(labelKey),
            Classes = { "ribbonSmall" },
        };

        if (tooltipKey is not null)
            ToolTip.SetTip(button, Localizer.T(tooltipKey));

        button.Click += (_, _) => action();
        return button;
    }

    /// <summary>A formatting button: the glyph is the label, the name is the tooltip.</summary>
    private Button Format(string nameKey, string glyph, Action action,
                          bool bold = false, bool italic = false, bool mono = false)
    {
        var text = new TextBlock
        {
            Text = glyph,
            FontWeight = bold ? FontWeight.Bold : FontWeight.Normal,
            FontStyle = italic ? FontStyle.Italic : FontStyle.Normal,
            HorizontalAlignment = HorizontalAlignment.Center,
        };

        if (mono)
            text.FontFamily = new FontFamily("Cascadia Mono, Consolas, monospace");

        var button = new Button
        {
            Content = text,
            Classes = { "ribbonSmall" },
            MinWidth = 34,
            HorizontalContentAlignment = HorizontalAlignment.Center,
        };

        ToolTip.SetTip(button, Localizer.T(nameKey));
        button.Click += (_, _) => action();
        return button;
    }

    private Button Toggle(string labelKey, Action action, bool isOn)
    {
        var button = new Button
        {
            Content = Localizer.T(labelKey),
            Classes = { "ribbonSmall" },
        };

        if (isOn)
            button.Classes.Add("active");

        button.Click += (_, _) => action();
        return button;
    }
}
