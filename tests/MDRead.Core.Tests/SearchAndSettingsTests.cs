using System.Text.RegularExpressions;
using MDRead.Core.Documents;
using MDRead.Core.Export;
using MDRead.Core.Search;
using MDRead.Core.Settings;
using Xunit;

namespace MDRead.Core.Tests;

public class SearchTests
{
    private const string Sample = "alpha beta\nGamma alpha\nALPHA gamma";

    [Fact]
    public void SearchIsCaseInsensitiveByDefault()
    {
        var matches = SearchService.FindAll(Sample, "alpha", SearchOptions.Default);

        Assert.Equal(3, matches.Count);
    }

    [Fact]
    public void CaseSensitiveSearchOnlyFindsExactCase()
    {
        var matches = SearchService.FindAll(Sample, "alpha", new SearchOptions(CaseSensitive: true));

        Assert.Equal(2, matches.Count);
    }

    [Fact]
    public void MatchesCarryTheirLineNumber()
    {
        var matches = SearchService.FindAll(Sample, "Gamma", SearchOptions.Default);

        Assert.Equal([2, 3], matches.Select(m => m.Line));
    }

    [Fact]
    public void WholeWordDoesNotMatchInsideLongerWords()
    {
        var text = "cat category cat";

        var wholeWord = SearchService.FindAll(text, "cat", new SearchOptions(WholeWord: true));
        var partial = SearchService.FindAll(text, "cat", SearchOptions.Default);

        Assert.Equal(2, wholeWord.Count);
        Assert.Equal(3, partial.Count);
    }

    [Fact]
    public void RegularExpressionsAreHonoured()
    {
        var matches = SearchService.FindAll("a1 b22 c333", @"\d{2,}", new SearchOptions(UseRegex: true));

        Assert.Equal(2, matches.Count);
        Assert.Equal("22", "a1 b22 c333"[matches[0].Start..matches[0].End]);
    }

    [Fact]
    public void AHalfTypedRegularExpressionYieldsNoMatchesInsteadOfThrowing()
    {
        var matches = SearchService.FindAll("text", "([", new SearchOptions(UseRegex: true));

        Assert.Empty(matches);
    }

    [Fact]
    public void AnEmptyQueryMatchesNothing()
    {
        Assert.Empty(SearchService.FindAll(Sample, string.Empty, SearchOptions.Default));
    }

    [Fact]
    public void FolderSearchFindsMatchesInEveryMarkdownFile()
    {
        var directory = Directory.CreateTempSubdirectory("mdread-search-");
        try
        {
            File.WriteAllText(Path.Combine(directory.FullName, "a.md"), "shared word");
            File.WriteAllText(Path.Combine(directory.FullName, "b.md"), "nothing here");
            Directory.CreateDirectory(Path.Combine(directory.FullName, "nested"));
            File.WriteAllText(Path.Combine(directory.FullName, "nested", "c.md"), "another shared word");
            File.WriteAllText(Path.Combine(directory.FullName, "ignored.png"), "shared");

            var hits = SearchService.SearchFolder(directory.FullName, "shared", SearchOptions.Default);

            Assert.Equal(2, hits.Count);
            Assert.All(hits, hit => Assert.EndsWith(".md", hit.FilePath));
        }
        finally
        {
            directory.Delete(recursive: true);
        }
    }
}

public class SettingsTests
{
    [Fact]
    public void SettingsSurviveAJsonRoundTrip()
    {
        var settings = new AppSettings
        {
            Theme = "dark",
            Language = "zh",
            EditorFontSize = 16,
            ViewMode = ViewMode.SplitHorizontal,
            WorkspaceDirectory = @"C:\notes",
        };
        settings.RecentFiles.Add("a.md");

        var restored = AppSettings.FromJson(settings.ToJson());

        Assert.Equal("dark", restored.Theme);
        Assert.Equal("zh", restored.Language);
        Assert.Equal(16, restored.EditorFontSize);
        Assert.Equal(ViewMode.SplitHorizontal, restored.ViewMode);
        Assert.Equal(@"C:\notes", restored.WorkspaceDirectory);
        Assert.Single(restored.RecentFiles);
    }

    [Fact]
    public void CorruptSettingsFileFallsBackToDefaults()
    {
        var restored = AppSettings.FromJson("{ this is not json");

        Assert.Equal("system", restored.Theme);
        Assert.Equal("zh", restored.Language);
    }

    [Fact]
    public void ThePanelPageSurvivesARoundTrip()
    {
        var settings = new AppSettings { PanelPage = PanelKind.Outline };

        var restored = AppSettings.FromJson(settings.ToJson());

        Assert.Equal(PanelKind.Outline, restored.PanelPage);
    }

