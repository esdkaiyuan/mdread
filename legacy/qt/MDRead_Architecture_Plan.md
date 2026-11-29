# MDRead - Markdown Editor Architecture Plan

## 1. Project Overview

**MDRead** is a high-performance, native PC desktop application for reading and editing Markdown files, built with **Qt 6 + C++17**. It features an Office-like ribbon toolbar UI, multi-tab editing, file tree navigation, live preview, export capabilities, and full Chinese/English internationalization support.

### 1.1 Design Goals

- **Performance**: Native C++ rendering, sub-100ms file open, smooth editing for 100K+ line documents
- **Office-like UI**: Ribbon toolbar with categorized tabs (Home, Insert, View, Export, Tools), familiar to Word/WPS users
- **Full Markdown**: CommonMark + GFM extensions, math (KaTeX/LaTeX), Mermaid diagrams, code highlighting
- **i18n Ready**: Chinese (简体中文) and English with extensible translation architecture
- **Cross-Platform**: Windows primary, macOS/Linux secondary via Qt's platform abstraction

### 1.2 Target Platforms

| Platform | Priority | Min Version       |
|----------|----------|-------------------|
| Windows  | Primary  | Windows 10 (1809) |
| macOS    | Secondary| macOS 12+         |
| Linux    | Secondary| Ubuntu 22.04+     |

---

## 2. Technology Stack

| Layer           | Technology                | Purpose                                  |
|-----------------|---------------------------|------------------------------------------|
| Language        | C++17                     | Core application logic                   |
| UI Framework    | Qt 6.5+ (Widgets + QML)   | Native cross-platform UI                 |
| Build System    | CMake 3.22+               | Cross-platform build configuration       |
| Markdown Parser | cmark-gfm                 | CommonMark + GFM compliant parsing       |
| Syntax Highlight| KSyntaxHighlighting (KDE) | Editor code block highlighting           |
| Math Rendering  | KaTeX (via QWebEngine)    | LaTeX math formula rendering             |
| Diagram Render  | Mermaid.js (via QWebEngine)| Flowcharts, sequence diagrams, etc.      |
| HTML Preview    | QWebEngineView            | Live rendered Markdown preview           |
| Export          | wkhtmltopdf / QPrinter    | PDF export; Pandoc (optional) for DOCX   |
| i18n            | Qt Linguist (TS/QM)       | Translation management                   |
| Package Manager | vcpkg or Conan            | C++ dependency management                |
| Testing         | Google Test + Qt Test      | Unit and integration testing             |
| Installer       | NSIS (Win), DMG (Mac)     | Distribution packaging                   |

---

## 3. Project Directory Structure

