cmake_minimum_required(VERSION 3.16)

project(Analyzer VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)
option(BUILD_GUI "Build the Qt 6 Widgets editor" ON)
include(CTest)

function(ifelse_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(ifelse_parser STATIC
    src/parser/lexer.h
    src/parser/lexer.cpp
    src/parser/parser.h
    src/parser/parser.cpp
)
target_compile_features(ifelse_parser PUBLIC cxx_std_17)
target_include_directories(ifelse_parser PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src/parser")
ifelse_enable_warnings(ifelse_parser)

if(BUILD_TESTING)
    add_executable(parser_tests tests/parser_tests.cpp)
    target_link_libraries(parser_tests PRIVATE ifelse_parser)
    ifelse_enable_warnings(parser_tests)
    add_test(NAME parser_tests COMMAND parser_tests)
endif()

if(NOT BUILD_GUI)
    return()
endif()

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)
set(CMAKE_AUTOMOC ON)

add_library(ifelse_core STATIC
    src/core/diagnostic.h
    src/core/editordocument.h
    src/core/editordocument.cpp
)
target_compile_features(ifelse_core PUBLIC cxx_std_17)
target_include_directories(ifelse_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(ifelse_core PUBLIC Qt6::Gui)
ifelse_enable_warnings(ifelse_core)

find_package(Java REQUIRED COMPONENTS Runtime)
find_path(ANTLR4_INCLUDE_DIR
    NAMES antlr4-runtime.h
    PATH_SUFFIXES antlr4-runtime
    REQUIRED
)

find_library(ANTLR4_LIBRARY
    NAMES antlr4-runtime
    REQUIRED
)

add_library(antlr4_shared UNKNOWN IMPORTED)

set_target_properties(antlr4_shared PROPERTIES
    IMPORTED_LOCATION "${ANTLR4_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${ANTLR4_INCLUDE_DIR}"
)
set(ANTLR_JAR "" CACHE FILEPATH
    "Path to ANTLR4 complete JAR"
)

if(NOT EXISTS "${ANTLR_JAR}")
    message(FATAL_ERROR "Specify ANTLR_JAR")
endif()

set(ANTLR_GRAMMAR
    "${CMAKE_CURRENT_SOURCE_DIR}/antlr/IfElse.g4"
)

set(ANTLR_GENERATED_DIR
    "${CMAKE_CURRENT_BINARY_DIR}/antlr_generated"
)

set(ANTLR_GENERATED_SOURCES
    "${ANTLR_GENERATED_DIR}/IfElseLexer.cpp"
    "${ANTLR_GENERATED_DIR}/IfElseParser.cpp"
)

set(ANTLR_GENERATED_HEADERS
    "${ANTLR_GENERATED_DIR}/IfElseLexer.h"
    "${ANTLR_GENERATED_DIR}/IfElseParser.h"
)

add_custom_command(
    OUTPUT
        ${ANTLR_GENERATED_SOURCES}
        ${ANTLR_GENERATED_HEADERS}
    COMMAND
        ${CMAKE_COMMAND} -E make_directory
        "${ANTLR_GENERATED_DIR}"
    COMMAND
        "${Java_JAVA_EXECUTABLE}"
        -jar "${ANTLR_JAR}"
        -Dlanguage=Cpp
        -no-listener
        -no-visitor
        -Xexact-output-dir
        -o "${ANTLR_GENERATED_DIR}"
        "${ANTLR_GRAMMAR}"
    DEPENDS
        "${ANTLR_GRAMMAR}"
        "${ANTLR_JAR}"
    VERBATIM
)

add_library(ifelse_antlr STATIC
    src/antlr/antlranalyzer.h
    src/antlr/antlranalyzer.cpp
    src/antlr/antlrerrorlistener.h
    ${ANTLR_GENERATED_SOURCES}
    ${ANTLR_GENERATED_HEADERS}
)

target_compile_features(ifelse_antlr PUBLIC cxx_std_17)

target_include_directories(ifelse_antlr
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    PRIVATE
        "${ANTLR_GENERATED_DIR}"
        ${ANTLR4_INCLUDE_DIR}
)

target_link_libraries(ifelse_antlr
    PUBLIC
        ifelse_core
    PRIVATE
        antlr4_shared
)

add_library(ifelse_gui STATIC
    src/gui/mainwindow.h
    src/gui/mainwindow.cpp
    src/gui/codeeditor.h
    src/gui/codeeditor.cpp
    src/gui/filedrop.h
    src/gui/syntaxhighlighter.h
    src/gui/syntaxhighlighter.cpp
    src/gui/diagnosticspanel.h
    src/gui/diagnosticspanel.cpp
    src/gui/helpcontent.h
    src/gui/helpcontent.cpp
)
target_link_libraries(ifelse_gui
    PUBLIC
        ifelse_core
        Qt6::Widgets
    PRIVATE
        ifelse_parser
        ifelse_antlr
)
ifelse_enable_warnings(ifelse_gui)

configure_file(src/version.h.in generated/version.h @ONLY)
qt_add_executable(Analyzer src/main.cpp)
target_include_directories(Analyzer PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_link_libraries(Analyzer PRIVATE ifelse_gui)
ifelse_enable_warnings(Analyzer)

set_target_properties(Analyzer PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

install(TARGETS Analyzer
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)

if(BUILD_TESTING)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Test)

    add_executable(test_document tests/test_document.cpp)
    target_link_libraries(test_document PRIVATE ifelse_core Qt6::Test)
    ifelse_enable_warnings(test_document)
    add_test(NAME document COMMAND test_document)

    add_executable(test_gui tests/test_gui.cpp)
    target_link_libraries(test_gui PRIVATE ifelse_gui Qt6::Test)
    ifelse_enable_warnings(test_gui)
    add_test(NAME gui COMMAND test_gui)

    set_tests_properties(document gui PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 30
    )
endif()
