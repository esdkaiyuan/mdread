using System.Text.RegularExpressions;

namespace MDRead.Core.Search;

/// <summary>Whether the three toggles next to the search box are on.</summary>
public sealed record SearchOptions(bool CaseSensitive = false, bool WholeWord = false, bool UseRegex = false)
{
    public static SearchOptions Default { get; } = new();
}

/// <summary>A hit inside one document.</summary>
public sealed record SearchMatch(int Start, int Length, int Line, string LineText)
{
    public int End => Start + Length;
}

/// <summary>
/// A hit found while searching a folder. The offset is what lets the caller open
/// the file and put the caret on the word that matched, rather than at the top.
/// </summary>
public sealed record FileSearchHit(string FilePath, int Line, string LineText, int Offset, int Length);

public static class SearchService
{
    /// <summary>Refuses to search very large files; they are never markdown notes.</summary>
    private const long MaxFileBytes = 8 * 1024 * 1024;

    /// <summary>
    /// Every hit of <paramref name="query"/> in <paramref name="text"/>, in order.
    /// An empty query yields nothing rather than matching every position.
    /// </summary>
    public static IReadOnlyList<SearchMatch> FindAll(string text, string query, SearchOptions options)
    {
        if (string.IsNullOrEmpty(text) || string.IsNullOrEmpty(query))
            return [];

        Regex regex;
        try
        {
            regex = BuildRegex(query, options);
        }
        catch (ArgumentException)
        {
            // A half-typed regular expression is the normal state of the field
            // while someone is typing it; that is not an error worth showing.
            return [];
        }

        var matches = new List<SearchMatch>();
        var lineStarts = LineStarts(text);

        foreach (Match match in regex.Matches(text))
        {
            if (match.Length == 0)
                continue;

            var lineIndex = LineOf(lineStarts, match.Index);
            matches.Add(new SearchMatch(match.Index, match.Length, lineIndex + 1,
                                        LineTextAt(text, lineStarts, lineIndex)));
        }

        return matches;
    }

    /// <summary>
    /// Searches every markdown file under <paramref name="root"/>. Stops at
    /// <paramref name="limit"/> hits so a broad query cannot freeze the UI.
    /// </summary>
    public static IReadOnlyList<FileSearchHit> SearchFolder(
        string root,
        string query,
        SearchOptions options,
        IEnumerable<string>? extensions = null,
        int limit = 2000,
        CancellationToken cancellationToken = default)
    {
        if (string.IsNullOrWhiteSpace(root) || string.IsNullOrEmpty(query) || !Directory.Exists(root))
            return [];

        var suffixes = (extensions ?? [".md", ".markdown", ".mdown", ".txt"]).ToArray();
        var hits = new List<FileSearchHit>();
        var enumeration = new EnumerationOptions
        {
            RecurseSubdirectories = true,
            IgnoreInaccessible = true,
            AttributesToSkip = FileAttributes.Hidden | FileAttributes.System,
        };

        foreach (var file in Directory.EnumerateFiles(root, "*", enumeration))
        {
            // A second search supersedes the first; stopping here is what keeps a
            // broad query on a big folder from pinning a core after the user has
            // already typed something else.
            if (cancellationToken.IsCancellationRequested)
                return hits;

            if (!suffixes.Any(s => file.EndsWith(s, StringComparison.OrdinalIgnoreCase)))
                continue;

            try
            {
                var info = new FileInfo(file);
                if (info.Length > MaxFileBytes)
                    continue;

                var decoded = Documents.TextFile.Read(file);
                foreach (var match in FindAll(decoded.Text, query, options))
                {
                    hits.Add(new FileSearchHit(file, match.Line, match.LineText.Trim(),
                                               match.Start, match.Length));
                    if (hits.Count >= limit)
                        return hits;
                }
            }
            catch (IOException)
            {
                // A file that disappeared or is locked mid-scan is not a failure.
            }
            catch (UnauthorizedAccessException)
            {
            }
        }

        return hits;
    }

    private static Regex BuildRegex(string query, SearchOptions options)
    {
        var pattern = options.UseRegex ? query : Regex.Escape(query);

        if (options.WholeWord)
            pattern = $@"(?<![\w])(?:{pattern})(?![\w])";

        var flags = RegexOptions.Multiline | RegexOptions.CultureInvariant;
        if (!options.CaseSensitive)
            flags |= RegexOptions.IgnoreCase;

        return new Regex(pattern, flags, TimeSpan.FromSeconds(2));
    }

    private static List<int> LineStarts(string text)
    {
        var starts = new List<int> { 0 };
        for (var i = 0; i < text.Length; i++)
        {
            if (text[i] == '\n')
                starts.Add(i + 1);
        }

        return starts;
    }

    /// <summary>Zero-based index of the line containing <paramref name="offset"/>.</summary>
    private static int LineOf(List<int> starts, int offset)
    {
        var index = starts.BinarySearch(offset);
        return index >= 0 ? index : ~index - 1;
    }

    private static string LineTextAt(string text, List<int> starts, int line)
    {
        var start = starts[line];
        var end = line + 1 < starts.Count ? starts[line + 1] : text.Length;
        return text[start..end].TrimEnd('\r', '\n');
    }
}
