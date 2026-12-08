# MDRead

A Markdown editor with a live preview, a file tree, an outline and search — one
codebase that builds a desktop application today and phone applications from the
same UI code.

![MDRead](docs/screenshot-light.png)

The outline on the left marks the section the cursor is in:

![MDRead outline](docs/screenshot-outline.png)

On a phone the same interface narrows to one column, the side panel turns into a
sheet, and dialogs turn into cards: see `docs/screenshot-phone.png`,
`docs/screenshot-phone-panel.png` and `docs/screenshot-phone-dialog.png`.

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

## Windows installer

The installer is built from a self-contained publish, so the person installing
needs no .NET runtime. It needs **Inno Setup 6** once, on the machine that
builds the package:

```bash
winget install --id JRSoftware.InnoSetup
python tools/build_installer.py            # publishes, then builds the installer
python tools/build_installer.py --skip-publish   # rebuild from artifacts/publish
```

The result is `artifacts/installer/MDRead-setup-<version>-win-x64.exe`, about
50 MB. The version is read from `Directory.Build.props`, so the assembly and the
installer always agree.

What the installer does:

- installs per user by default, so no elevation is asked for; the wizard still
  offers a machine-wide install
- creates a Start menu entry and an uninstall entry
- offers a desktop shortcut and `.md` / `.markdown` file association as
  **unchecked** tasks, because both take something away from whatever is
  already there
- ships in English and Simplified Chinese, chosen from the system language, with
  Chinese as the fallback
- on uninstall, asks before deleting settings; the default answer is no, so a
  silent uninstall cannot throw preferences away

`installer/MDRead.iss` requires every define and stops with an error without
them: a default would quietly override the command line, and the package would
then contain whatever the default pointed at.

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
  MDRead.Core.Tests/  59 tests over the parts that are easy to get wrong.
tools/pdf_probe.py    Reads an exported PDF back and checks its structure.
tools/png_probe.py    Reads pixels out of a screenshot without any image library.
tools/platform_palette.py  Keeps the platform theme's palette free of colour.
tools/platform_probe/ A development tool that audits that palette at runtime.
tools/string_keys.py  Checks that every UI string exists in both dictionaries.
tools/line_endings.py  Checks that the files still have the endings the
                      repository says they should have.
tools/deadcode_audit.py  Reports the members, resources and styles that
                      nothing in the repository refers to.
tools/make_icon.py    Draws the application icon and writes MDRead.ico / .png.
tools/build_installer.py  Publishes the desktop head and builds the installer.
installer/MDRead.iss  The Inno Setup script; ChineseSimplified.isl beside it is
                      Inno's own translation, kept in the repository so a build
                      does not depend on a download.
