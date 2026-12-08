using System.Text;
using MDRead.Core.Markdown;

namespace MDRead.Core.Export;

public enum ExportTheme
{
    Light,
    Dark,
}

/// <summary>
/// Renders a document to a self-contained HTML file: stylesheet inline, no
/// external requests, so it opens the same way on a machine with no network.
/// </summary>
public static class HtmlExporter
{
    /// <param name="markdown">The document.</param>
    /// <param name="title">What the tab and the file name show.</param>
    /// <param name="theme">Light or dark page.</param>
    /// <param name="language">
    /// The BCP 47 tag for the document, written to the page's <c>lang</c>. It is
    /// not decoration: a browser picks fonts, quotes and line-breaking rules
    /// from it, so a Chinese page that claims to be English is typeset wrongly.
    /// </param>
    public static string ToStandaloneHtml(
        string markdown, string title, ExportTheme theme, string language = "en")
    {
        var body = Markdig.Markdown.ToHtml(markdown ?? string.Empty, MarkdownService.Pipeline);
        var builder = new StringBuilder(body.Length + 4096);

        var tag = string.IsNullOrWhiteSpace(language) ? "en" : language.Trim();

        builder.AppendLine("<!DOCTYPE html>");
        builder.Append("<html lang=\"").Append(System.Net.WebUtility.HtmlEncode(tag)).AppendLine("\">");
        builder.AppendLine("<head>");
        builder.AppendLine("<meta charset=\"utf-8\">");
        builder.AppendLine("<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">");
        builder.Append("<title>").Append(System.Net.WebUtility.HtmlEncode(title)).AppendLine("</title>");
        builder.AppendLine("<style>");
        builder.AppendLine(stylesheet(theme));
        builder.AppendLine("</style>");
        builder.AppendLine("</head>");
        builder.AppendLine("<body>");
        builder.AppendLine("<main class=\"markdown-body\">");
        builder.AppendLine(body);
        builder.AppendLine("</main>");
        builder.AppendLine("</body>");
        builder.AppendLine("</html>");
        return builder.ToString();
    }

    private static string stylesheet(ExportTheme theme)
    {
        var dark = theme == ExportTheme.Dark;

        // The same neutrals the application itself uses. An exported file that
        // came out in a different palette would be the one place where the
        // interface stopped being monochrome, and a link in blue on a page of
        // black ink is the loudest way to break that rule.
        var background = dark ? "#1b1b1b" : "#ffffff";
        var foreground = dark ? "#e6e6e6" : "#161616";
        var muted = dark ? "#9a9a9a" : "#6b6b6b";
        var border = dark ? "#3a3a3a" : "#dcdcdc";
        var surface = dark ? "#232323" : "#f6f6f6";

        return $$"""
            :root { color-scheme: {{(dark ? "dark" : "light")}}; accent-color: {{foreground}}; }
            * { box-sizing: border-box; }
            body {
              margin: 0;
              padding: 40px 20px 80px;
              background: {{background}};
              color: {{foreground}};
              font: 16px/1.65 "Segoe UI", "Helvetica Neue", Arial, "PingFang SC", "Microsoft YaHei", sans-serif;
              -webkit-font-smoothing: antialiased;
            }
            .markdown-body { max-width: 780px; margin: 0 auto; }
            h1, h2, h3, h4, h5, h6 { margin: 1.8em 0 0.6em; line-height: 1.3; font-weight: 600; }
            h1 { font-size: 2em; padding-bottom: 0.3em; border-bottom: 1px solid {{border}}; }
            h2 { font-size: 1.5em; padding-bottom: 0.3em; border-bottom: 1px solid {{border}}; }
            h3 { font-size: 1.25em; }
            h4 { font-size: 1em; }
            p { margin: 0 0 1em; }
            a { color: {{foreground}}; text-decoration: underline; }
            a:hover { text-decoration: underline; }
            code {
              font: 0.875em/1.5 "Cascadia Mono", Consolas, "SF Mono", Menlo, monospace;
              background: {{surface}};
              padding: 0.15em 0.4em;
              border-radius: 4px;
            }
            pre {
              background: {{surface}};
              border: 1px solid {{border}};
              border-radius: 8px;
              padding: 14px 16px;
              overflow: auto;
            }
            pre code { background: none; padding: 0; font-size: 0.86em; }
            blockquote {
              margin: 0 0 1em;
              padding: 0.2em 1em;
              color: {{muted}};
              border-left: 4px solid {{border}};
            }
            table { border-collapse: collapse; width: 100%; margin: 0 0 1em; }
            th, td { border: 1px solid {{border}}; padding: 7px 12px; text-align: left; }
            th { background: {{surface}}; font-weight: 600; }
            img { max-width: 100%; }
            hr { border: 0; border-top: 1px solid {{border}}; margin: 2em 0; }
            ul, ol { padding-left: 1.6em; margin: 0 0 1em; }
            li + li { margin-top: 0.25em; }
            ul.contains-task-list { list-style: none; padding-left: 1em; }
            input[type="checkbox"] { margin-right: 0.5em; }
            """;
    }
}
