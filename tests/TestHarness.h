#ifndef BMINOR_TEST_HARNESS_H
#define BMINOR_TEST_HARNESS_H

#include <iostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace test {

inline int& checks() {
    static int value = 0;
    return value;
}

inline int& failures() {
    static int value = 0;
    return value;
}

inline void check(bool condition, std::string_view expression, const char* file, int line) {
    ++checks();
    if (!condition) {
        ++failures();
        std::cerr << file << ':' << line << ": check failed: " << expression << '\n';
    }
}

template <typename Actual, typename Expected>
void checkEqual(const Actual& actual, const Expected& expected, std::string_view expression,
                const char* file, int line) {
    ++checks();
    if (!(actual == expected)) {
        ++failures();
        std::cerr << file << ':' << line << ": check failed: " << expression << '\n'
                  << "  actual:   " << actual << '\n'
                  << "  expected: " << expected << '\n';
    }
}

struct TestCase {
    std::string name;
    void (*run)();
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> cases;
    return cases;
}

struct Registrar {
    Registrar(std::string name, void (*run)()) {
        registry().push_back({std::move(name), run});
    }
};

inline int runAll() {
    for (const TestCase& test : registry()) {
        std::cout << "[ RUN      ] " << test.name << '\n';
        test.run();
        std::cout << "[       OK ] " << test.name << '\n';
    }
    std::cout << '\n' << checks() << " checks, " << failures() << " failure(s)\n";
    return failures() == 0 ? 0 : 1;
}

}  // namespace test

#define CHECK(condition) ::test::check((condition), #condition, __FILE__, __LINE__)
#define CHECK_EQ(actual, expected) \
    ::test::checkEqual((actual), (expected), #actual " == " #expected, __FILE__, __LINE__)
#define TEST(name) \
    static void name(); \
    static ::test::Registrar reg_##name(#name, name); \
    static void name()

#endif  // BMINOR_TEST_HARNESS_H