legacy/qt/            The previous Qt implementation, kept for reference.
```

The repository decides its own line endings, in `.gitattributes`: text is
stored with LF and checked out with LF, so a clone produces the same bytes on
Windows as on Linux, whatever `core.autocrlf` is set to on the machine that
cloned it. A Windows batch file is the one exception and is checked out with
CRLF, because `cmd.exe` misreads a label in a file whose lines end with LF
alone. Without that file the answer to "what ends a line here" lived in one
person's global git configuration, and two clones of the same commit could
differ.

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
  runs off the UI thread so typing never waits for it. The outline follows the
  caret: the section the cursor is in is marked in the list, so the reader does
  not have to count lines to find out where they are. The tree has three pages —
  files, outline and search — and the ribbon has one button for each of them,
  so the button that is lit is always the page that is on show. Reading the
  folder happens off the UI thread and waits for the typing to settle, so a
  filter over a large workspace does not freeze the window. A filter that
  matches nothing says so and offers to clear itself, rather than claiming the
  folder is empty.
- **Files** — multiple tabs, unsaved-change prompts, recent files, reload from
  disk, workspace memory. Encoding and line endings are preserved: a GB18030
  file with CRLF stays that way when it is saved, and an unsaved buffer can be
  told what encoding it will be written with. The numbers on the empty
  buffers belong to the buffers that are open, so saving one to a file hands its
  number back and the sequence has no holes in it.
- **Interface** — light and dark themes that switch at runtime, Simplified
  Chinese by default with English a switch away, ribbon with
  File/Home/Insert/View/Help, a status bar whose three buttons each open a menu
  (encoding, line ending, view mode), and a side panel you can drag wider.
- **A quiet shell.** The ribbon is one surface with no repeated words: a group
  caption only appears when a tab holds more than one group, so the File tab
  says "File" once instead of twice. The side panel shows one empty state, not
  three copies of it. The status bar speaks up only when there is something to
  say — the file name, and a marker when there are unsaved changes.
- **Small screens** — below 780 px the ribbon folds to its tab strip, the panes
  become one at a time, the status bar drops the counters that no longer fit, and
  the side panel becomes a sheet over the document instead of a column beside it.
- **Dialogs everywhere** — settings, export, insert, recent files, about and the
  unsaved-changes prompt are built as cards and then hosted: a modal window on a
  desktop, a centred card on a scrim over the document where the platform has one
  view instead of windows. The same dialog code runs on both.
- **Export** — self-contained HTML (styles embedded, opens offline) and a real
  PDF, laid out at A4 and rendered at 150 dpi. The exported page carries the
  same monochrome rule as the interface: its palette is the application's own
  greys, and a link in it is underlined ink rather than blue.
- **One colour, and it is none.** The interface is monochrome: there is no hue
  anywhere in it, only ink on paper. A selected row is a grey well with a dark
  bar down its side, a destructive action is bold ink in an outlined button, a
  link is underlined ink rather than blue, and even the window's close button
  turns grey instead of red. The platform's own controls are held to the same
  rule, so a checkbox in a dialog is the same black box as the one in the
  settings.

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
- **A dialog is a card, not a window.** The dialog modules build content and a
  footer and hand them to a host; the host decides whether that becomes a modal
  window or a centred card on the in-app layer. That one split is what makes the
  phone build possible — a phone has no second window to open.
- **The platform's palette is neutralised, not fought.** Avalonia's theme paints
  its controls from a palette of its own, and that palette is blue. Overriding
  the accent is not enough: the selection bar, the checkbox fill and the error
  colour are separate literals, and a control nobody thought about shows blue
  later. So the whole palette is replaced instead — every coloured key in the
  theme is mapped to one of the app's own grey tokens, and the file that does
  it is generated by `tools/platform_palette.py` so it can be regenerated when
  the platform theme changes.
- **A resource has to keep its type.** The theme binds a key to a property of
  a particular type, so a colour where it expects a brush stops the
  application from starting — which is exactly what happened in the dark theme
  once. The generated palette gives every key the type the platform gave it,
  and a probe checks that at runtime rather than trusting it.
- **Icons are drawn, not typed.** A character such as ⚙ or ☑ is handed to the
  colour emoji font, which paints it violet or purple however careful the
  palette is. The gear in the corner and the tick in a task list are therefore
  drawn as paths, which take their colour from the palette like everything
  else and look the same on every machine.

## Checking it without looking at it

The desktop head can render itself to a PNG and quit:

```bash
dotnet run --project src/MDRead.Desktop -- \
  --shot=out/window.png --theme=dark --width=1280 --height=820 docs/sample.md
```

`--panel` opens the side panel first, which is how the phone sheet is checked, and
`--no-panel` closes it without saving that as the preference — the collapsed
state is the one that cannot be seen otherwise, because it is the absence of a
column. Both switches override the window geometry the settings file holds: a run
that asked for a size is not maximised over it, so a narrow layout really is
narrow.
`--overlay` draws dialogs as cards inside the view instead of opening windows —
what a phone does — and `--dialog=<about|settings|export|recent|shortcuts|
language|unsaved>` opens one before the frame is taken. A dialog that really is a
window gets captured next to the main frame, with a `-dialog` suffix, because it
is not part of the window's visual tree:

```bash
dotnet run --project src/MDRead.Desktop -- --overlay --dialog=settings \
  --theme=light --width=430 --height=860 --shot=out/phone-dialog.png docs/sample.md
