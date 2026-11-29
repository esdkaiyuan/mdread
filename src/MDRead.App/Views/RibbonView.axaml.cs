using Avalonia;
using Avalonia.Controls;
using Avalonia.Layout;
using Avalonia.Markup.Xaml;
using Avalonia.Media;
using MDRead.App.Localization;
using MDRead.App.Services;
using MDRead.Core.Settings;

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

    public RibbonView()
    {
        InitializeComponent();
        SettingsButton.Click += (_, _) => Commands?.OpenSettings();
    }

    /// <summary>Set by the window before <see cref="Rebuild"/> is called.</summary>
    public IMainCommands? Commands { get; set; }

    /// <summary>Which view mode is current, so the View tab can show it.</summary>
    public ViewMode ViewMode { get; set; } = ViewMode.SplitVertical;

    public bool FilePanelVisible { get; set; } = true;

    public bool OutlinePanelVisible { get; set; } = true;

    /// <summary>Rebuilds every label. Call once at startup and after a language switch.</summary>
    public void Rebuild()
    {
        BuildTabs();
        GroupHost.IsVisible = !_compact;
        ShowTab(_selectedTab);
    }

    /// <summary>
    /// On a phone-sized window the command band costs more vertical space than it
    /// is worth, so the groups fold away and a tab tap brings them back. Without
    /// this the ribbon keeps a fifth of the screen for buttons.
    /// </summary>
    public void SetCompact(bool compact)
    {
        _compact = compact;
        GroupHost.IsVisible = !compact;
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
        if (_compact && index == _selectedTab && GroupHost.IsVisible)
        {
            GroupHost.IsVisible = false;
            return;
        }

        GroupHost.IsVisible = true;
        ShowTab(index);
    }

    private void ShowTab(int index)
    {
        _selectedTab = Math.Clamp(index, 0, _tabButtons.Count - 1);

        for (var i = 0; i < _tabButtons.Count; i++)
            _tabButtons[i].Classes.Set("active", i == _selectedTab);

        GroupHost.Children.Clear();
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

    private void BuildFileTab()
    {
        Group("Grp.File",
            Command("Btn.New", () => Commands?.NewDocument(), "Btn.NewTip"),
            Command("Btn.Open", () => Commands?.OpenDocument(), "Btn.OpenTip"),
            Command("Btn.Recent", () => Commands?.ShowRecentFiles(), "Btn.RecentTip"),
            Command("Btn.Save", () => Commands?.SaveDocument(), "Btn.SaveTip"),
            Command("Btn.SaveAs", () => Commands?.SaveDocumentAs()),
            Command("Btn.Export", () => Commands?.ExportDocument(), "Btn.ExportTip"));

        Group("Grp.Document",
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
        Group("Grp.Insert",
            Command("Btn.Link", () => Commands?.InsertLink()),
            Command("Btn.Image", () => Commands?.InsertImage()),
            Command("Btn.Table", () => Commands?.InsertTable()),
            Command("Btn.CodeBlock", () => Commands?.InsertCodeBlock()),
            Command("Btn.HorizontalRule", () => Commands?.InsertHorizontalRule()),
            Command("Btn.Date", () => Commands?.InsertDate()));
    }

    private void BuildViewTab()
    {
        Group("Grp.Workspace",
            Toggle("Btn.Files", () => Commands?.ToggleFilePanel(), FilePanelVisible),
            Toggle("Btn.Outline", () => Commands?.ToggleOutlinePanel(), OutlinePanelVisible));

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
        Group("Grp.About",
            Command("Btn.About", () => Commands?.ShowAbout()),
            Command("Btn.Shortcuts", () => Commands?.ShowShortcuts()));
    }

    /// <summary>One group: its buttons on top, its caption underneath.</summary>
    private void Group(string titleKey, params Control[] items)
    {
        if (GroupHost.Children.Count > 0)
        {
            GroupHost.Children.Add(new Border
            {
                Width = 1,
                Margin = new Thickness(10, 4, 10, 4),
                Background = new SolidColorBrush(Color.FromArgb(0x00, 0, 0, 0)),
                BorderBrush = Application.Current?.TryFindResource("AppBorder", out var border) == true
                    ? border as IBrush
                    : Brushes.LightGray,
                BorderThickness = new Thickness(1, 0, 0, 0),
            });
        }

        var buttons = new StackPanel
        {
            Orientation = Orientation.Horizontal,
            Spacing = 2,
            HorizontalAlignment = HorizontalAlignment.Center,
        };
        foreach (var item in items)
            buttons.Children.Add(item);

        var group = new StackPanel { Spacing = 3, Margin = new Thickness(0, 0, 0, 0) };
        group.Children.Add(buttons);
        group.Children.Add(new TextBlock
        {
            Text = Localizer.T(titleKey),
            Classes = { "caption" },
            HorizontalAlignment = HorizontalAlignment.Center,
        });

        GroupHost.Children.Add(group);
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