```
MDRead/
├── CMakeLists.txt                  # Root CMake configuration
├── README.md
├── LICENSE
├── vcpkg.json                      # Dependency manifest
│
├── src/
│   ├── main.cpp                    # Application entry point
│   ├── app/
│   │   ├── Application.h/cpp       # QApplication subclass, global init
│   │   ├── MainWindow.h/cpp        # Main window with ribbon + central widget
│   │   └── AppConfig.h/cpp         # Settings manager (QSettings wrapper)
│   │
│   ├── ui/
│   │   ├── ribbon/
│   │   │   ├── RibbonBar.h/cpp           # Custom ribbon bar container
│   │   │   ├── RibbonTab.h/cpp           # Individual ribbon tab page
│   │   │   ├── RibbonGroup.h/cpp         # Button group within a tab
│   │   │   ├── RibbonButton.h/cpp        # Ribbon-style tool button
│   │   │   └── QuickAccessToolbar.h/cpp  # QAT above ribbon
│   │   │
│   │   ├── editor/
│   │   │   ├── MarkdownEditor.h/cpp      # Core text editor (QPlainTextEdit subclass)
│   │   │   ├── EditorTabWidget.h/cpp     # Multi-tab container
│   │   │   ├── SyntaxHighlighter.h/cpp   # Markdown syntax highlighter
│   │   │   ├── LineNumberArea.h/cpp      # Line number gutter widget
│   │   │   ├── MiniMap.h/cpp             # Code minimap sidebar
│   │   │   └── AutoCompleter.h/cpp       # Markdown auto-completion
│   │   │
│   │   ├── preview/
│   │   │   ├── PreviewPanel.h/cpp        # QWebEngineView-based preview
│   │   │   ├── PreviewTheme.h/cpp        # CSS theme manager for preview
│   │   │   └── SyncScroll.h/cpp          # Editor-preview scroll sync
│   │   │
│   │   ├── sidebar/
│   │   │   ├── FileTreeView.h/cpp        # Project file browser (QTreeView)
│   │   │   ├── FileSystemModel.h/cpp     # Custom QFileSystemModel
│   │   │   ├── OutlineView.h/cpp         # Document outline (TOC panel)
│   │   │   └── SearchPanel.h/cpp         # Find/Replace + file search
│   │   │
│   │   ├── statusbar/
│   │   │   └── StatusBar.h/cpp           # Word count, encoding, line info
│   │   │
│   │   └── dialogs/
│   │       ├── SettingsDialog.h/cpp      # Preferences dialog
│   │       ├── LanguageDialog.h/cpp      # Language selection dialog
│   │       ├── ExportDialog.h/cpp        # Export options dialog
│   │       ├── TableDialog.h/cpp         # Table insert/edit dialog
│   │       ├── ImageDialog.h/cpp         # Image insert dialog
│   │       └── AboutDialog.h/cpp         # About MDRead dialog
│   │
│   ├── core/
│   │   ├── markdown/
│   │   │   ├── MarkdownParser.h/cpp      # cmark-gfm wrapper
│   │   │   ├── MarkdownDocument.h/cpp    # Document model
│   │   │   ├── MarkdownExtensions.h/cpp  # Custom extensions (math, diagram)
│   │   │   └── ExportEngine.h/cpp        # PDF/HTML/DOCX export
│   │   │
│   │   ├── io/
│   │   │   ├── FileManager.h/cpp         # File open/save/watch
│   │   │   ├── RecentFiles.h/cpp         # Recent files list
│   │   │   └── EncodingDetector.h/cpp    # UTF-8/GBK/etc detection
│   │   │
│   │   ├── i18n/
│   │   │   ├── TranslationManager.h/cpp  # Language switching engine
│   │   │   └── LocaleHelper.h/cpp        # Locale utilities
│   │   │
│   │   └── theme/
│   │       ├── ThemeManager.h/cpp        # App-wide theme engine
│   │       └── StyleSheetLoader.h/cpp    # QSS stylesheet loader
│   │
│   └── utils/
│       ├── Logger.h/cpp                  # Logging utility
│       ├── Clipboard.h/cpp              # Enhanced clipboard handling
│       └── Performance.h/cpp            # Profiling/benchmark tools
│
├── resources/
│   ├── icons/                      # SVG/PNG icons for ribbon and UI
│   ├── themes/
│   │   ├── light.qss               # Light theme stylesheet
│   │   ├── dark.qss                # Dark theme stylesheet
│   │   └── preview/
│   │       ├── github.css           # GitHub-style preview theme
│   │       └── vue.css              # Vue docs-style preview theme
│   │
│   ├── translations/
│   │   ├── mdread_zh_CN.ts          # Chinese translation source
│   │   ├── mdread_en_US.ts          # English translation source
│   │   ├── mdread_zh_CN.qm          # Compiled Chinese
│   │   └── mdread_en_US.qm          # Compiled English
│   │
│   ├── templates/
│   │   ├── preview.html             # HTML preview template
│   │   └── export.html              # Export HTML template
│   │
│   └── resources.qrc               # Qt resource collection file
│
├── third_party/
│   ├── cmark-gfm/                  # Markdown parser
│   └── katex/                      # Math rendering assets
│
├── tests/
│   ├── CMakeLists.txt
│   ├── test_parser.cpp
│   ├── test_editor.cpp
│   ├── test_export.cpp
│   └── test_i18n.cpp
│
├── installer/
│   ├── windows/
│   │   ├── installer.nsi           # NSIS installer script
│   │   └── MDRead.ico              # App icon
│   ├── macos/
│   │   └── Info.plist
│   └── linux/
│       └── mdread.desktop
│
└── docs/
    ├── ARCHITECTURE.md             # This document
    ├── CONTRIBUTING.md
    └── USER_GUIDE.md
```

