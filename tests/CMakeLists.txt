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

if(MSVC)
    target_compile_options(bminor_tests PRIVATE /W4)
    target_compile_options(bminor_lexer_tests PRIVATE /W4)
    target_compile_options(bminor_lexer_literal_tests PRIVATE /W4)
    target_compile_options(bminor_ast_tests PRIVATE /W4)
    target_compile_options(bminor_parser_decl_tests PRIVATE /W4)
    target_compile_options(bminor_parser_expr_tests PRIVATE /W4)
    target_compile_options(bminor_parser_stmt_tests PRIVATE /W4)
    target_compile_options(bminor_parser_recovery_tests PRIVATE /W4)
else()
    target_compile_options(bminor_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_lexer_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_lexer_literal_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_ast_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_parser_decl_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_parser_expr_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_parser_stmt_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(bminor_parser_recovery_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME bminor_tests COMMAND bminor_tests)
add_test(NAME bminor_lexer_tests COMMAND bminor_lexer_tests)
add_test(NAME bminor_lexer_literal_tests COMMAND bminor_lexer_literal_tests)
add_test(NAME bminor_ast_tests COMMAND bminor_ast_tests)
add_test(NAME bminor_parser_decl_tests COMMAND bminor_parser_decl_tests)
add_test(NAME bminor_parser_expr_tests COMMAND bminor_parser_expr_tests)
add_test(NAME bminor_parser_stmt_tests COMMAND bminor_parser_stmt_tests)
add_test(NAME bminor_parser_recovery_tests COMMAND bminor_parser_recovery_tests)

add_test(NAME bminor_tokens_cli
    COMMAND bminor tokens ${CMAKE_SOURCE_DIR}/examples/lexer_edge.bminor
)
set_tests_properties(bminor_tokens_cli PROPERTIES
    PASS_REGULAR_EXPRESSION "KW_IF"
)
