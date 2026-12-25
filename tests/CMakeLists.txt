add_executable(bminor_tests
    test_main.cpp
)

target_link_libraries(bminor_tests PRIVATE bminor_core)

add_executable(bminor_lexer_tests
    test_lexer.cpp
)

target_link_libraries(bminor_lexer_tests PRIVATE bminor_core)

add_executable(bminor_lexer_literal_tests
    test_lexer_literals.cpp
)

target_link_libraries(bminor_lexer_literal_tests PRIVATE bminor_core)

add_executable(bminor_ast_tests
    test_ast.cpp
)

target_link_libraries(bminor_ast_tests PRIVATE bminor_core)

add_executable(bminor_parser_decl_tests
    test_parser_decl.cpp
)

target_link_libraries(bminor_parser_decl_tests PRIVATE bminor_core)

add_executable(bminor_parser_expr_tests
    test_parser_expr.cpp
)

target_link_libraries(bminor_parser_expr_tests PRIVATE bminor_core)

add_executable(bminor_parser_stmt_tests
    test_parser_stmt.cpp
)

target_link_libraries(bminor_parser_stmt_tests PRIVATE bminor_core)

add_executable(bminor_parser_recovery_tests
    test_parser_recovery.cpp
)

target_link_libraries(bminor_parser_recovery_tests PRIVATE bminor_core)

add_executable(bminor_name_classifier_tests
    test_name_classifier.cpp
)

target_link_libraries(bminor_name_classifier_tests PRIVATE bminor_core)

add_executable(bminor_highlighter_tests
    test_highlighter.cpp
)

target_link_libraries(bminor_highlighter_tests PRIVATE bminor_core)

add_executable(bminor_type_tests
    test_type.cpp
)

target_link_libraries(bminor_type_tests PRIVATE bminor_core)

add_executable(bminor_symbol_table_tests
    test_symbol_table.cpp
)

target_link_libraries(bminor_symbol_table_tests PRIVATE bminor_core)

add_executable(bminor_semantic_decl_tests
    test_semantic_decl.cpp
)

target_link_libraries(bminor_semantic_decl_tests PRIVATE bminor_core)

add_executable(bminor_name_resolution_tests
    test_name_resolution.cpp
)

target_link_libraries(bminor_name_resolution_tests PRIVATE bminor_core)

add_executable(bminor_scope_resolution_tests
    test_scope_resolution.cpp
)

target_link_libraries(bminor_scope_resolution_tests PRIVATE bminor_core)

add_executable(bminor_type_checking_tests
    test_type_checking.cpp
)

target_link_libraries(bminor_type_checking_tests PRIVATE bminor_core)

add_executable(bminor_completion_tests
    test_completion.cpp
)

target_link_libraries(bminor_completion_tests PRIVATE bminor_core)

if(MSVC)
    target_compile_options(bminor_tests PRIVATE /W4)
    target_compile_options(bminor_lexer_tests PRIVATE /W4)
    target_compile_options(bminor_lexer_literal_tests PRIVATE /W4)
    target_compile_options(bminor_ast_tests PRIVATE /W4)
    target_compile_options(bminor_parser_decl_tests PRIVATE /W4)
    target_compile_options(bminor_parser_expr_tests PRIVATE /W4)
    target_compile_options(bminor_parser_stmt_tests PRIVATE /W4)
    target_compile_options(bminor_parser_recovery_tests PRIVATE /W4)
    target_compile_options(bminor_name_classifier_tests PRIVATE /W4)
    target_compile_options(bminor_highlighter_tests PRIVATE /W4)
    target_compile_options(bminor_type_tests PRIVATE /W4)
    target_compile_options(bminor_symbol_table_tests PRIVATE /W4)
    target_compile_options(bminor_semantic_decl_tests PRIVATE /W4)
    target_compile_options(bminor_name_resolution_tests PRIVATE /W4)
    target_compile_options(bminor_scope_resolution_tests PRIVATE /W4)
    target_compile_options(bminor_type_checking_tests PRIVATE /W4)
    target_compile_options(bminor_completion_tests PRIVATE /W4)