---

## 4. UI Layout Design

### 4.1 Main Window Layout (Office-like)

```
┌──────────────────────────────────────────────────────────────────┐
│  [Icon] MDRead                              [─] [□] [×]         │  ← Title Bar
├──────────────────────────────────────────────────────────────────┤
│  [Save][Undo][Redo]    Quick Access Toolbar                     │  ← QAT
├──────────────────────────────────────────────────────────────────┤
│  ┌─Home─┐ ┌Insert┐ ┌─View─┐ ┌Export┐ ┌Tools┐                   │  ← Ribbon Tabs
│  ┌──────────────────────────────────────────────────────────────┐│
│  │ [B][I][U][S] │ [H1][H2][H3] │ [•][1.][✓] │ [⟵][⟶] │ [🔍] ││  ← Ribbon Content
│  │  Formatting  │   Headings    │   Lists    │  Nav   │ Search ││
│  └──────────────────────────────────────────────────────────────┘│
├───────────┬──────────────────────────────────┬──────────────────┤
│           │ ┌─file1.md─┐ ┌─file2.md─┐       │                  │
│  File     │ │                                │   Outline        │  ← Tab Bar
│  Tree     │ │  # Hello World                 │                  │
│           │ │                                │   ├─ Heading 1   │
│  ├─ docs/ │ │  This is a **bold** statement  │   ├─ Heading 2   │
│  │ ├─a.md │ │                                │   │  ├─ Sub 2.1  │
│  │ └─b.md │ │  ```python                     │   │  └─ Sub 2.2  │
│  ├─ src/  │ │  def hello():                  │   └─ Heading 3   │
│  └─ img/  │ │      print("hi")              │                  │
│           │ │  ```                            │                  │
│           │ │                                │                  │
│           │ │       EDITOR  |  PREVIEW        │                  │
│           │ │    (Split or Toggle Mode)       │                  │
│           │ │                                │                  │
├───────────┴──────────────────────────────────┴──────────────────┤
│  Ln 12, Col 34  │ UTF-8 │ 256 words │ Markdown │ 简体中文 ▾    │  ← Status Bar
└──────────────────────────────────────────────────────────────────┘
```

### 4.2 Ribbon Tab Details

#### Home Tab
| Group       | Controls                                                    |
|-------------|-------------------------------------------------------------|
| Clipboard   | Cut, Copy, Paste, Paste Special                            |
| Font        | Bold, Italic, Underline, Strikethrough, Code, Color        |
| Heading     | H1, H2, H3, H4, H5, H6 dropdown                           |
| Paragraph   | Bullet list, Numbered list, Task list, Blockquote, HR      |
| Editing     | Find, Replace, Select All                                   |

#### Insert Tab
| Group       | Controls                                                    |
|-------------|-------------------------------------------------------------|
| Elements    | Link, Image, Table, Horizontal Rule                        |
| Code        | Code block (with language selector), Inline code            |
| Advanced    | Math block (LaTeX), Mermaid diagram, Footnote, TOC marker  |
| Media       | Insert image from file, Insert from clipboard               |

#### View Tab
| Group       | Controls                                                    |
|-------------|-------------------------------------------------------------|
| Layout      | Editor Only, Preview Only, Split View (H/V)                |
| Panels      | Toggle File Tree, Toggle Outline, Toggle Minimap           |
| Zoom        | Zoom In, Zoom Out, Reset Zoom                              |
| Theme       | Light / Dark / System theme dropdown                       |

#### Export Tab
| Group       | Controls                                                    |
|-------------|-------------------------------------------------------------|
| Export As   | PDF, HTML, DOCX (via Pandoc), PNG (screenshot)              |
| Print       | Print, Print Preview                                        |
| Settings    | Page size, Margins, Header/Footer, Preview theme for export |

#### Tools Tab
| Group       | Controls                                                    |
|-------------|-------------------------------------------------------------|
| Language    | Language selector (中文/English)                             |
| Settings    | Preferences, Keyboard shortcuts                             |
| Document    | Word Count details, Reading time estimate                   |
| Help        | User guide, About, Check for updates                        |

