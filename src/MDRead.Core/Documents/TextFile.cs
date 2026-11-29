using System.Text;

namespace MDRead.Core.Documents;

/// <summary>Text plus the encoding and line ending it was stored with.</summary>
public sealed record DecodedText(string Text, TextEncodingInfo Encoding, LineEnding LineEnding);

/// <summary>
/// Reads and writes text files without losing how they were encoded.
/// </summary>
public static class TextFile
{
    private static int s_providerRegistered;

    /// <summary>
    /// .NET Core ships UTF-8/UTF-16 only; the legacy code pages (GB18030 among
    /// them) live in a separate provider that has to be registered once per
    /// process. Without it every GB18030 file looks undecodable.
    /// </summary>
    public static void EnsureCodePagesRegistered()
    {
        if (Interlocked.Exchange(ref s_providerRegistered, 1) == 0)
            Encoding.RegisterProvider(CodePagesEncodingProvider.Instance);
    }

    public static DecodedText Read(string path)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(path);
        EnsureCodePagesRegistered();

        var bytes = File.ReadAllBytes(path);
        return Decode(bytes);
    }

    public static DecodedText Decode(ReadOnlySpan<byte> bytes)
    {
        if (bytes.Length >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF)
            return DecodeWith(bytes[3..], new UTF8Encoding(false), TextEncodingInfo.Utf8Bom);

        if (bytes.Length >= 2 && bytes[0] == 0xFF && bytes[1] == 0xFE)
            return DecodeWith(bytes[2..], new UnicodeEncoding(false, false), TextEncodingInfo.Utf16Le);

        if (bytes.Length >= 2 && bytes[0] == 0xFE && bytes[1] == 0xFF)
            return DecodeWith(bytes[2..], new UnicodeEncoding(true, false), TextEncodingInfo.Utf16Be);

        // No BOM: UTF-8 is the safe default, but only if the bytes really are
        // valid UTF-8. A GB18030 file almost never is.
        try
        {
            var strict = new UTF8Encoding(false, throwOnInvalidBytes: true);
            var text = strict.GetString(bytes);
            return new DecodedText(text, TextEncodingInfo.Utf8, LineEndings.Detect(text));
        }
        catch (DecoderFallbackException)
        {
            // fall through
        }

        if (TextEncodingInfo.Gb18030.IsAvailable)
        {
            var gb = Encoding.GetEncoding(TextEncodingInfo.Gb18030.CodePage);
            var text = gb.GetString(bytes);
            return new DecodedText(text, TextEncodingInfo.Gb18030, LineEndings.Detect(text));
        }

        var latin = Encoding.Latin1.GetString(bytes);
        return new DecodedText(latin, TextEncodingInfo.Utf8, LineEndings.Detect(latin));
    }

    private static DecodedText DecodeWith(ReadOnlySpan<byte> payload, Encoding encoding, TextEncodingInfo info)
    {
        var text = encoding.GetString(payload);
        return new DecodedText(text, info, LineEndings.Detect(text));
    }

    /// <summary>Writes <paramref name="text"/> using the document's own encoding and terminator.</summary>
    public static void Write(string path, string text, TextEncodingInfo encoding, LineEnding lineEnding)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(path);
        EnsureCodePagesRegistered();

        var body = LineEndings.Normalize(text, lineEnding);
        var encoder = encoding.CreateEncoder();
        var preamble = encoder.GetPreamble();
        var payload = encoder.GetBytes(body);

        // Write in one shot: a partial write would leave a truncated document if
        // the process died between the two halves.
        using var stream = new FileStream(path, FileMode.Create, FileAccess.Write, FileShare.None);
        stream.Write(preamble);
        stream.Write(payload);
    }
}
