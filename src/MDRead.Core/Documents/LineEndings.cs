using System.Text;

namespace MDRead.Core.Documents;

/// <summary>The line terminator a file was read with, so it can be written back unchanged.</summary>
public enum LineEnding
{
    /// <summary>Unix style <c>\n</c>.</summary>
    Lf,

    /// <summary>Windows style <c>\r\n</c>.</summary>
    CrLf,

    /// <summary>Classic Mac style <c>\r</c>. Rare, but files written by old tools still exist.</summary>
    Cr,
}

public static class LineEndings
{
    /// <summary>
    /// Picks the dominant terminator in <paramref name="text"/>. Mixed files are
    /// reported by their first terminator, which is what editors conventionally use.
    /// </summary>
    public static LineEnding Detect(string text)
    {
        ArgumentNullException.ThrowIfNull(text);

        for (var i = 0; i < text.Length; i++)
        {
            if (text[i] == '\r')
                return i + 1 < text.Length && text[i + 1] == '\n' ? LineEnding.CrLf : LineEnding.Cr;

            if (text[i] == '\n')
                return LineEnding.Lf;
        }

        return Environment.NewLine == "\r\n" ? LineEnding.CrLf : LineEnding.Lf;
    }

    public static string Of(LineEnding ending) => ending switch
    {
        LineEnding.CrLf => "\r\n",
        LineEnding.Cr => "\r",
        _ => "\n",
    };

    /// <summary>Rewrites every terminator in <paramref name="text"/> to <paramref name="ending"/>.</summary>
    public static string Normalize(string text, LineEnding ending)
    {
        ArgumentNullException.ThrowIfNull(text);

        var target = Of(ending);
        if (target == "\n")
            return text.Replace("\r\n", "\n", StringComparison.Ordinal).Replace('\r', '\n');

        var builder = new StringBuilder(text.Length + text.Length / 16);
        for (var i = 0; i < text.Length; i++)
        {
            var c = text[i];
            if (c == '\r')
            {
                if (i + 1 < text.Length && text[i + 1] == '\n')
                    i++;
                builder.Append(target);
            }
            else if (c == '\n')
            {
                builder.Append(target);
            }
            else
            {
                builder.Append(c);
            }
        }

        return builder.ToString();
    }
}