### 4.3 View Modes

1. **Editor Only**: Full-width Markdown source editing
2. **Preview Only**: Full-width rendered HTML view (read mode)
3. **Split Horizontal**: Editor left, Preview right (default)
4. **Split Vertical**: Editor top, Preview bottom
5. **WYSIWYG** (Future): Inline rendering like Typora

---

## 5. Core Architecture

### 5.1 Module Dependency Diagram

```
┌─────────────────────────────────────────────────┐
│                    MainWindow                    │
│          (orchestrates all modules)              │
├──────────┬──────────┬──────────┬────────────────┤
│ RibbonBar│ EditorTab│ Preview  │ Sidebar        │
│          │ Widget   │ Panel    │ (Tree+Outline) │
├──────────┴────┬─────┴──────┬───┴────────────────┤
│               │            │                     │
│         MarkdownEditor    SyncScroll             │
│               │                                  │
├───────────────┴──────────────────────────────────┤
│              Core Services Layer                 │
├──────────┬───────────┬───────────┬───────────────┤
│ Markdown │ File      │ i18n      │ Theme         │
│ Parser   │ Manager   │ Manager   │ Manager       │
├──────────┴───────────┴───────────┴───────────────┤
│              Qt 6 Framework                      │
│    (Widgets, WebEngine, Core, Linguist)          │
└─────────────────────────────────────────────────┘
```

### 5.2 Key Design Patterns

| Pattern           | Where Used                    | Why                                          |
|-------------------|-------------------------------|----------------------------------------------|
| MVC/MVP           | Editor, Preview, File Tree    | Separate data model from UI presentation     |
| Singleton         | AppConfig, ThemeManager       | Global state that needs single instance       |
| Observer/Signal   | Qt Signal-Slot throughout     | Loose coupling between components            |
| Strategy          | ExportEngine                  | Swap export formats (PDF, HTML, DOCX)         |
| Command           | Undo/Redo system              | Encapsulate edit operations for history       |
| Factory           | Theme creation, Dialog creation| Centralized object creation                  |

### 5.3 Threading Model

```
Main Thread (UI)
├── All Qt Widget rendering
├── Editor text input handling
├── Ribbon and toolbar interactions
└── Signal-slot dispatching

Worker Thread Pool (QThreadPool)
├── Markdown parsing (large documents)
├── File I/O operations
├── Export generation (PDF, DOCX)
├── Search across files
└── Syntax highlighting (heavy files)

WebEngine Process (separate)
└── Preview HTML rendering (Chromium)
```

- **Rule**: Never block the main thread for >16ms (60fps target)
- **Strategy**: Use `QFuture` / `QtConcurrent` for heavy parsing, `QFileSystemWatcher` for file monitoring

---

## 6. Markdown Engine Design

### 6.1 Parsing Pipeline

```
Raw Markdown Text
       │
       ▼
┌─────────────────┐
│   cmark-gfm     │  ← CommonMark + GFM (tables, autolinks, task lists, strikethrough)
│   Parser         │
└────────┬────────┘
         │  AST (Abstract Syntax Tree)
         ▼
┌─────────────────┐
│   Extension      │  ← Custom AST visitors for:
│   Processor      │     - Math blocks ($..$ / $$..$$) → KaTeX HTML
│                  │     - Mermaid blocks (```mermaid) → SVG
│                  │     - Footnotes, Abbreviations
└────────┬────────┘
         │  Extended AST
         ▼
┌─────────────────┐
│   HTML           │  ← Convert AST → HTML with:
│   Renderer       │     - Syntax highlighted code blocks
│                  │     - Responsive image tags
│                  │     - Anchor IDs for headings (TOC)
└────────┬────────┘
         │  HTML String
         ▼