    [Fact]
    public void SettingsWithoutAPanelPageStartOnTheFiles()
    {
        // A file written before the panel remembered its page has no such key.
        // It must not leave the ribbon claiming a page the panel is not on.
        var restored = AppSettings.FromJson("{ \"Theme\": \"dark\" }");

        Assert.Equal(PanelKind.Files, restored.PanelPage);
    }

    [Fact]
    public void RecentFilesAreDeduplicatedAndCapped()
    {
        var settings = new AppSettings();
        for (var i = 0; i < 20; i++)
            SettingsStore.RememberRecentFile(settings, $"note{i}.md");

        SettingsStore.RememberRecentFile(settings, "note5.md");

        Assert.Equal(12, settings.RecentFiles.Count);
        Assert.Equal("note5.md", settings.RecentFiles[0]);
        Assert.Single(settings.RecentFiles, p => p == "note5.md");
    }

    [Fact]
    public void StoreWritesAndReadsBack()
    {
        var directory = Directory.CreateTempSubdirectory("mdread-settings-");
        try
        {
            var store = new SettingsStore(directory.FullName);
            var settings = new AppSettings { Theme = "dark" };

            Assert.True(store.Save(settings));

            var loaded = store.Load();
            Assert.Equal("dark", loaded.Theme);
        }
        finally
        {
            directory.Delete(recursive: true);
        }
    }
}

public class ExportTests
{
    [Fact]
    public void ExportedPageIsSelfContained()
    {
        var html = HtmlExporter.ToStandaloneHtml("# Title\n\nBody text.", "Title", ExportTheme.Light);

        Assert.StartsWith("<!DOCTYPE html>", html);
        Assert.Contains("<title>Title</title>", html);
        Assert.Contains("Body text.", html);
        Assert.Contains("<style>", html);

        // No external stylesheet, so the file opens the same way offline.
        Assert.DoesNotContain("<link", html);
    }

    [Fact]
    public void ExportEscapesTheDocumentTitle()
    {
        var html = HtmlExporter.ToStandaloneHtml("text", "<script>alert(1)</script>", ExportTheme.Light);

        Assert.DoesNotContain("<script>", html);
        Assert.Contains("&lt;script&gt;", html);
    }

    [Fact]
    public void DarkExportUsesADarkBackground()
    {
        var html = HtmlExporter.ToStandaloneHtml("text", "t", ExportTheme.Dark);

        Assert.Contains("#1b1b1b", html);
    }

    [Fact]
    public void TheExportHasNoColourInIt()
    {
        var light = HtmlExporter.ToStandaloneHtml("# Title\n\nA [link](https://example.com).",
                                                 "Title", ExportTheme.Light);
        var dark = HtmlExporter.ToStandaloneHtml("# Title\n\nA [link](https://example.com).",
                                                "Title", ExportTheme.Dark);

        foreach (var page in new[] { light, dark })
        {
            foreach (var hex in HexColours(page))
            {
                var red = Convert.ToInt32(hex[..2], 16);
                var green = Convert.ToInt32(hex[2..4], 16);
                var blue = Convert.ToInt32(hex[4..], 16);

                Assert.True(red == green && green == blue,
                            $"{hex} is not a grey, so the exported page is not monochrome");
            }
        }
    }

    [Fact]
    public void ALinkInTheExportIsUnderlinedInk()
    {
        var html = HtmlExporter.ToStandaloneHtml("text", "t", ExportTheme.Light);

        // The same rule the preview follows: a link is ink with a line under
        // it, not a colour.
        Assert.Contains("text-decoration: underline", html);
        Assert.DoesNotContain("#0969da", html);
    }

    [Fact]
    public void TheExportSaysWhichLanguageItIsWrittenIn()
    {
        var chinese = HtmlExporter.ToStandaloneHtml("文字", "t", ExportTheme.Light, "zh-CN");
        var english = HtmlExporter.ToStandaloneHtml("text", "t", ExportTheme.Light, "en");

        // A browser picks fonts and line breaking from this, so a Chinese page
        // that claims to be English is typeset wrongly.
        Assert.Contains("<html lang=\"zh-CN\">", chinese);
        Assert.Contains("<html lang=\"en\">", english);
    }

    [Fact]
    public void AnEmptyLanguageFallsBackToEnglish()
    {
        var html = HtmlExporter.ToStandaloneHtml("text", "t", ExportTheme.Light, "   ");

        Assert.Contains("<html lang=\"en\">", html);
    }

    private static IEnumerable<string> HexColours(string html) =>
        Regex.Matches(html, @"#([0-9a-fA-F]{6})\b")
            .Select(match => match.Groups[1].Value);
}