```

Add `--dialog-close=<ms>` to dismiss that dialog before the frame is taken: the
shot then has no card and no scrim, which is how the dismissal path gets checked
instead of assumed.

`--pdf=out/file.pdf` exports instead of taking a picture, and
`tools/pdf_probe.py` reads that file back — page count, cross-reference offsets,
and the first page out as a PNG — so a broken writer fails a command rather than
someone's eyes:

```bash
dotnet run --project src/MDRead.Desktop -- --pdf=out/sample.pdf docs/sample.md
python tools/pdf_probe.py out/sample.pdf out/page1.png 1
```

`tools/png_probe.py` answers the other half of the question. A screenshot shows
that a card is there; sampling a pixel says whether the scrim behind it is 40%
black, whether a border sits on the expected column, or whether a label was
painted over by the field next to it:

```bash
python tools/png_probe.py pixel out/phone-dialog.png 200 13 5 700
python tools/png_probe.py crop  out/phone-dialog.png out/zoom.png 20 425 400 60 3
```

The same script can be asked whether a frame still contains a colour at all.
The interface is monochrome, so a hue in a screenshot is a defect, and this is
the command that says so. It separates the two ways a colour gets in: a real
object painted in colour, and the rainbow fringe that sub-pixel antialiasing
leaves on every glyph. The second one is why the application renders its text
with plain antialiasing — it makes the screenshots the same on every machine,
and it keeps a hue out of a palette that has none:

```bash
python tools/png_probe.py chroma docs/screenshot-light.png 2 --strict
```

`tools/platform_palette.py` is the other half. It asks the running theme for
every colour it defines, works out which of them still carry a hue, and writes
`src/MDRead.App/Themes/Platform.axaml` with each one mapped to a token of the
app's own. In check mode it also fails if that file is out of date, if a single
coloured key survives, or if an override changed the type of a resource — the
last of which is the one that stops the application from starting:

```bash
python tools/platform_palette.py          # regenerate
python tools/platform_palette.py check    # fail if stale, coloured or mistyped
```

`tools/line_endings.py` is the same kind of gate for the bytes themselves. It
checks the working tree, or with `--index` what is about to be committed, and
fails if a file's line endings are not the ones `.gitattributes` promises:

```bash
python tools/line_endings.py           # fail if a file's endings drifted
python tools/line_endings.py --index   # check what is staged for commit
```

`tools/deadcode_audit.py` asks the same kind of question about code. It walks
the repository and reports the members, types, resource keys, string keys,
style classes and named controls that nothing refers to:

```bash
python tools/deadcode_audit.py
```

It reports rather than edits, because a finding is a question to answer by
reading the code: a member can be alive without being called by name, as the
target of a delegate or an interface implementation. Test methods and platform
entry points have no caller by design and are not reported.

These are how the screenshots in `docs/` were produced, and how layout
regressions get caught in a build script.

The rest of the shell can be reached the same way, so every band can be checked
without clicking: `--tab=file|home|insert|view|help` opens one ribbon tab,
`--panel-tab=files|outline|search` opens one page of the side panel,
`--workspace=<dir>` puts a folder in the file tree, `--filter=<text>` fills the
filter in it, `--lang=zh` starts in Chinese without writing that to the settings
file, and `--dirty` types one character into the buffer so the unsaved marker
can be photographed. Point `--dirty` at a scratch copy — it edits memory, never
the file it was given.

Two more put the cursor somewhere particular, which is how the outline can be
photographed following it: `--caret=22` puts the caret on a line, and
`--new=3` opens three empty buffers so the names on the tabs can be read.

The exports can be checked the same way, without opening a dialog: `--pdf=`
writes a PDF and `--html=` writes a standalone page, and both quit afterwards.
The page is the interesting one, because its palette is a second copy of the
interface's — a blue link in it would be the one place the rule slipped.

```bash
dotnet run --project src/MDRead.Desktop -- --tab=view --lang=zh \
  --shot=out/view-zh.png docs/sample.md

dotnet run --project src/MDRead.Desktop -- --panel-tab=outline --caret=22 \
  --shot=out/outline.png docs/sample.md