┌─────────────────┐
│   Preview Panel  │  ← Inject into QWebEngineView with CSS theme
│   (QWebEngine)   │     + scroll synchronization
└─────────────────┘
```

### 6.2 Supported Markdown Features

| Category         | Features                                                       |
|------------------|----------------------------------------------------------------|
| **Basic**        | Headings, Bold, Italic, Strikethrough, Links, Images           |
| **Code**         | Inline code, Fenced code blocks with 150+ language highlights  |
| **Lists**        | Bullet, Numbered, Task lists (checkboxes)                      |
| **Tables**       | GFM tables with alignment, column resize in WYSIWYG           |
| **Blocks**       | Blockquotes, Horizontal rules, HTML blocks                    |
| **Math**         | Inline `$...$`, Display `$$...$$` via KaTeX                   |
| **Diagrams**     | Mermaid (flowchart, sequence, gantt, pie, etc.)                |
| **Extras**       | Footnotes, Abbreviations, Emoji shortcodes, TOC `[TOC]`       |
| **Front Matter** | YAML front matter parsing and display                          |

### 6.3 Performance Optimizations

- **Incremental Parsing**: Only re-parse changed portions of the document using AST diffing
- **Debounced Preview**: 150ms debounce on keystroke → preview update
- **Virtual Scrolling**: For 10K+ line files, render only visible editor lines
- **Cached HTML**: Cache rendered HTML fragments, invalidate on edit
- **Lazy Math/Diagram**: Render math and diagrams only when they scroll into view

---

## 7. Internationalization (i18n) System

### 7.1 Architecture

```
┌──────────────────────────────────────┐
│         TranslationManager           │
│  ┌────────────────────────────────┐  │
│  │   QTranslator (app strings)   │  │
│  │   QTranslator (qt strings)    │  │
│  │   Current Locale (QLocale)    │  │
│  └────────────────────────────────┘  │
│                                      │
│  + switchLanguage(locale)            │
│  + availableLanguages() → list       │
│  + currentLanguage() → string        │
│  + signal: languageChanged()         │
└──────────────────────────────────────┘
```

### 7.2 Translation Workflow

```
Source Code                    Qt Linguist              Runtime
───────────                    ───────────              ───────
tr("Bold")          →   .ts file (XML)      →    .qm file (binary)
tr("保存文件",          lupdate extracts        lrelease compiles
   "Save File")        translatable strings    for fast loading
QT_TR_NOOP("...")
```

### 7.3 Language Switching Flow

1. User clicks language selector (StatusBar or Tools → Language)
2. `TranslationManager::switchLanguage("zh_CN")` called
3. Remove current `QTranslator`, load new `.qm` file
4. Emit `languageChanged()` signal
5. All widgets call `retranslateUi()` to refresh labels
6. Save preference to `QSettings` for next launch
7. **No restart required** — hot-swap via `changeEvent(QEvent::LanguageChange)`

### 7.4 String Convention

```cpp
// All user-visible strings wrapped in tr()
menuFile->setTitle(tr("File"));           // "文件" in Chinese
actionSave->setText(tr("Save"));          // "保存" in Chinese
statusBar->showMessage(tr("Ready"));      // "就绪" in Chinese

// Plural forms
tr("%n word(s)", "", wordCount);          // "1 word" / "256 words"

// Context disambiguation
tr("Open", "FileMenu");                  // File → Open
tr("Open", "RecentFiles");               // Open recent file
```

### 7.5 Adding a New Language

1. Add locale to `CMakeLists.txt`:
   ```cmake
   set(TS_FILES translations/mdread_ja_JP.ts)
   ```
2. Run `lupdate` to generate `.ts` file
3. Translate in Qt Linguist
4. Run `lrelease` to compile `.qm`
5. Add entry to `TranslationManager::availableLanguages()`

---

## 8. Theme System

### 8.1 App Themes (QSS)

```cpp
// ThemeManager manages application-wide stylesheets
enum class AppTheme { Light, Dark, System };

