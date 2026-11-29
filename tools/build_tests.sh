#!/usr/bin/env bash
# Compile and run the widget test suites without a CMake configure step.
#
# The full project needs QtWebEngine and cmark-gfm, neither of which is present
# on every machine, so `cmake --build` cannot run here. This script moc's and
# links exactly the translation units that tests/CMakeLists.txt lists, against
# the real Qt headers, then executes each suite offscreen.
#
# Usage: tools/build_tests.sh [suite ...]     (default: every suite)
set -euo pipefail

QT="${QT_DIR:-/d/Qt/6.11.1/mingw_64}"
MINGW="${MINGW_DIR:-/d/Qt/Tools/mingw1310_64/bin}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${OUT_DIR:-/tmp/mdtest}"

CXX="$MINGW/g++.exe"
MOC="$QT/bin/moc.exe"

mkdir -p "$OUT"

INCLUDES=(
    -I"$ROOT/src"
    -I"$QT/include"
    -I"$QT/include/QtCore"
    -I"$QT/include/QtGui"
    -I"$QT/include/QtWidgets"
    -I"$QT/include/QtTest"
    -I"$QT/include/QtSvg"
    -I"$QT/include/QtConcurrent"
    -I"$OUT"
    # QTEST_MAIN only builds a QApplication when QT_WIDGETS_LIB is defined;
    # without it every QWidget construction aborts. CMake's Qt6::Widgets target
    # adds these, a hand-rolled command line has to.
    -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_CORE_LIB -DQT_SVG_LIB -DQT_TESTLIB_LIB \
    -DQT_CONCURRENT_LIB
)

LIBS=(
    -L"$QT/lib"
    -lQt6Test -lQt6Svg -lQt6Widgets -lQt6Gui -lQt6Core -lQt6Concurrent
)

# Headers that declare Q_OBJECT.
HEADERS=(
    src/app/AppConfig.h
    src/core/i18n/TranslationManager.h
    src/core/io/RecentFiles.h
    src/core/search/SearchEngine.h
    src/core/theme/ThemeManager.h
    src/ui/IconProvider.h
    src/ui/dialogs/AboutDialog.h
    src/ui/dialogs/ExportDialog.h
    src/ui/dialogs/ImageDialog.h
    src/ui/dialogs/LanguageDialog.h
    src/ui/dialogs/SettingsDialog.h
    src/ui/dialogs/TableDialog.h
    src/ui/dialogs/ThemeCustomizeDialog.h
    src/ui/editor/AutoCompleter.h
    src/ui/editor/EditorTabWidget.h
    src/ui/editor/LineNumberArea.h
    src/ui/editor/MarkdownEditor.h
    src/ui/editor/MiniMap.h
    src/ui/editor/SyntaxHighlighter.h
    src/ui/preview/PreviewTheme.h
    src/ui/ribbon/QuickAccessToolbar.h
    src/ui/ribbon/RibbonBar.h
    src/ui/ribbon/RibbonButton.h
    src/ui/ribbon/RibbonGroup.h
    src/ui/ribbon/RibbonTab.h
    src/ui/sidebar/FileTreeView.h
    src/ui/sidebar/OutlineView.h
    src/ui/sidebar/SearchPanel.h
    src/ui/statusbar/StatusBar.h
)

# Union of the translation units the suites need. Each suite links its own main.
SOURCES=(
    src/app/AppConfig.cpp
    src/core/i18n/TranslationManager.cpp
    src/core/io/EncodingDetector.cpp
    src/core/io/RecentFiles.cpp
    src/core/search/SearchEngine.cpp
    src/core/theme/ThemeManager.cpp
    src/utils/Logger.cpp
    src/ui/IconProvider.cpp
    src/ui/dialogs/AboutDialog.cpp
    src/ui/dialogs/ExportDialog.cpp
    src/ui/dialogs/ImageDialog.cpp
    src/ui/dialogs/LanguageDialog.cpp
    src/ui/dialogs/SettingsDialog.cpp
    src/ui/dialogs/TableDialog.cpp
    src/ui/dialogs/ThemeCustomizeDialog.cpp
    src/ui/editor/AutoCompleter.cpp
    src/ui/editor/EditorTabWidget.cpp
    src/ui/editor/LineNumberArea.cpp
    src/ui/editor/MarkdownEditor.cpp
    src/ui/editor/MiniMap.cpp
    src/ui/editor/SyntaxHighlighter.cpp
    src/ui/preview/PreviewTheme.cpp
    src/ui/ribbon/QuickAccessToolbar.cpp
    src/ui/ribbon/RibbonBar.cpp
    src/ui/ribbon/RibbonButton.cpp
    src/ui/ribbon/RibbonGroup.cpp
    src/ui/ribbon/RibbonTab.cpp
    src/ui/sidebar/FileTreeView.cpp
    src/ui/sidebar/OutlineView.cpp
    src/ui/sidebar/SearchPanel.cpp
    src/ui/statusbar/StatusBar.cpp
)

