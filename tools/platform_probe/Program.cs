using System;
using System.Collections;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Text.Json;
using System.Text.RegularExpressions;
using System.Xml.Linq;
using Avalonia;
using Avalonia.Controls;
using Avalonia.Markup.Xaml;
using Avalonia.Markup.Xaml.Styling;
using Avalonia.Media;
using Avalonia.Styling;

namespace MDRead.PlatformProbe;

/// <summary>
/// Audits the colour that the platform theme would put on screen.
///
/// Avalonia's Fluent2 theme paints its controls from a palette of its own, and
/// that palette is blue. The app is monochrome on purpose, so every one of
/// those has to lose its hue. Two things make that harder than it looks:
///
///   * The platform's palette is not a list of colours the app chooses from;
///     it is several hundred keys, most of them literal values that do not
///     derive from the accent. Overriding the accent therefore does not
///     neutralise the selection bar, the checkbox fill or the error colour.
///
///   * A resource whose CLR type does not match the platform's own is not a
///     colour problem but a crash: the theme binds it to a property of a
///     specific type, and supplying a brush where a colour belongs throws
///     inside the binding. The dark theme refused to start once because of
///     exactly that.
///
/// So this tool does not reason about the palette, it asks the running
/// application. It reads App.axaml, assembles the resource tree the way the
/// application does, then resolves every key the platform defines and reports
/// two facts: whether the value that would reach the screen still carries a
/// hue, and whether the application's own override changed the value's type.
///
/// Usage:
///     dotnet run --project tools/platform_probe -- dump   &lt;out.json&gt;
///     dotnet run --project tools/platform_probe -- audit  &lt;out.json&gt;
/// </summary>
internal static class Program
{
    private static int Main(string[] args)
    {
        var command = args.Length > 0 ? args[0] : "audit";
        var output = args.Length > 1 ? args[1] : null;

        Mode = command;
        Output = output;

        AppBuilder.Configure<Probe>()
            .UsePlatformDetect()
            .StartWithClassicDesktopLifetime(args: Array.Empty<string>());

        return 0;
    }

    /// <summary>The application under audit.</summary>
    private sealed class Probe : Application
    {
        public override void Initialize()
        {
            if (Mode == "dump")
            {
                // The platform palette on its own, with nothing of the app's
                // own in the way. This is the "before" picture.
                Styles.Add(new Avalonia.Themes.Fluent2.Fluent2Theme());
                Styles.Add(new StyleInclude(new Uri("avares://AvaloniaEdit/"))
                {
                    Source = new Uri("avares://AvaloniaEdit/Themes/Fluent/AvaloniaEdit.xaml"),
                });
            }
            else
            {
                LoadAppWiring();
            }
        }

        public override void OnFrameworkInitializationCompleted()
        {
            if (Mode == "editor")
            {
                EditorAudit();
                Environment.Exit(0);
            }

            var report = Mode == "dump" ? Dump() : Audit();
            if (Output != null)
            {
                File.WriteAllText(Output, JsonSerializer.Serialize(report, Options));
                Console.WriteLine($"wrote {Output}");
            }
            Environment.Exit(0);
        }

