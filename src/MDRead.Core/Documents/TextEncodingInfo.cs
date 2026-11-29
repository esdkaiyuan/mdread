using System.Text;

namespace MDRead.Core.Documents;

/// <summary>
/// A text encoding a markdown file can be stored in, together with whether the
/// file carries a byte order mark.
/// </summary>
/// <remarks>
/// Encoding is tracked per document rather than assumed to be UTF-8, because a
/// markdown file written on a Chinese Windows machine is very often GB18030 and
/// silently re-saving it as UTF-8 corrupts every non-ASCII character. Windows
/// only ships the GB18030 code page when the optional "beta: use Unicode UTF-8"
/// setting is off, so <see cref="IsAvailable"/> has to be checked at runtime.
/// </remarks>
public sealed record TextEncodingInfo(string Name, int CodePage, bool WritesBom)
{
    public static readonly TextEncodingInfo Utf8 = new("UTF-8", 65001, false);
    public static readonly TextEncodingInfo Utf8Bom = new("UTF-8 with BOM", 65001, true);
    public static readonly TextEncodingInfo Utf16Le = new("UTF-16 LE", 1200, true);
    public static readonly TextEncodingInfo Utf16Be = new("UTF-16 BE", 1201, true);
    public static readonly TextEncodingInfo Gb18030 = new("GB18030", 54936, false);

    /// <summary>Encodings offered in the manual re-open menu, in menu order.</summary>
    public static IReadOnlyList<TextEncodingInfo> All { get; } =
    [
        Utf8, Utf8Bom, Utf16Le, Utf16Be, Gb18030,
    ];

    /// <summary>False when this machine has no code page provider for the encoding.</summary>
    public bool IsAvailable
    {
        get
        {
            try
            {
                _ = Encoding.GetEncoding(CodePage);
                return true;
            }
            catch (ArgumentException)
            {
                return false;
            }
            catch (NotSupportedException)
            {
                return false;
            }
        }
    }

    public Encoding CreateEncoder()
    {
        var encoding = Encoding.GetEncoding(CodePage);
        return WritesBom && encoding is UTF8Encoding
            ? new UTF8Encoding(encoderShouldEmitUTF8Identifier: true)
            : encoding;
    }

    public override string ToString() => Name;
}
