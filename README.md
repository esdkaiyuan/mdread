# MDRead - Modern Markdown Editor

<div align="center">

![MDRead Logo](resources/icons/app_icon.png)

**A native desktop Markdown editor with an Office-style ribbon interface**

[![License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Qt Version](https://img.shields.io/badge/Qt-6.5%2B-green.svg)](https://www.qt.io/)
[![C++ Standard](https://img.shields.io/badge/C%2B%2B-17-orange.svg)](https://isocpp.org/)
[![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-lightgrey.svg)]()

[English](#english) | [中文](#中文)

</div>

---

## English

### Overview

**MDRead** is a native desktop Markdown editor built with Qt 6 and C++17. It pairs an Office-style ribbon with a Markdown editor, live HTML preview, project navigation and export tools. Markdown is parsed with `cmark-gfm` (CommonMark + GFM extensions: tables, strikethrough, autolinks, task lists).

### Key features

- **Editing** — multi-tab editor, syntax highlighting, line numbers, minimap, auto-completion, find & replace, global search across a folder.
- **Ribbon UI** — Home / Insert / View / Export / Tools tabs, quick access toolbar with recent files, three-per-column command groups, light/dark Office-style themes.
- **Live preview** — QWebEngineView rendering with synchronised scrolling, four preview themes (GitHub, Vue, Academic, Night), zoom and print.
- **Project navigation** — file tree, document outline (headings), status bar with cursor position, word count and encoding.
- **Export** — PDF, standalone HTML, PNG and DOCX; print with configurable page size, margins and table of contents.
- **Internationalisation** — English and Simplified Chinese, runtime language switching.
- **Customisation** — user-defined colour schemes with a live preview, persisted via `QSettings`.

### Runtime requirements

| Capability | Requirement |
|---|---|
| DOCX export | `pandoc` available on `PATH` |
| Math / Mermaid / code highlighting in preview | Internet access (KaTeX, Mermaid and highlight.js load from a CDN) |
| All other features | Fully offline |

### Building from source

CMake downloads `cmark-gfm` automatically on the first configure (`FetchContent`), so **vcpkg is not required**. `vcpkg.json` is provided only as an optional offline manifest.

Required Qt 6.5+ modules: `Core`, `Widgets`, `WebEngineWidgets`, `WebChannel`, `LinguistTools`, `PrintSupport`, `Concurrent`, `Svg`.

```bash
git clone https://github.com/esdkaiyuan/mdread.git
cd mdread

cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="<path-to-Qt>"
cmake --build build --config Release --parallel
```

Platform shortcuts: `build.bat` (Windows, MSVC), `build.sh` (Linux), `BUILD_GUIDE.md` (full instructions). Prebuilt CI artefacts currently cover Windows and macOS; Linux is buildable from source.

Optional unit tests:

```bash
cmake -B build -DBUILD_TESTS=ON -DCMAKE_PREFIX_PATH="<path-to-Qt>"
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

To create a distributable package, run `cpack -C Release` from the build directory (NSIS on Windows, DMG on macOS).

### Project structure

```
src/app/       Application entry point, main window, persisted settings
src/ui/        Ribbon, editor, preview, sidebars, dialogs, theme-aware icons
src/core/      Markdown parser & export, IO, search, i18n, theme engine
resources/     QSS themes, preview CSS, translations, SVG icon set
tools/         Generators for the icon set and the paired theme style sheets
tests/         Qt Test based unit tests (optional)
installer/     Platform packaging metadata
```

### Documentation

- [Architecture Plan](MDRead_Architecture_Plan.md) — technical design
- [Build Guide](BUILD_GUIDE.md) — detailed build and packaging instructions
- [User Manual](docs/user_manual.md) — getting started

### Acknowledgements

[Qt](https://www.qt.io/) · [cmark-gfm](https://github.com/github/cmark-gfm) · [KaTeX](https://katex.org/) · [Mermaid](https://mermaid-js.github.io/) · [highlight.js](https://highlightjs.org/)

MIT licensed — see [LICENSE](LICENSE). Author: **esdkaiyuan**.

---

## 中文

### 概述

**MDRead** 是基于 Qt 6 与 C++17 的原生桌面 Markdown 编辑器，采用 Office 风格功能区界面，集编辑、实时预览、文件导航与导出于一体。Markdown 由 `cmark-gfm` 解析，支持 CommonMark 与 GFM 扩展（表格、删除线、自动链接、任务列表）。

### 主要功能

- **编辑** — 多标签页、语法高亮、行号、缩略图、自动补全、查找替换、目录内全局搜索。
- **功能区界面** — 主页／插入／视图／导出／工具五个标签页、快速访问工具栏（含最近文件）、三行分列命令组、浅色／深色办公风格主题。
- **实时预览** — QWebEngineView 渲染、同步滚动、四套预览主题（GitHub、Vue、Academic、Night）、缩放与打印。
- **文件导航** — 文件树、标题大纲、状态栏（行列、字数、编码）。
- **导出** — PDF、独立 HTML、PNG、DOCX；支持页面尺寸、页边距与目录配置。
- **国际化** — 英文与简体中文，运行时切换语言。
- **个性化** — 自定义配色并实时预览，通过 `QSettings` 持久化。

### 运行依赖

| 功能 | 前置条件 |
|---|---|
| DOCX 导出 | `PATH` 中可找到 `pandoc` |
| 预览中的公式／Mermaid／代码高亮 | 需要联网（KaTeX、Mermaid、highlight.js 从 CDN 加载） |
| 其余功能 | 完全离线可用 |

### 从源码构建

CMake 首次配置时会通过 `FetchContent` 自动下载 `cmark-gfm`，**无需 vcpkg**；`vcpkg.json` 仅作为可选的离线依赖清单保留。

需要的 Qt 6.5+ 模块：`Core`、`Widgets`、`WebEngineWidgets`、`WebChannel`、`LinguistTools`、`PrintSupport`、`Concurrent`、`Svg`。

```bash
git clone https://github.com/esdkaiyuan/mdread.git
cd mdread

cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="<Qt 安装路径>"
cmake --build build --config Release --parallel
```

各平台快捷脚本：Windows 用 `build.bat`（MSVC）、Linux 用 `build.sh`，完整说明见 `BUILD_GUIDE.md`。CI 预编译产物目前覆盖 Windows 与 macOS，Linux 可从源码构建。

可选单元测试：

```bash
cmake -B build -DBUILD_TESTS=ON -DCMAKE_PREFIX_PATH="<Qt 安装路径>"
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

打包：在 build 目录执行 `cpack -C Release`（Windows 生成 NSIS 安装包，macOS 生成 DMG）。

### 项目结构

```
src/app/       入口、主窗口、配置持久化
src/ui/        功能区、编辑器、预览、侧栏、对话框、主题感知图标
src/core/      Markdown 解析与导出、IO、搜索、国际化、主题引擎
resources/     QSS 主题、预览 CSS、翻译文件、SVG 图标集
tools/         图标集与成对主题样式表的生成脚本
tests/         基于 Qt Test 的单元测试（可选）
installer/    各平台打包元数据
```

### 文档

- [架构计划](MDRead_Architecture_Plan.md) — 技术设计
- [构建指南](BUILD_GUIDE.md) — 详细构建与打包说明
- [使用手册](docs/user_manual.md) — 快速上手

### 致谢

[Qt](https://www.qt.io/) · [cmark-gfm](https://github.com/github/cmark-gfm) · [KaTeX](https://katex.org/) · [Mermaid](https://mermaid-js.github.io/) · [highlight.js](https://highlightjs.org/)

采用 MIT 许可证，详见 [LICENSE](LICENSE)。作者：**esdkaiyuan**。