        /// <summary>
        /// Builds the editor's theme and works out what it needs.
        ///
        /// The editor ships a theme written against an older platform theme,
        /// and it refers to a handful of resources that the current one does
        /// not have. One of those it asks for by StaticResource, which throws
        /// rather than going quietly missing: the theme simply fails to build,
        /// and the application stops with it.
        ///
        /// This walks the failure one key at a time. Each round it reads the
        /// complaint, supplies the missing key, and tries again. A key that is
        /// then supplied with the wrong type produces a different complaint,
        /// which names the type that was wanted, so the loop converges on the
        /// right shape for each one.
        /// </summary>
        private static void EditorAudit()
        {
            var app = Application.Current!;
            var supplied = new Dictionary<string, string>();

            for (var round = 0; round < 40; round++)
            {
                try
                {
                    app.Styles.TryGetResource(Sentinel, ThemeVariant.Light, out _);
                    Console.WriteLine("the editor theme builds");
                    break;
                }
                catch (Exception ex)
                {
                    Console.WriteLine($"[{round}] {ex.GetType().Name}: {ex.Message}");

                    var missing = Regex.Match(ex.Message, "Static resource '([^']+)' not found");
                    if (!missing.Success)
                    {
                        var cast = Regex.Match(ex.Message, @"Unable to cast '([^']+)' to '([^']+)'");
                        if (cast.Success)
                        {
                            var key = LastSupplied(supplied);
                            Console.WriteLine($"    -> {key} wants a {cast.Groups[2].Value}");
                            supplied[key] = cast.Groups[2].Value;
                            app.Resources[key] = ValueFor(cast.Groups[2].Value);
                            continue;
                        }

                        Console.WriteLine("the complaint is not one this loop knows how to answer");
                        break;
                    }

                    var name = missing.Groups[1].Value;
                    var choice = supplied.TryGetValue(name, out var previous)
                        ? Next(previous)
                        : "Color";

                    supplied[name] = choice;
                    app.Resources[name] = ValueFor(choice);
                    Console.WriteLine($"    -> supplying {name} as {choice}");
                }
            }

            Console.WriteLine();
            foreach (var (key, kind) in supplied)
                Console.WriteLine($"{key} = {kind}");
        }

        private const string Sentinel = "ToolTipBorderThemeThickness";

        private static string LastSupplied(Dictionary<string, string> supplied) =>
            supplied.Keys.Last();

        private static string Next(string previous) => previous switch
        {
            "Color" => "SolidColorBrush",
            "SolidColorBrush" => "Thickness",
            "Thickness" => "Double",
            _ => "Color",
        };

        private static object ValueFor(string kind) => kind switch
        {
            "Color" => Color.Parse("#FF161616"),
            "SolidColorBrush" => new SolidColorBrush(Color.Parse("#FF161616")),
            "Thickness" => new Thickness(1),
            "Double" => 1.0,
            _ => Color.Parse("#FF161616"),
        };

        /// <summary>
        /// Builds the resource tree exactly as App.axaml declares it, by
        /// reading that file rather than by copying it. A copy would drift the
        /// moment a resource dictionary was added, and the whole point of the
        /// audit is that it measures the application and not a description of
        /// it.
        /// </summary>
        private void LoadAppWiring()
        {
            var path = FindAppAxaml();
            Console.WriteLine($"app markup: {path}");
            var xaml = XDocument.Load(path);
            var root = xaml.Root!;
            var ns = root.Name.Namespace;

            foreach (var element in root.Element(ns + "Application.Styles")!.Elements())
            {
                switch (element.Name.LocalName)
                {
                    case "Fluent2Theme":
                        Styles.Add(new Avalonia.Themes.Fluent2.Fluent2Theme());
                        break;
                    case "StyleInclude":
                        Styles.Add(new StyleInclude(new Uri("avares://MDRead.App/"))
                        {
                            Source = new Uri(element.Attribute("Source")!.Value),
                        });
                        break;
                }
            }

            var resources = new ResourceDictionary();
            var merged = resources.MergedDictionaries;
            var resourceRoot = root.Element(ns + "Application.Resources")!.Element(ns + "ResourceDictionary")!;
            foreach (var element in resourceRoot.Element(ns + "ResourceDictionary.MergedDictionaries")!.Elements())
            {
                if (element.Name.LocalName != "ResourceInclude") continue;
                merged.Add(new ResourceInclude(new Uri("avares://MDRead.App/"))
                {
                    Source = new Uri(element.Attribute("Source")!.Value),
                });
            }

            Resources = resources;
        }

        private static string FindAppAxaml()
        {
            var directory = new DirectoryInfo(AppContext.BaseDirectory);
            while (directory != null)
            {
                var candidate = Path.Combine(directory.FullName, "src", "MDRead.App", "App.axaml");
                if (File.Exists(candidate)) return candidate;
                directory = directory.Parent;
            }

            throw new FileNotFoundException(
                "App.axaml was not found above " + AppContext.BaseDirectory +
                ". Run the probe from inside the repository.");
        }
    }

    private static readonly JsonSerializerOptions Options = new() { WriteIndented = true };

    /// <summary>Lookups that threw, and why.</summary>
    private static readonly List<string> Failures = new();

