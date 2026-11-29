using System.ComponentModel;
using System.Runtime.CompilerServices;

namespace MDRead.Core.Documents;

/// <summary>
/// One open file: its text, where it came from, and how it has to be written back.
/// </summary>
/// <remarks>
/// Deliberately UI-free. The view models wrap this, the tests drive it directly.
/// </remarks>
public sealed class MarkdownDocument : INotifyPropertyChanged
{
    private string _text = string.Empty;
    private string? _filePath;
    private string _displayName;
    private bool _isModified;
    private TextEncodingInfo _encoding = TextEncodingInfo.Utf8;
    private LineEnding _lineEnding = LineEndings.Detect(string.Empty);

    public MarkdownDocument(string? filePath = null, string? displayName = null)
    {
        _filePath = filePath;
        _displayName = displayName ?? (filePath is null
            ? "Untitled"
            : Path.GetFileName(filePath));
    }

    public event PropertyChangedEventHandler? PropertyChanged;

    public Guid Id { get; } = Guid.NewGuid();

    /// <summary>Absolute path on disk, or null for a buffer that was never saved.</summary>
    public string? FilePath
    {
        get => _filePath;
        private set
        {
            if (Set(ref _filePath, value) && value is not null)
                DisplayName = Path.GetFileName(value);
        }
    }

    public bool IsUntitled => FilePath is null;

    /// <summary>What the tab shows: the file name, or the title of an unsaved buffer.</summary>
    public string DisplayName
    {
        get => _displayName;
        set => Set(ref _displayName, value);
    }

    public string Text
    {
        get => _text;
        set
        {
            if (Set(ref _text, value ?? string.Empty))
                IsModified = true;
        }
    }

    public bool IsModified
    {
        get => _isModified;
        private set => Set(ref _isModified, value);
    }

    public TextEncodingInfo Encoding
    {
        get => _encoding;
        private set => Set(ref _encoding, value);
    }

    public LineEnding LineEnding
    {
        get => _lineEnding;
        private set => Set(ref _lineEnding, value);
    }

    public string? DirectoryPath =>
        FilePath is null ? null : Path.GetDirectoryName(FilePath);

    public static MarkdownDocument FromFile(string path)
    {
        var decoded = TextFile.Read(path);
        var document = new MarkdownDocument(path);
        document._text = decoded.Text;
        document._encoding = decoded.Encoding;
        document._lineEnding = decoded.LineEnding;
        document._isModified = false;
        document.DisplayName = Path.GetFileName(path);
        return document;
    }

    /// <summary>Reloads from disk, discarding unsaved changes.</summary>
    public void Reload()
    {
        if (FilePath is null)
            return;

        var decoded = TextFile.Read(FilePath);
        _text = decoded.Text;
        _encoding = decoded.Encoding;
        _lineEnding = decoded.LineEnding;
        IsModified = false;
        OnPropertyChanged(nameof(Text));
    }

    /// <summary>Re-reads the file using an explicitly chosen encoding.</summary>
    public void ReloadWithEncoding(TextEncodingInfo encoding)
    {
        if (FilePath is null)
            return;

        TextFile.EnsureCodePagesRegistered();
        var bytes = File.ReadAllBytes(FilePath);
        var text = encoding.CreateEncoder().GetString(bytes);
        _text = text;
        _encoding = encoding;
        IsModified = false;
        OnPropertyChanged(nameof(Text));
    }

    /// <summary>
    /// Writes the document to <paramref name="path"/> (or its current path) and
    /// adopts that path. Returns false when there is nowhere to write to.
    /// </summary>
    public bool Save(string? path = null)
    {
        var target = path ?? FilePath;
        if (string.IsNullOrWhiteSpace(target))
            return false;

        // Adopting the new path before the write would leave the document
        // pointing at a file that was never created if the write throws.
        TextFile.Write(target, Text, Encoding, LineEnding);
        FilePath = target;
        IsModified = false;
        return true;
    }

    public void SetEncoding(TextEncodingInfo encoding) => Encoding = encoding;

    public void SetLineEnding(LineEnding ending)
    {
        if (LineEnding == ending)
            return;

        // Normalising the in-memory text keeps editor offsets and the saved bytes
        // in agreement; nothing surprises the user on the next save.
        var normalised = LineEndings.Normalize(Text, ending);
        LineEnding = ending;
        if (normalised != Text)
        {
            _text = normalised;
            OnPropertyChanged(nameof(Text));
            IsModified = true;
        }
    }

    private bool Set<T>(ref T field, T value, [CallerMemberName] string? property = null)
    {
        if (EqualityComparer<T>.Default.Equals(field, value))
            return false;

        field = value;
        OnPropertyChanged(property);
        return true;
    }

    private void OnPropertyChanged(string? property) =>
        PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(property));
}
