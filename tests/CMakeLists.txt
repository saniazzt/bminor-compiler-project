add_executable(bminor_tests
    test_main.cpp
)

target_link_libraries(bminor_tests PRIVATE bminor_core)

if(MSVC)
    target_compile_options(bminor_tests PRIVATE /W4)
else()
    target_compile_options(bminor_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME bminor_tests COMMAND bminor_tests)
