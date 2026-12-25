cmake_minimum_required(VERSION 3.20)

project(bminor_ide
    VERSION 0.1.0
    DESCRIPTION "B-Minor compiler front-end and IDE analysis tools"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(bminor_core STATIC
    src/Diagnostic.cpp
    src/Token.cpp
    src/Lexer.cpp
    src/Ast.cpp
    src/AstPrinter.cpp
    src/Parser.cpp
    src/NameClassifier.cpp
    src/Highlight.cpp
    src/AnsiRenderer.cpp
    src/HtmlRenderer.cpp
    src/Type.cpp
    src/SymbolTable.cpp
    src/SemanticAnalyzer.cpp
    src/Completion.cpp
)

target_include_directories(bminor_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(bminor
    src/main.cpp
)

target_link_libraries(bminor PRIVATE bminor_core)

target_compile_definitions(bminor
    PRIVATE BMINOR_VERSION="${PROJECT_VERSION}"
)

if(MSVC)
    target_compile_options(bminor_core PRIVATE /W4)
    target_compile_options(bminor PRIVATE /W4)
else()
    target_compile_options(bminor_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_subdirectory(tests)

find_program(LATEXMK_EXECUTABLE latexmk)
if(LATEXMK_EXECUTABLE)
    add_custom_target(report
        COMMAND ${LATEXMK_EXECUTABLE} -xelatex -interaction=nonstopmode -halt-on-error main.tex
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/report
        COMMENT "Building Persian LaTeX report"
        VERBATIM
    )
endif()
