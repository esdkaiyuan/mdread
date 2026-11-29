cmake_minimum_required(VERSION 3.22)
project(MDRead VERSION 1.0.0 LANGUAGES CXX)

# ─── C++ Standard ────────────────────────────────────────────────
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# ─── Build type defaults ─────────────────────────────────────────
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# ─── Qt 6 ────────────────────────────────────────────────────────
find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Widgets
    WebEngineWidgets
    WebChannel
    LinguistTools
    PrintSupport
    Concurrent
    Svg
)

# ─── Third-party: cmark-gfm (FetchContent auto-download) ────────
include(FetchContent)
find_package(cmark-gfm QUIET)
if(NOT cmark-gfm_FOUND)
    message(STATUS "cmark-gfm not found, downloading via FetchContent...")
    FetchContent_Declare(
        cmark-gfm
        GIT_REPOSITORY https://github.com/github/cmark-gfm.git
        GIT_TAG        0.29.0.gfm.13
        GIT_SHALLOW    TRUE
    )
    set(CMARK_TESTS OFF CACHE BOOL "" FORCE)
    set(CMARK_SHARED OFF CACHE BOOL "" FORCE)
    set(CMARK_STATIC ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(cmark-gfm)
    set(CMARK_GFM_FROM_FETCH TRUE)
endif()

# ─── Translations ────────────────────────────────────────────────
set(TS_FILES
    resources/translations/mdread_zh_CN.ts
    resources/translations/mdread_en_US.ts
)
qt_add_translation(QM_FILES ${TS_FILES})

# ─── Resources ───────────────────────────────────────────────────
set(QRC_FILES resources/resources.qrc)

# ─── Source files ────────────────────────────────────────────────
set(APP_SOURCES
    src/main.cpp
    src/app/Application.h        src/app/Application.cpp
    src/app/AppConfig.h          src/app/AppConfig.cpp
)

set(UI_COMMON_SOURCES
    src/ui/IconProvider.h             src/ui/IconProvider.cpp
)

set(UI_RIBBON_SOURCES
    src/ui/ribbon/RibbonBar.h          src/ui/ribbon/RibbonBar.cpp
    src/ui/ribbon/RibbonTab.h          src/ui/ribbon/RibbonTab.cpp
    src/ui/ribbon/RibbonGroup.h        src/ui/ribbon/RibbonGroup.cpp
    src/ui/ribbon/RibbonButton.h       src/ui/ribbon/RibbonButton.cpp
    src/ui/ribbon/QuickAccessToolbar.h src/ui/ribbon/QuickAccessToolbar.cpp
)

set(UI_EDITOR_SOURCES
    src/ui/editor/MarkdownEditor.h     src/ui/editor/MarkdownEditor.cpp
    src/ui/editor/EditorTabWidget.h    src/ui/editor/EditorTabWidget.cpp
    src/ui/editor/SyntaxHighlighter.h  src/ui/editor/SyntaxHighlighter.cpp
    src/ui/editor/LineNumberArea.h     src/ui/editor/LineNumberArea.cpp
    src/ui/editor/MiniMap.h            src/ui/editor/MiniMap.cpp
    src/ui/editor/AutoCompleter.h      src/ui/editor/AutoCompleter.cpp
)

set(UI_PREVIEW_SOURCES
    src/ui/preview/PreviewPanel.h      src/ui/preview/PreviewPanel.cpp
    src/ui/preview/PreviewTheme.h      src/ui/preview/PreviewTheme.cpp
    src/ui/preview/SyncScroll.h        src/ui/preview/SyncScroll.cpp
)

set(UI_SIDEBAR_SOURCES
    src/ui/sidebar/FileTreeView.h      src/ui/sidebar/FileTreeView.cpp
    src/ui/sidebar/OutlineView.h       src/ui/sidebar/OutlineView.cpp
    src/ui/sidebar/SearchPanel.h       src/ui/sidebar/SearchPanel.cpp
)

set(UI_STATUSBAR_SOURCES
    src/ui/statusbar/StatusBar.h       src/ui/statusbar/StatusBar.cpp
)

set(UI_DIALOG_SOURCES
    src/ui/dialogs/SettingsDialog.h    src/ui/dialogs/SettingsDialog.cpp
    src/ui/dialogs/LanguageDialog.h    src/ui/dialogs/LanguageDialog.cpp
    src/ui/dialogs/ExportDialog.h      src/ui/dialogs/ExportDialog.cpp
    src/ui/dialogs/TableDialog.h       src/ui/dialogs/TableDialog.cpp
    src/ui/dialogs/ImageDialog.h       src/ui/dialogs/ImageDialog.cpp
    src/ui/dialogs/AboutDialog.h       src/ui/dialogs/AboutDialog.cpp
    src/ui/dialogs/ThemeCustomizeDialog.h src/ui/dialogs/ThemeCustomizeDialog.cpp
)

set(CORE_SOURCES
    src/core/markdown/MarkdownParser.h    src/core/markdown/MarkdownParser.cpp
    src/core/markdown/MarkdownDocument.h  src/core/markdown/MarkdownDocument.cpp
    src/core/markdown/ExportEngine.h      src/core/markdown/ExportEngine.cpp
    src/core/markdown/DocumentStyle.h
    src/core/io/FileManager.h             src/core/io/FileManager.cpp
    src/core/io/RecentFiles.h             src/core/io/RecentFiles.cpp
    src/core/io/EncodingDetector.h        src/core/io/EncodingDetector.cpp
    src/core/i18n/TranslationManager.h    src/core/i18n/TranslationManager.cpp
    src/core/theme/ThemeManager.h         src/core/theme/ThemeManager.cpp
    src/core/search/SearchEngine.h        src/core/search/SearchEngine.cpp
)

set(UTIL_SOURCES
    src/utils/Logger.h                    src/utils/Logger.cpp
)

set(MAINWINDOW_SOURCES
    src/app/MainWindow.h                  src/app/MainWindow.cpp
)

# ─── Executable ──────────────────────────────────────────────────
add_executable(MDRead
    ${APP_SOURCES}
    ${MAINWINDOW_SOURCES}
    ${UI_COMMON_SOURCES}
    ${UI_RIBBON_SOURCES}
    ${UI_EDITOR_SOURCES}
    ${UI_PREVIEW_SOURCES}
    ${UI_SIDEBAR_SOURCES}
    ${UI_STATUSBAR_SOURCES}
    ${UI_DIALOG_SOURCES}
    ${CORE_SOURCES}
    ${UTIL_SOURCES}
    ${QRC_FILES}
    ${QM_FILES}
)

target_include_directories(MDRead PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(MDRead PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::WebEngineWidgets
    Qt6::WebChannel
    Qt6::PrintSupport
    Qt6::Concurrent
    Qt6::Svg
)

# Link cmark-gfm. Resolved targets/includes are exported so the optional
# test target can use the same parser without duplicating this logic.
if(cmark-gfm_FOUND)
    set(MDREAD_CMARK_LIBS cmark-gfm::cmark-gfm)
elseif(CMARK_GFM_FROM_FETCH)
    set(MDREAD_CMARK_LIBS libcmark-gfm_static libcmark-gfm-extensions_static)
    set(MDREAD_CMARK_INCLUDES
        ${cmark-gfm_SOURCE_DIR}/src
        ${cmark-gfm_SOURCE_DIR}/extensions
        ${cmark-gfm_BINARY_DIR}/src
        ${cmark-gfm_BINARY_DIR}/extensions
    )
    target_include_directories(MDRead PRIVATE ${MDREAD_CMARK_INCLUDES})
else()
    set(MDREAD_CMARK_LIBS cmark-gfm)
endif()
target_link_libraries(MDRead PRIVATE ${MDREAD_CMARK_LIBS})

# Compiled .qm files are not embedded in the QRC (QRC is source-tree static).
# TranslationManager looks in <exe dir>/translations, so deploy them there
# after every build as well as through `cmake --install`.
add_custom_command(TARGET MDRead POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:MDRead>/translations"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${QM_FILES}
            "$<TARGET_FILE_DIR:MDRead>/translations/"
    COMMENT "Deploying compiled translations next to MDRead"
    VERBATIM
)

# ─── Platform-specific ───────────────────────────────────────────
if(WIN32)
    set_target_properties(MDRead PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
    target_compile_definitions(MDRead PRIVATE UNICODE _UNICODE)
endif()

if(APPLE)
    set_target_properties(MDRead PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/installer/macos/Info.plist
    )
endif()

# ─── Install ─────────────────────────────────────────────────────
install(TARGETS MDRead
    RUNTIME DESTINATION bin
    BUNDLE DESTINATION .
)
# Runtime resources must sit next to the executable (bin/), because both
# ThemeManager and TranslationManager resolve them from applicationDirPath().
install(FILES ${QM_FILES} DESTINATION bin/translations)
install(DIRECTORY resources/themes/ DESTINATION bin/themes)
install(DIRECTORY resources/icons/ DESTINATION bin/icons)

# ─── Tests (optional, Qt Test based, no GTest dependency) ───────
option(BUILD_TESTS "Build unit tests" OFF)
if(BUILD_TESTS)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/CMakeLists.txt")
        add_subdirectory(tests)
    else()
        message(WARNING "BUILD_TESTS is ON but tests/CMakeLists.txt is missing - skipping tests.")
    endif()
endif()

message(STATUS "")
message(STATUS "  MDRead v${PROJECT_VERSION}")
message(STATUS "  Build type:  ${CMAKE_BUILD_TYPE}")
message(STATUS "  Qt version:  ${Qt6_VERSION}")
message(STATUS "  C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "")

# ─── CPack Packaging ─────────────────────────────────────────────
set(CPACK_PACKAGE_NAME "MDRead")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_VENDOR "MDRead")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "High-performance Markdown editor with Office-like ribbon UI")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "MDRead")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")

if(WIN32)
    set(CPACK_GENERATOR "NSIS;ZIP")
    set(CPACK_NSIS_DISPLAY_NAME "MDRead")
    set(CPACK_NSIS_PACKAGE_NAME "MDRead")
    set(CPACK_NSIS_MUI_ICON "${CMAKE_CURRENT_SOURCE_DIR}/installer/windows/MDRead.ico")
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    set(CPACK_NSIS_CREATE_ICONS_EXTRA
        "CreateShortCut '$SMPROGRAMS\\\\$STARTMENU_FOLDER\\\\MDRead.lnk' '$INSTDIR\\\\bin\\\\MDRead.exe'")
elseif(APPLE)
    set(CPACK_GENERATOR "DragNDrop")
    set(CPACK_DMG_VOLUME_NAME "MDRead")
    set(CPACK_BUNDLE_NAME "MDRead")
endif()

include(CPack)
