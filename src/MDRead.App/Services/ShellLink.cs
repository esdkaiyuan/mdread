using System.Diagnostics;

namespace MDRead.App.Services;

/// <summary>
/// Hands a URL to the operating system's default handler.
/// </summary>
public static class ShellLink
{
    /// <summary>
    /// Only web and mail links are opened. A markdown file can contain any scheme,
    /// and launching whatever a document names is how a note turns into a way to
    /// run a local program.
    /// </summary>
    private static readonly string[] AllowedSchemes = ["http", "https", "mailto"];

    public static void Open(string? target)
    {
        if (string.IsNullOrWhiteSpace(target))
            return;

        // In-document anchors ("#section") have nothing to hand to the browser.
        if (target.StartsWith('#'))
            return;

        if (Uri.TryCreate(target, UriKind.Absolute, out var uri))
        {
            if (!AllowedSchemes.Contains(uri.Scheme, StringComparer.OrdinalIgnoreCase))
                return;

            Launch(uri.AbsoluteUri);
            return;
        }

        // A relative link points at a sibling note. Opening it in the editor is the
        // useful behaviour, but that needs the document session; the browser can
        // at least show it, so resolve against the working directory.
        if (File.Exists(target))
            Launch(Path.GetFullPath(target));
    }

    private static void Launch(string target)
    {
        try
        {
            Process.Start(new ProcessStartInfo(target) { UseShellExecute = true });
        }
        catch (Exception ex) when (ex is System.ComponentModel.Win32Exception or InvalidOperationException)
        {
            // No handler registered for the scheme; nothing sensible to do.
        }
    }
}
