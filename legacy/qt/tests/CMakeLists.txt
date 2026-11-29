# Qt Test based unit tests. Activated with -DBUILD_TESTS=ON.
# Reuses the cmark-gfm targets and include paths resolved by the root project.

add_executable(MDReadTests
    test_markdownparser.cpp
    ${CMAKE_SOURCE_DIR}/src/core/markdown/MarkdownParser.cpp
)

set_target_properties(MDReadTests PROPERTIES AUTOMOC ON)

target_include_directories(MDReadTests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${MDREAD_CMARK_INCLUDES}
)

target_link_libraries(MDReadTests PRIVATE
    Qt6::Core
    Qt6::Test
    Qt6::Concurrent
    ${MDREAD_CMARK_LIBS}
)

add_test(NAME MarkdownParser COMMAND MDReadTests)

# ─── Widget behaviour tests ─────────────────────────────────────────────
# These exercise the editor, the tab strip, the outline and the status bar.
# They deliberately avoid WebEngine and cmark so they link against Widgets
# only and can run headless (-platform offscreen).
add_executable(MDReadEditorTests
    test_editor.cpp
    ${CMAKE_SOURCE_DIR}/src/app/AppConfig.cpp
    ${CMAKE_SOURCE_DIR}/src/core/io/EncodingDetector.cpp
    ${CMAKE_SOURCE_DIR}/src/core/io/RecentFiles.cpp
    ${CMAKE_SOURCE_DIR}/src/core/theme/ThemeManager.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/IconProvider.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/editor/MarkdownEditor.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/editor/SyntaxHighlighter.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/editor/LineNumberArea.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/editor/MiniMap.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/editor/AutoCompleter.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/editor/EditorTabWidget.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/preview/PreviewTheme.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/dialogs/ExportDialog.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/ribbon/RibbonBar.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/ribbon/RibbonTab.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/ribbon/RibbonGroup.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/ribbon/RibbonButton.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/ribbon/QuickAccessToolbar.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/sidebar/FileTreeView.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/sidebar/OutlineView.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/statusbar/StatusBar.cpp
)

set_target_properties(MDReadEditorTests PROPERTIES AUTOMOC ON)

target_include_directories(MDReadEditorTests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(MDReadEditorTests PRIVATE
    Qt6::Widgets
    Qt6::Svg
    Qt6::Test
)

add_test(NAME EditorBehaviour COMMAND MDReadEditorTests)
# Qt 6 no longer strips -platform from argv before QTestLib parses it, so the
# platform has to come from the environment instead of from the command line.
set_tests_properties(EditorBehaviour PROPERTIES
                     ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
