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