    internal static string Mode = "audit";
    internal static string? Output;

    // ---------------------------------------------------------------- dump

    /// <summary>
    /// The platform palette on its own: every key it defines, the colour it
    /// holds and the CLR type of that colour.
    /// </summary>
    private static Dictionary<string, object> Dump()
    {
        var result = new Dictionary<string, object>();

        foreach (var variant in new[] { ThemeVariant.Light, ThemeVariant.Dark })
        {
            var entries = new SortedDictionary<string, object>();
            foreach (var (key, value) in PlatformEntries(variant))
            {
                entries[key] = new
                {
                    type = value?.GetType().Name ?? "null",
                    value = Describe(value),
                    hue = HasHue(value),
                };
            }

            result[variant.ToString()] = entries;
        }

        foreach (var failure in Failures.Distinct())
            Console.WriteLine("lookup failed -> " + failure);

        return result;
    }

    // --------------------------------------------------------------- audit

    /// <summary>
    /// The application as it actually behaves: every key resolved through the
    /// real resource chain, compared against what the platform alone would
    /// have supplied.
    /// </summary>
    private static Dictionary<string, object> Audit()
    {
        var result = new Dictionary<string, object>();
        var typeErrors = new List<object>();
        var typeNotes = new List<object>();
        var coloured = new List<object>();

        foreach (var variant in new[] { ThemeVariant.Light, ThemeVariant.Dark })
        {
            var entries = new SortedDictionary<string, object>();
            var count = 0;

            foreach (var (key, platformValue) in PlatformEntries(variant))
            {
                count++;

                var appValue = platformValue;
                try
                {
                    if (Application.Current!.TryGetResource(key, variant, out var resolved))
                        appValue = resolved;
                }
                catch (Exception)
                {
                    // See PlatformEntries: a lookup can throw while the
                    // editor's theme is being built.
                }

                if (appValue is null) continue;

                var platformType = platformValue?.GetType();
                var appType = appValue.GetType();

                // The theme binds a key to a property of a particular type.
                // Supplying a brush where the theme expects a colour throws
                // inside the binding, and the application does not start.
                // Supplying one brush where the theme expects another brush
                // is harmless, but it does change how the control is drawn.
                if (platformType != null && platformType != appType)
                {
                    var error = platformType == typeof(Color) || appType == typeof(Color);
                    var finding = new
                    {
                        key,
                        variant = variant.ToString(),
                        platformType = platformType.Name,
                        appType = appType.Name,
                    };

                    if (error) typeErrors.Add(finding);
                    else typeNotes.Add(finding);
                }

                if (HasHue(appValue))
                {
                    coloured.Add(new
                    {
                        key,
                        variant = variant.ToString(),
                        type = appType.Name,
                        value = Describe(appValue),
                    });
                }

                entries[key] = new
                {
                    type = appType.Name,
                    value = Describe(appValue),
                    hue = HasHue(appValue),
                };
            }

            result[variant.ToString()] = new
            {
                keys = count,
                entries,
            };
        }

        result["typeErrors"] = typeErrors;
        result["typeNotes"] = typeNotes;
        result["stillColoured"] = coloured;

        Console.WriteLine($"type errors (would crash): {typeErrors.Count}");
        foreach (var e in typeErrors) Console.WriteLine($"  {e}");
        Console.WriteLine($"type notes (brush kind changed): {typeNotes.Count}");
        foreach (var n in typeNotes) Console.WriteLine($"  {n}");
        Console.WriteLine($"keys still carrying a hue: {coloured.Count}");
        foreach (var c in coloured) Console.WriteLine($"  {c}");

        return result;
    }

    // ------------------------------------------------------------ helpers

    /// <summary>
    /// Every resource key the platform theme defines, resolved for one
    /// variant. The keys come from the theme's own resource dictionaries, so
    /// the list is complete rather than a guess; the values are resolved
    /// through the theme itself, so the variant in the dictionary is the one
    /// that applies.
    /// </summary>
    private static IEnumerable<(string Key, object? Value)> PlatformEntries(ThemeVariant variant)
    {
        var seen = new HashSet<string>();

        foreach (var key in PlatformKeys())
        {
            if (!seen.Add(key)) continue;
            object? value = null;
            try
            {
                value = Application.Current!.Styles.TryGetResource(key, variant, out var resolved)
                    ? resolved
                    : null;
            }
            catch (Exception ex)
            {
                // Looking a key up can fail: the editor's theme refers to a
                // resource the platform theme does not have, and building it
                // throws. That is a finding of its own, so it is recorded
                // rather than swallowed.
                Failures.Add($"{key}: {ex.GetType().Name}: {ex.Message}");
                value = null;
            }
            yield return (key, value);
        }
    }

