# MDRead

A Markdown editor with a live preview, a file tree, an outline and search — one
codebase that builds a desktop application today and phone applications from the
same UI code.

![MDRead](docs/screenshot-light.png)

## Why this is a rewrite

The first version was Qt 6 / C++. It was a good editor, but it could not be built
without a hand-assembled toolchain (Qt WebEngine plus a vendored cmark-gfm), and
the editor and the preview were two different rendering engines.

This version is built on **Avalonia 12 / .NET 10**. One project produces:

| Target | How | Verified here |
| --- | --- | --- |
| Windows | `dotnet build src/MDRead.Desktop` | Yes — builds and runs, 0 warnings |
| macOS / Linux | same project, same command | Needs a Mac/Linux machine to run |
| Android | `dotnet build src/MDRead.Android` | Yes — signed APK produced |
| iOS | `src/MDRead.iOS`, build on macOS with Xcode | Head project included, not buildable on Windows |

The interface is written once. The platform heads only host it: a window on
desktop, a single view on phones.

## Build

Requirements: **.NET 10 SDK**. Nothing else for the desktop build.

```bash
dotnet build MDRead.slnx -c Release
dotnet run --project src/MDRead.Desktop
dotnet test MDRead.slnx
```

Android additionally needs the Android workload and SDK:

```bash
dotnet workload install android
dotnet build src/MDRead.Android -c Release
adb install src/MDRead.Android/bin/Release/net10.0-android/com.mdread.editor-Signed.apk
```

iOS (on macOS, with Xcode installed):

```bash
dotnet workload install ios
dotnet build src/MDRead.iOS -c Release
```

`MDRead.slnx` holds only projects that build with the bare SDK, so a fresh clone
compiles without installing workloads. `MDRead.Mobile.slnx` adds the phone heads.

## Project layout

```
src/
  MDRead.Core/      Documents, Markdown pipeline, outline, search, settings,
                    HTML and PDF writers. No UI dependency — unit tested directly.
  MDRead.App/       All XAML, views, controls, dialogs, themes, strings.
                    Shared verbatim by every platform head.
  MDRead.Desktop/   Windows/macOS/Linux window host.
  MDRead.Android/   Android activity host.
  MDRead.iOS/       iOS app delegate host.
tests/
  MDRead.Core.Tests/  40 tests over the parts that are easy to get wrong.
tools/pdf_probe.py    Reads an exported PDF back and checks its structure.
legacy/qt/            The previous Qt implementation, kept for reference.
```

## What works

- **Editor** — AvaloniaEdit with Markdown colouring: headings, emphasis, inline
  code, links, quotes and list markers. Line numbers, current-line highlight,
  word wrap, configurable tab width, list continuation on Enter.
- **Preview** — rendered from the Markdig tree into native Avalonia controls, not
  a browser. Headings, paragraphs, lists, task lists, code blocks, tables,
  blockquotes, rules, images and links all render; links open in the system
  browser, and a code block wider than the pane scrolls inside its own box.
- **Panels** — file tree with filtering, outline built from the parsed document,
  search in the current document or across the workspace with case, whole-word
  and regular-expression options. Search runs as you type, and a folder search
  runs off the UI thread so typing never waits for it.
- **Files** — multiple tabs, unsaved-change prompts, recent files, reload from
  disk, workspace memory. Encoding and line endings are preserved: a GB18030
  file with CRLF stays that way when it is saved.
- **Interface** — light and dark themes that switch at runtime, English and
  Simplified Chinese, ribbon with File/Home/Insert/View/Help, status bar with
  encoding and line-ending menus, a side panel you can drag wider.
- **Small screens** — below 780 px the ribbon folds to its tab strip, the panes
  become one at a time, and the side panel becomes a sheet over the document
  instead of a column beside it.
- **Export** — self-contained HTML (styles embedded, opens offline) and a real
  PDF, laid out at A4 and rendered at 150 dpi.

## How the pieces fit

- **Core knows nothing about Avalonia.** It depends on Markdig and nothing else,
  which is why its behaviour can be tested without a window.
- **The preview is native.** Shipping a web engine on Android and iOS is neither
  small nor cheap, and using one on desktop would have meant two rendering paths
  that drift apart.
- **The PDF is photographed, not typeset.** Each page is drawn by the same
  renderer that draws the preview and embedded as an image. A vector writer over
  the standard fonts would have been smaller, but it cannot draw Chinese text
  without shipping a font subsetter, and it would not match the preview.
- **Theme = tokens, language = dictionary.** Colours live in a resource
  dictionary with Light and Dark variants; strings live in two dictionaries
  swapped at runtime. Neither requires a restart.
- **Commands live in one place.** `IMainCommands` is implemented once by the
  shell, so the ribbon, the keyboard and the panels cannot disagree about what
  "Save" does.

## Checking it without looking at it

The desktop head can render itself to a PNG and quit:

```bash
dotnet run --project src/MDRead.Desktop -- \
  --shot=out/window.png --theme=dark --width=1280 --height=820 docs/sample.md
```

`--panel` opens the side panel first, which is how the phone sheet is checked.
`--pdf=out/file.pdf` exports instead of taking a picture, and
`tools/pdf_probe.py` reads that file back — page count, cross-reference offsets,
and the first page out as a PNG — so a broken writer fails a command rather than
someone's eyes:

```bash
dotnet run --project src/MDRead.Desktop -- --pdf=out/sample.pdf docs/sample.md
python tools/pdf_probe.py out/sample.pdf out/page1.png 1
```

These are how the screenshots in `docs/` were produced, and how layout
regressions get caught in a build script.

## Known gaps

- **No minimap or multi-cursor.** Both are real features, neither is needed for
  the editing loop the editor is built around.
- **Dialogs are windows.** On the phone heads the file, folder and save pickers
  work — they only need a top level — but every dialog (settings, export, about,
  the unsaved-changes prompt) needs a window and is therefore desktop-only. An
  in-app modal host is the next piece of work for a phone release.
- **A phone release also needs its own chrome.** The layout adapts, but the tab
  strip is sized for a mouse and the ribbon assumes a pointer.

## 中文说明

MDRead 是一个 Markdown 编辑器，支持实时预览、文件树、大纲和全文搜索。

这一版用 **Avalonia 12 / .NET 10** 重写：桌面端（Windows / macOS / Linux）与
移动端（Android / iOS）共用同一套界面代码，只换宿主工程。

- 构建桌面版：`dotnet build MDRead.slnx -c Release`，然后
  `dotnet run --project src/MDRead.Desktop`
- 构建安卓版：`dotnet build src/MDRead.Android -c Release`，产物为已签名 APK
- iOS 需在 macOS 上用 Xcode 构建
- 运行测试：`dotnet test MDRead.slnx`
- 导出：HTML（样式内嵌，离线可看）与 PDF（A4，150 dpi）
- 窄窗口（<780 px）下功能区收成标签条，左右分栏变单栏，侧边栏改为浮层

`legacy/qt/` 保留上一版 Qt 实现，仅供对照。