else()
    target_compile_options(bminor_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_lexer_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_lexer_literal_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_ast_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_parser_decl_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_parser_expr_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_parser_stmt_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_parser_recovery_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_name_classifier_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_highlighter_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_type_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_symbol_table_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_semantic_decl_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_name_resolution_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_scope_resolution_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_type_checking_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_completion_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME bminor_tests COMMAND bminor_tests)
add_test(NAME bminor_lexer_tests COMMAND bminor_lexer_tests)
add_test(NAME bminor_lexer_literal_tests COMMAND bminor_lexer_literal_tests)
add_test(NAME bminor_ast_tests COMMAND bminor_ast_tests)
add_test(NAME bminor_parser_decl_tests COMMAND bminor_parser_decl_tests)
add_test(NAME bminor_parser_expr_tests COMMAND bminor_parser_expr_tests)
add_test(NAME bminor_parser_stmt_tests COMMAND bminor_parser_stmt_tests)
add_test(NAME bminor_parser_recovery_tests COMMAND bminor_parser_recovery_tests)
add_test(NAME bminor_name_classifier_tests COMMAND bminor_name_classifier_tests)
add_test(NAME bminor_highlighter_tests COMMAND bminor_highlighter_tests)
add_test(NAME bminor_type_tests COMMAND bminor_type_tests)
add_test(NAME bminor_symbol_table_tests COMMAND bminor_symbol_table_tests)
add_test(NAME bminor_semantic_decl_tests COMMAND bminor_semantic_decl_tests)
add_test(NAME bminor_name_resolution_tests COMMAND bminor_name_resolution_tests)
add_test(NAME bminor_scope_resolution_tests COMMAND bminor_scope_resolution_tests)
add_test(NAME bminor_type_checking_tests COMMAND bminor_type_checking_tests)
add_test(NAME bminor_completion_tests COMMAND bminor_completion_tests)

add_test(NAME bminor_semantic_cli
    COMMAND bminor semantic ${CMAKE_SOURCE_DIR}/examples/valid/full.bminor
)

add_test(NAME bminor_symbols_cli
    COMMAND bminor symbols ${CMAKE_SOURCE_DIR}/examples/valid/full.bminor
)
set_tests_properties(bminor_symbols_cli PROPERTIES
    PASS_REGULAR_EXPRESSION "function factorial"
)

add_test(NAME bminor_complete_cli
    COMMAND bminor complete ${CMAKE_SOURCE_DIR}/examples/valid/full.bminor --offset 266
)
set_tests_properties(bminor_complete_cli PROPERTIES
    PASS_REGULAR_EXPRESSION "result"
)

add_test(NAME bminor_hover_cli
    COMMAND bminor hover ${CMAKE_SOURCE_DIR}/examples/valid/full.bminor --offset 538
)
set_tests_properties(bminor_hover_cli PROPERTIES
    PASS_REGULAR_EXPRESSION "signature:"
)

add_test(NAME bminor_highlight_ansi_cli
    COMMAND bminor highlight ${CMAKE_SOURCE_DIR}/examples/valid/full.bminor
)
set_tests_properties(bminor_highlight_ansi_cli PROPERTIES
    PASS_REGULAR_EXPRESSION "function"
)

add_test(NAME bminor_highlight_html_cli
    COMMAND bminor highlight --format html ${CMAKE_SOURCE_DIR}/examples/valid/full.bminor
)
set_tests_properties(bminor_highlight_html_cli PROPERTIES
    PASS_REGULAR_EXPRESSION "<pre class=\"bminor\">"
)

add_test(NAME bminor_tokens_cli
    COMMAND bminor tokens ${CMAKE_SOURCE_DIR}/examples/lexer_edge.bminor
)
set_tests_properties(bminor_tokens_cli PROPERTIES
    PASS_REGULAR_EXPRESSION "KW_IF"
)