SUITES=("$@")
if [ ${#SUITES[@]} -eq 0 ]; then
    SUITES=(test_editor test_wiring)
fi

# --pages switches to the offscreen page renderer instead of the test suites.
RENDER_PAGES=0
if [ "${SUITES[0]:-}" = "--pages" ]; then
    RENDER_PAGES=1
    SUITES=("${SUITES[@]:1}")
fi

echo "== moc =="
for header in "${HEADERS[@]}"; do
    name="$(basename "$header" .h)"
    "$MOC" "$ROOT/$header" -o "$OUT/moc_$name.cpp"
done

echo "== compile library =="
OBJECTS=()
for source in "${SOURCES[@]}"; do
    object="$OUT/$(basename "$source" .cpp).o"
    "$CXX" -std=c++17 -fPIC -Wall -Wextra -O1 -c "$ROOT/$source" \
        "${INCLUDES[@]}" -o "$object"
    OBJECTS+=("$object")
done

for moc_source in "$OUT"/moc_*.cpp; do
    object="${moc_source%.cpp}.o"
    "$CXX" -std=c++17 -fPIC -Wall -Wextra -O1 -c "$moc_source" \
        "${INCLUDES[@]}" -o "$object"
    OBJECTS+=("$object")
done

export PATH="$QT/bin:$MINGW:$PATH"
# Qt 6 no longer strips -platform from argv before QTestLib parses it, so the
# platform has to come from the environment. Results go to a file because the
# process can exit without flushing a piped stdout.
export QT_QPA_PLATFORM=offscreen

status=0
if [ "$RENDER_PAGES" = "1" ]; then
    echo "== rcc =="
    "$QT/bin/rcc.exe" --name resources "$ROOT/resources/resources.qrc" \
        -o "$OUT/qrc_resources.cpp"
    "$CXX" -std=c++17 -fPIC -O1 -c "$OUT/qrc_resources.cpp" "${INCLUDES[@]}" \
        -o "$OUT/qrc_resources.o"
    OBJECTS+=("$OUT/qrc_resources.o")

    echo "== compile render_pages =="
    "$CXX" -std=c++17 -fPIC -Wall -Wextra -O1 -c "$ROOT/tools/render_pages.cpp" \
        "${INCLUDES[@]}" -o "$OUT/render_pages.o"
    "$CXX" -o "$OUT/render_pages.exe" "${OBJECTS[@]}" "$OUT/render_pages.o" "${LIBS[@]}"

    echo "== render =="
    "$OUT/render_pages.exe" "${SUITES[0]:-/tmp/mdshots}" light || status=1
    "$OUT/render_pages.exe" "${SUITES[0]:-/tmp/mdshots}/dark" dark || status=1
    exit $status
fi

for suite in "${SUITES[@]}"; do
    echo "== compile $suite =="
    "$MOC" "$ROOT/tests/$suite.cpp" -o "$OUT/$suite.moc"
    "$CXX" -std=c++17 -fPIC -Wall -Wextra -O1 -c "$ROOT/tests/$suite.cpp" \
        "${INCLUDES[@]}" -o "$OUT/$suite.o"

    echo "== link $suite =="
    "$CXX" -o "$OUT/$suite.exe" "${OBJECTS[@]}" "$OUT/$suite.o" "${LIBS[@]}"

    echo "== run $suite =="
    rm -f "$OUT/$suite.txt"
    "$OUT/$suite.exe" -o "$OUT/$suite.txt,txt" || true
    cat "$OUT/$suite.txt"
    if ! grep -q '^Totals: .* 0 failed' "$OUT/$suite.txt"; then
        status=1
    fi
    echo
done

exit $status
