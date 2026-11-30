using Avalonia;
using Avalonia.Media;

namespace MDRead.App.Services;

/// <summary>
/// How the app draws its text.
/// </summary>
/// <remarks>
/// Subpixel antialiasing gives every glyph a fringe of colour: the rasteriser
/// lights one of the three colour channels in each column of the letter, and a
/// line of grey text comes out fringed in blue, orange and green. The
/// interface here has no colour in it on purpose, and those fringes are the
/// one place a hue could still creep in — and the one place a screenshot stops
/// being the same on every machine, which matters when a build script checks
/// the pixels. Plain antialiasing keeps the greys greys.
/// </remarks>
public static class TextRendering
{
    /// <summary>
    /// Draws the text under <paramref name="root"/> with plain antialiasing.
    /// The setting is inherited by everything below it.
    /// </summary>
    public static void UseGreyAntialiasing(Visual root) =>
        TextOptions.SetTextRenderingMode(root, TextRenderingMode.Antialias);
}