// Example: dark.qss
QMainWindow {
    background-color: #1e1e1e;
    color: #d4d4d4;
}
RibbonBar {
    background-color: #2d2d2d;
    border-bottom: 1px solid #404040;
}
MarkdownEditor {
    background-color: #1e1e1e;
    color: #d4d4d4;
    selection-background-color: #264f78;
    font-family: "Cascadia Code", "Consolas", monospace;
}
```

### 8.2 Preview Themes (CSS)

Separate CSS for the rendered Markdown HTML preview:
- **GitHub**: Clean, familiar GitHub README style
- **Vue Docs**: Vue documentation inspired
- **Academic**: Serif fonts, print-optimized
- **Night Owl**: Dark preview for dark mode users
- **Custom**: User can load their own CSS file

---

## 9. Export Engine

### 9.1 Export Pipeline

```
MarkdownDocument
       │
       ├──→ HTML Export: Parser → HTML → Write .html file
       │
       ├──→ PDF Export:  Parser → HTML → QWebEnginePage::printToPdf()
       │                          (or wkhtmltopdf for headless)
       │
       ├──→ DOCX Export: Parser → HTML → Pandoc CLI → .docx
       │                          (Pandoc as optional dependency)
       │
       └──→ PNG Export:  Parser → HTML → QWebEnginePage::grab() → QPixmap → .png
```

### 9.2 Export Options

| Option        | PDF | HTML | DOCX | PNG |
|---------------|-----|------|------|-----|
| Page Size     | ✓   |      | ✓    |     |
| Margins       | ✓   |      | ✓    |     |
| Theme CSS     | ✓   | ✓    |      | ✓   |
| TOC include   | ✓   | ✓    | ✓    |     |
| Header/Footer | ✓   |      | ✓    |     |
| Code Theme    | ✓   | ✓    | ✓    | ✓   |
| Math render   | ✓   | ✓    | ✓    | ✓   |
| Resolution    |     |      |      | ✓   |

---

## 10. Key Class Interfaces

### 10.1 MainWindow

```cpp
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void changeEvent(QEvent* event) override;  // i18n hot-swap
    void closeEvent(QCloseEvent* event) override;

private:
    void setupRibbon();
    void setupEditor();
    void setupSidebar();
    void setupStatusBar();
    void retranslateUi();
    void connectSignals();

    RibbonBar*        m_ribbon;
    EditorTabWidget*  m_editorTabs;
    PreviewPanel*     m_preview;
    FileTreeView*     m_fileTree;
    OutlineView*      m_outline;
    StatusBar*        m_statusBar;
};
```

### 10.2 MarkdownEditor

```cpp
class MarkdownEditor : public QPlainTextEdit {
    Q_OBJECT
public:
    explicit MarkdownEditor(QWidget* parent = nullptr);

    QString filePath() const;
    bool isModified() const;
    bool openFile(const QString& path);
    bool saveFile(const QString& path = {});

    // Editing operations
    void insertFormatting(const QString& prefix, const QString& suffix);
    void insertHeading(int level);
    void insertTable(int rows, int cols);
    void insertLink(const QString& url, const QString& text);
    void insertImage(const QString& path, const QString& alt);
    void toggleTaskList();

signals:
    void contentChanged(const QString& markdown);
    void cursorPositionInfo(int line, int col);
    void wordCountChanged(int count);

private:
    SyntaxHighlighter* m_highlighter;
    LineNumberArea*    m_lineNumbers;
    AutoCompleter*     m_completer;
    QString            m_filePath;
};
```

### 10.3 MarkdownParser

```cpp
class MarkdownParser : public QObject {
    Q_OBJECT
public:
    struct ParseResult {
        QString html;
        QVector<HeadingInfo> headings;  // For outline
        QVector<ImageInfo> images;       // For image management
        int wordCount;
        int charCount;
    };

    // Synchronous (for small docs)
    ParseResult parse(const QString& markdown);

    // Asynchronous (for large docs)
    QFuture<ParseResult> parseAsync(const QString& markdown);

    // Incremental (for live editing)
    ParseResult parseIncremental(const QString& markdown,
                                  int changeStart,
                                  int changeEnd);

    void setExtensions(MarkdownExtensions flags);

private:
    cmark_parser* m_parser;
    MarkdownExtensions m_extensions;
};
```

### 10.4 TranslationManager

```cpp
class TranslationManager : public QObject {
    Q_OBJECT
public:
    static TranslationManager& instance();

    struct LanguageInfo {
        QString locale;     // "zh_CN", "en_US"
        QString nativeName; // "简体中文", "English"
        QString englishName;// "Chinese (Simplified)", "English"
        QString flag;       // "🇨🇳", "🇺🇸" or icon path
    };

