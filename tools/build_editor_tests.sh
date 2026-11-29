#!/usr/bin/env bash
# Compile and run the widget behaviour suite without a CMake configure step.
#
# The full project needs QtWebEngine and cmark-gfm, neither of which is present
# on every machine, so `cmake --build` cannot run here. This script moc's and
# links exactly the translation units that MDReadEditorTests lists, against the
# real Qt headers, then executes the result offscreen.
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
    -I"$OUT"
    # QTEST_MAIN only builds a QApplication when QT_WIDGETS_LIB is defined;
    # without it every QWidget construction aborts. CMake's Qt6::Widgets target
    # adds these, a hand-rolled command line has to.
    -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_CORE_LIB -DQT_SVG_LIB -DQT_TESTLIB_LIB
)

LIBS=(
    -L"$QT/lib"
    -lQt6Test -lQt6Svg -lQt6Widgets -lQt6Gui -lQt6Core
)

# Headers that declare Q_OBJECT.
HEADERS=(
    src/app/AppConfig.h
    src/core/io/RecentFiles.h
    src/core/theme/ThemeManager.h
    src/ui/IconProvider.h
    src/ui/dialogs/ExportDialog.h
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
    src/ui/statusbar/StatusBar.h
)

# Translation units listed in tests/CMakeLists.txt for MDReadEditorTests.
SOURCES=(
    src/app/AppConfig.cpp
    src/core/io/EncodingDetector.cpp
    src/core/io/RecentFiles.cpp
    src/core/theme/ThemeManager.cpp
    src/ui/IconProvider.cpp
    src/ui/editor/MarkdownEditor.cpp
    src/ui/editor/SyntaxHighlighter.cpp
    src/ui/editor/LineNumberArea.cpp
    src/ui/editor/MiniMap.cpp
    src/ui/editor/AutoCompleter.cpp
    src/ui/editor/EditorTabWidget.cpp
    src/ui/preview/PreviewTheme.cpp
    src/ui/dialogs/ExportDialog.cpp
    src/ui/ribbon/RibbonBar.cpp
    src/ui/ribbon/RibbonTab.cpp
    src/ui/ribbon/RibbonGroup.cpp
    src/ui/ribbon/RibbonButton.cpp
    src/ui/ribbon/QuickAccessToolbar.cpp
    src/ui/sidebar/FileTreeView.cpp
    src/ui/sidebar/OutlineView.cpp
    src/ui/statusbar/StatusBar.cpp
)

echo "== moc =="
for header in "${HEADERS[@]}"; do
    name="$(basename "$header" .h)"
    "$MOC" "$ROOT/$header" -o "$OUT/moc_$name.cpp"
done

echo "== moc test_editor =="
"$MOC" "$ROOT/tests/test_editor.cpp" -o "$OUT/test_editor.moc"

echo "== compile =="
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

echo "== compile tests =="
"$CXX" -std=c++17 -fPIC -Wall -Wextra -O1 -c "$ROOT/tests/test_editor.cpp" \
    "${INCLUDES[@]}" -o "$OUT/test_editor.o"
OBJECTS+=("$OUT/test_editor.o")

echo "== link =="
"$CXX" -o "$OUT/tester.exe" "${OBJECTS[@]}" "${LIBS[@]}"

echo "== run =="
export PATH="$QT/bin:$MINGW:$PATH"
# Qt 6 no longer strips -platform from argv before QTestLib parses it, so the
# platform has to come from the environment. Results go to a file because the
# process can exit without flushing a piped stdout.
export QT_QPA_PLATFORM=offscreen
"$OUT/tester.exe" -o "$OUT/result.txt,txt" || true
cat "$OUT/result.txt"