dotnet run --project src/MDRead.Desktop -- --html=out/page.html docs/sample.md
```

`tools/string_keys.py` covers the other half of the interface: a missing string
does not throw, it renders as the key itself, so a caption can read
"Grp.ViewMode" without anybody noticing. The script compares every key the code
and the views mention against both dictionaries:

```bash
python tools/string_keys.py
```

## Known gaps

- **No minimap or multi-cursor.** Both are real features, neither is needed for
  the editing loop the editor is built around.
- **iOS is unbuilt.** The head project is there, but it needs a Mac with Xcode;
  nothing on this machine can compile or run it, so it stays unverified rather
  than claimed.
- **A phone release still needs its own chrome.** The layout adapts and every
  dialog now works without a window, but the tab strip is sized for a mouse and
  the ribbon assumes a pointer: those want a thumb-sized toolbar before this is a
  phone application rather than a desktop one that fits.

## 中文说明

MDRead 是一个 Markdown 编辑器，支持实时预览、文件树、大纲和全文搜索。

这一版用 **Avalonia 12 / .NET 10** 重写：桌面端（Windows / macOS / Linux）与
移动端（Android / iOS）共用同一套界面代码，只换宿主工程。

- 构建桌面版：`dotnet build MDRead.slnx -c Release`，然后
  `dotnet run --project src/MDRead.Desktop`
- **界面默认是简体中文**，英文在「视图 → 语言」里随时切换，切换后未命名文档的
  名字会跟着变（编号不变）；导出的 HTML 会带上对应的 `lang` 属性
- 构建安卓版：`dotnet build src/MDRead.Android -c Release`，产物为已签名 APK
- iOS 需在 macOS 上用 Xcode 构建
- 运行测试：`dotnet test MDRead.slnx`
- 导出：HTML（样式内嵌，离线可看）与 PDF（A4，150 dpi）
- 窄窗口（<780 px）下功能区收成标签条，左右分栏变单栏，侧边栏改为浮层
- 功能区只在同一标签下有多个分组时才写分组标题，避免同一个词出现两次；
  侧边栏没有文件夹时只留一份空状态，状态栏在文档已保存时不显示多余文字
- 对话框（设置 / 导出 / 插入 / 最近文件 / 关于 / 未保存提示）在桌面端是独立窗口，
  在只有一个视图的手机端是盖在正文上的一张卡片，代码只有一份
- 界面是纯黑白：没有一处色相，选中项是灰底加左侧深色竖条，链接是带下划线的墨色，
  连窗口的关闭按钮也只是变灰而不变红。平台自带的控件同样受约束，平台调色板由
  `tools/platform_palette.py` 统一中性化后生成，用 `check` 可验证是否还有残留颜色
- 图标是画出来的路径而非字符：⚙、☑ 这类字符会交给彩色 emoji 字体渲染，颜色不受控
- 换行符由仓库自己定，不看机器的全局 git 配置：`.gitattributes` 规定文本一律以 LF
  存储、以 LF 检出（只有 `.bat` 例外，检出为 CRLF），所以同一个 commit 在 Windows
  和 Linux 上检出的字节完全一致。`tools/line_endings.py` 可检查工作区或暂存区
  是否有人把换行符改乱了
- `tools/deadcode_audit.py` 查死代码：扫出全仓库无人引用的公共成员、类型、
  资源键、字符串键、样式类和命名控件。它只报告不改——因为一条命中是个要靠
  读代码回答的问题（成员可能作为委托目标而活着）。测试方法和平台入口天然
  没有调用方，不计入
- Windows 安装包：`python tools/build_installer.py`（需先装一次 Inno Setup 6，
  `winget install --id JRSoftware.InnoSetup`）。它先做 win-x64 自包含发布，再
  调用 ISCC 编译 `installer/MDRead.iss`，产物在
  `artifacts/installer/MDRead-setup-<版本>-win-x64.exe`，约 50 MB，版本号取自
  `Directory.Build.props`。默认按当前用户安装，不需要提权；桌面快捷方式和
  `.md` 关联是**默认不勾选**的任务，因为这两样都会动到用户已有的设置；卸载时
  询问是否删除设置，默认选「否」，所以静默卸载不会悄悄丢掉偏好
- 应用图标由 `tools/make_icon.py` 计算生成（深色圆角底 + 白色 M，多尺寸 `.ico`），
  不依赖任何图片库，也没有任何色相

`legacy/qt/` 保留上一版 Qt 实现，仅供对照。