    QVector<LanguageInfo> availableLanguages() const;
    QString currentLocale() const;
    void switchLanguage(const QString& locale);

signals:
    void languageChanged(const QString& newLocale);

private:
    QTranslator m_appTranslator;
    QTranslator m_qtTranslator;
    QString m_currentLocale;
};
```

---

## 11. Build System (CMake)

### 11.1 Root CMakeLists.txt Structure

```cmake
cmake_minimum_required(VERSION 3.22)
project(MDRead VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Find Qt 6
find_package(Qt6 REQUIRED COMPONENTS
    Core Widgets WebEngineWidgets
    LinguistTools PrintSupport Concurrent
)

# Find third-party
find_package(cmark-gfm REQUIRED)    # via vcpkg
find_package(GTest REQUIRED)         # via vcpkg

# Translation files
set(TS_FILES
    resources/translations/mdread_zh_CN.ts
    resources/translations/mdread_en_US.ts
)
qt_add_translation(QM_FILES ${TS_FILES})

# Source files
add_subdirectory(src)

# Tests
enable_testing()
add_subdirectory(tests)

# Install rules
install(TARGETS MDRead RUNTIME DESTINATION bin)
install(FILES ${QM_FILES} DESTINATION translations)
```

### 11.2 Dependencies (vcpkg.json)

```json
{
    "name": "mdread",
    "version": "1.0.0",
    "dependencies": [
        "cmark-gfm",
        "gtest",
        "spdlog"
    ]
}
```

---

## 12. Keyboard Shortcuts

| Action                | Windows/Linux    | macOS          |
|-----------------------|------------------|----------------|
| New File              | Ctrl+N           | Cmd+N          |
| Open File             | Ctrl+O           | Cmd+O          |
| Save                  | Ctrl+S           | Cmd+S          |
| Save As               | Ctrl+Shift+S     | Cmd+Shift+S    |
| Close Tab             | Ctrl+W           | Cmd+W          |
| Undo                  | Ctrl+Z           | Cmd+Z          |
| Redo                  | Ctrl+Y           | Cmd+Shift+Z    |
| Bold                  | Ctrl+B           | Cmd+B          |
| Italic                | Ctrl+I           | Cmd+I          |
| Code                  | Ctrl+`           | Cmd+`          |
| Heading 1-6           | Ctrl+1..6        | Cmd+1..6       |
| Insert Link           | Ctrl+K           | Cmd+K          |
| Insert Image          | Ctrl+Shift+I     | Cmd+Shift+I    |
| Toggle Preview        | Ctrl+Shift+P     | Cmd+Shift+P    |
| Toggle Sidebar        | Ctrl+Shift+E     | Cmd+Shift+E    |
| Find                  | Ctrl+F           | Cmd+F          |
| Replace               | Ctrl+H           | Cmd+H          |
| Export PDF             | Ctrl+Shift+X     | Cmd+Shift+X    |
| Zoom In               | Ctrl+=           | Cmd+=          |
| Zoom Out              | Ctrl+-           | Cmd+-          |
| Switch Language        | Ctrl+Shift+L     | Cmd+Shift+L    |
| Full Screen            | F11              | Ctrl+Cmd+F     |

---

## 13. Performance Targets

| Metric                         | Target          |
|--------------------------------|-----------------|
| Application startup            | < 2 seconds     |
| Open 1MB Markdown file         | < 100ms         |
| Keystroke → editor update      | < 16ms (60fps)  |
| Keystroke → preview update     | < 200ms         |
| Export 100-page PDF            | < 5 seconds     |
| Memory (idle, one tab)         | < 80 MB         |
| Memory (10 tabs, 1MB each)    | < 300 MB        |
| Language switch                | < 100ms         |
| Installer size (Windows)       | < 60 MB         |

---

## 14. Development Roadmap

> Synced with the codebase on 2026-11-28. `[x]` = implemented, `[ ]` = still planned.
> Dependencies are fetched by CMake `FetchContent`; `vcpkg.json` is an optional offline manifest only.

### Phase 1: Foundation (Weeks 1–3)
- [x] Project scaffolding: CMake, FetchContent dependency, directory structure
- [x] MainWindow with basic ribbon bar (Home tab)
- [x] MarkdownEditor with syntax highlighting
- [x] File open/save with encoding detection
- [x] Basic Markdown parsing (cmark-gfm) and HTML preview
- [x] Split view with scroll sync

### Phase 2: Full UI (Weeks 4–6)
- [x] Complete ribbon (all 5 tabs with all controls)
- [x] File tree sidebar with project folder support
- [x] Document outline panel (TOC)
- [x] Multi-tab editing with tab management
- [x] Status bar (line/col, word count, encoding)
- [x] Find and Replace functionality

### Phase 3: Advanced Markdown (Weeks 7–8)
- [x] Math rendering (KaTeX via CDN)
- [x] Mermaid diagram support (via CDN)
- [ ] Footnotes and abbreviations
- [ ] YAML front matter parsing
- [ ] Emoji shortcode replacement
- [x] Table insertion dialog
- [ ] Offline bundling of the CDN renderers

### Phase 4: i18n & Themes (Weeks 9–10)
- [x] TranslationManager with hot-swap
- [x] Chinese (zh_CN) translation
- [x] Language selector in UI (StatusBar + Dialog)
- [x] Light/Dark theme with QSS (paired, token-generated)
- [x] Preview themes (GitHub, Vue, Academic, Night)
- [x] Settings dialog with persistence
- [x] Theme-aware vector icon set

### Phase 5: Export & Polish (Weeks 11–12)
- [x] PDF export via QWebEngine
- [x] HTML export (standalone with embedded CSS)
- [x] DOCX export (Pandoc integration)
- [x] PNG export and print
- [x] Keyboard shortcuts completion
- [ ] Performance optimization pass

### Phase 6: Distribution (Weeks 13–14)
- [x] Windows installer (CPack NSIS + application icon)
- [x] macOS DMG bundle
- [ ] Linux AppImage / .deb
- [ ] Auto-update check mechanism
- [x] User documentation (`docs/user_manual.md`)
- [ ] Comprehensive test suite (Qt Test harness added; coverage still partial)
- [ ] Linux CI job

---

## 15. Risk Analysis & Mitigations

| Risk                                    | Impact | Mitigation                                           |
|-----------------------------------------|--------|------------------------------------------------------|
| QWebEngine bundle size (~40MB)          | Medium | Use for preview only; consider markdown-it in future |
| cmark-gfm lacks math/diagram natively  | Low    | Custom AST extension processor handles this          |
| Ribbon UI complexity in Qt              | Medium | Use SARibbon or build custom lightweight ribbon      |
| Cross-platform font rendering issues    | Low    | Bundle fallback fonts; use font-family stacks        |
| Pandoc as external dependency for DOCX  | Medium | Make optional; provide download prompt to user       |
| Large file editing performance          | High   | Incremental parsing + virtual scrolling mandatory    |

---

## 16. Recommended Libraries

> Implementation note (2026-11-28): the build currently links only Qt 6 modules and
> `cmark-gfm`. `KSyntaxHighlighting` was replaced by a built-in `QSyntaxHighlighter`,
> `spdlog` by `utils/Logger`, `SARibbon` by a lightweight in-house ribbon, and the
> preview renderers (KaTeX / Mermaid / highlight.js) are loaded from a CDN at runtime.
> The remaining entries below are candidates for future work, not active dependencies.

| Library            | Purpose                              | License  |
|--------------------|--------------------------------------|----------|
| **SARibbon**       | Qt Ribbon UI framework               | MIT      |
| **cmark-gfm**     | Markdown parser (GitHub Flavored)    | BSD-2    |
| **KSyntaxHighlighting** | Code syntax highlighting        | MIT      |
| **KaTeX**          | Fast math typesetting                | MIT      |
| **Mermaid**        | Diagram generation                   | MIT      |
| **spdlog**         | Fast C++ logging                     | MIT      |
| **QHotkey**        | Cross-platform global hotkeys        | BSD-3    |
| **SingleApplication** | Prevent multiple instances        | MIT      |

---

*This architecture plan is ready for review. Once approved, implementation can begin with Phase 1.*