    /// <summary>Every key the theme defines, in either variant.</summary>
    private static IEnumerable<string> PlatformKeys()
    {
        foreach (var dictionary in Dictionaries(Application.Current!.Styles))
        {
            foreach (var pair in dictionary)
            {
                if (pair.Key?.ToString() is { } key) yield return key;
            }
        }
    }

    /// <summary>
    /// The resource dictionaries reachable from a resource provider. Avalonia
    /// keeps them private, so they are found by reflection: the theme is a
    /// child style, and its dictionaries hang off that. A dictionary that is
    /// not there simply does not contribute.
    /// </summary>
    private static IEnumerable<ResourceDictionary> Dictionaries(object provider)
    {
        var found = new HashSet<ResourceDictionary>();
        var visited = new HashSet<object>();

        void Collect(ResourceDictionary dictionary)
        {
            if (found.Add(dictionary)) Walk(dictionary);
        }

        void Walk(object node)
        {
            if (node == null || !visited.Add(node)) return;

            var type = node.GetType();

            foreach (var property in type.GetProperties(BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Instance))
            {
                if (property.GetIndexParameters().Length > 0) continue;
                if (property.Name is "Parent" or "Owner") continue;
                object? value;
                try { value = property.GetValue(node); } catch { continue; }
                Inspect(value);
            }

            foreach (var field in type.GetFields(BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Instance))
            {
                object? value;
                try { value = field.GetValue(node); } catch { continue; }
                Inspect(value);
            }
        }

        void Inspect(object? value)
        {
            switch (value)
            {
                case ResourceDictionary dictionary:
                    Collect(dictionary);
                    break;
                case IStyle style:
                    Walk(style);
                    break;
                case IEnumerable<IStyle> styles:
                    foreach (var child in styles) Walk(child);
                    break;
                case IEnumerable<object> items:
                    foreach (var child in items) Walk(child);
                    break;
                case IDictionary map:
                    foreach (DictionaryEntry entry in map) Inspect(entry.Value);
                    break;
            }
        }

        Walk(provider);
        return found;
    }

    /// <summary>Whether a value would put a colour other than grey on screen.</summary>
    private static bool HasHue(object? value)
    {
        switch (value)
        {
            case Color color:
                return Spreads(color);
            case ISolidColorBrush brush:
                return Spreads(brush.Color);
            case ILinearGradientBrush gradient:
                return gradient.GradientStops.Any(stop => Spreads(stop.Color));
            default:
                return false;
        }
    }

    /// <summary>
    /// How far apart the channels of a colour are. A grey has all three the
    /// same; anything above a couple of levels is a colour a person can see.
    /// </summary>
    private static bool Spreads(Color color)
    {
        if (color.A == 0) return false;
        var max = Math.Max(color.R, Math.Max(color.G, color.B));
        var min = Math.Min(color.R, Math.Min(color.G, color.B));
        return max - min > 4;
    }

    private static string Describe(object? value) => value switch
    {
        null => "(null)",
        Color color => $"#{color.A:X2}{color.R:X2}{color.G:X2}{color.B:X2}",
        ISolidColorBrush brush => $"#{brush.Color.A:X2}{brush.Color.R:X2}{brush.Color.G:X2}{brush.Color.B:X2}",
        ILinearGradientBrush gradient => string.Join(
            " ",
            gradient.GradientStops.Select(stop =>
                $"#{stop.Color.A:X2}{stop.Color.R:X2}{stop.Color.G:X2}{stop.Color.B:X2}@{stop.Offset:0.########}")) +
            $" [{gradient.StartPoint}->{gradient.EndPoint}]",
        _ => value.ToString() ?? "",
    };
}
