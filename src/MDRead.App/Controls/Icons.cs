using System;
using System.Collections.Generic;
using Avalonia;
using Avalonia.Controls;
using Avalonia.Controls.Shapes;
using Avalonia.Layout;
using Avalonia.Media;

namespace MDRead.App.Controls;

/// <summary>
/// The handful of shapes the app draws for itself.
/// </summary>
/// <remarks>
/// The settings button used to be the character U+2699. On Windows that
/// character is handed to the colour emoji font, so the one button that was
/// meant to be neutral grey came out purple, and it was the only colour on the
/// screen. Drawing the shape removes the gamble: the same gear appears on
/// every platform, and it can only ever be the colour the palette asks for.
/// </remarks>
public static class Icons
{
    /// <summary>
    /// A cog: a ring with <paramref name="teeth"/> teeth around it and a hole
    /// through the middle.
    /// </summary>
    public static Geometry Gear(double radius = 9, int teeth = 8, double hole = 3.4)
    {
        var geometry = new PathGeometry { FillRule = FillRule.EvenOdd };

        // The teeth are a polar outline: a root radius between them and the
        // full radius across the top of each one.
        const double root = 0.66;
        const double flank = 0.26;
        var pitch = 2 * Math.PI / teeth;

        var outlinePoints = new List<Point>();
        for (var i = 0; i < teeth; i++)
        {
            var origin = i * pitch;
            (double Angle, double Scale)[] corners =
            [
                (origin, root),
                (origin + pitch * flank, 1),
                (origin + pitch * (1 - flank), 1),
                (origin + pitch, root),
            ];

            foreach (var (angle, scale) in corners)
            {
                outlinePoints.Add(new Point(
                    Math.Cos(angle) * radius * scale,
                    Math.Sin(angle) * radius * scale));
            }
        }

        geometry.Figures ??= new PathFigures();
        geometry.Figures.Add(Figure(outlinePoints));

        // The hole is a second contour. The even-odd rule turns it into a hole
        // rather than another filled shape.
        var holePoints = new List<Point>();
        for (var i = 0; i < 32; i++)
        {
            var angle = 2 * Math.PI * i / 32;
            holePoints.Add(new Point(Math.Cos(angle) * hole, Math.Sin(angle) * hole));
        }

        geometry.Figures.Add(Figure(holePoints));

        return geometry;
    }

    private static PathFigure Figure(List<Point> points)
    {
        var segments = new PathSegments();
        for (var i = 1; i < points.Count; i++)
            segments.Add(new LineSegment { Point = points[i] });

        return new PathFigure
        {
            IsClosed = true,
            StartPoint = points[0],
            Segments = segments,
        };
    }

    /// <summary>
    /// A tick, drawn the way a hand makes one: down and across, then up.
    /// </summary>
    public static Geometry Check(double size = 10)
    {
        var figure = new PathFigure
        {
            IsClosed = false,
            StartPoint = new Point(0.10 * size, 0.52 * size),
        };

        var segments = new PathSegments
        {
            new LineSegment { Point = new Point(0.36 * size, 0.78 * size) },
            new LineSegment { Point = new Point(0.92 * size, 0.18 * size) },
        };

        figure.Segments = segments;

        var geometry = new PathGeometry();
        geometry.Figures ??= new PathFigures();
        geometry.Figures.Add(figure);
        return geometry;
    }

    /// <summary>
    /// A task-list checkbox, drawn rather than typed.
    /// </summary>
    /// <remarks>
    /// The characters U+2610 and U+2611 are handed to the colour emoji font on
    /// most systems, which puts a violet box in the middle of a grey document.
    /// Drawing the box keeps the preview in the same palette as everything
    /// else, on every platform.
    /// </remarks>
    public static Control CheckBox(bool isChecked, IBrush ink, IBrush onInk, IBrush border)
    {
        var box = new Border
        {
            Width = 13,
            Height = 13,
            CornerRadius = new CornerRadius(3),
            BorderThickness = new Thickness(1),
            Background = isChecked ? ink : Brushes.Transparent,
            BorderBrush = isChecked ? ink : border,
            VerticalAlignment = VerticalAlignment.Top,
        };

        if (isChecked)
        {
            box.Child = new Avalonia.Controls.Shapes.Path
            {
                Data = Check(),
                Stroke = onInk,
                StrokeThickness = 1.5,
                StrokeLineCap = PenLineCap.Round,
                StrokeJoin = PenLineJoin.Round,
                Stretch = Stretch.Uniform,
                Margin = new Thickness(2.5),
            };
        }

        return box;
    }
}
