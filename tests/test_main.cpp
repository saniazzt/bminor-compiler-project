#include "bminor/Diagnostic.h"

#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool condition, std::string_view expression, std::string_view file, int line) {
    ++g_checks;
    if (!condition) {
        ++g_failures;
        std::cerr << file << ':' << line << ": check failed: " << expression << '\n';
    }
}

template <typename Actual, typename Expected>
void checkEqual(const Actual& actual, const Expected& expected, std::string_view expression,
                std::string_view file, int line) {
    ++g_checks;
    if (!(actual == expected)) {
        ++g_failures;
        std::cerr << file << ':' << line << ": check failed: " << expression << '\n'
                  << "  actual:   " << actual << '\n'
                  << "  expected: " << expected << '\n';
    }
}

#define CHECK(condition) check((condition), #condition, __FILE__, __LINE__)
#define CHECK_EQ(actual, expected) \
    checkEqual((actual), (expected), #actual " == " #expected, __FILE__, __LINE__)

void testSourceLocationDefaults() {
    const bminor::SourceLocation location;
    CHECK_EQ(location.file, std::string{});
    CHECK_EQ(location.offset, std::size_t{0});
    CHECK_EQ(location.line, 1);
    CHECK_EQ(location.column, 1);

    const bminor::SourceSpan span;
    CHECK_EQ(span.begin.line, 1);
    CHECK_EQ(span.end.column, 1);
}

void testSourceLocationEquality() {
    const bminor::SourceLocation lhs{"example.bminor", 4, 2, 3};
    const bminor::SourceLocation rhs{"example.bminor", 4, 2, 3};
    const bminor::SourceLocation other{"example.bminor", 5, 2, 4};

    CHECK(lhs == rhs);
    CHECK(lhs != other);
}

void testErrorDiagnosticFormatting() {
    bminor::DiagnosticEngine engine;

    bminor::Diagnostic diagnostic;
    diagnostic.severity = bminor::Severity::Error;
    diagnostic.code = "L001";
    diagnostic.message = "unexpected character";
    diagnostic.span = {{"test.bminor", 12, 3, 5}, {"test.bminor", 13, 3, 6}};

    engine.report(diagnostic);

    CHECK(engine.hasErrors());
    CHECK(!engine.hasWarnings());
    CHECK(!engine.empty());
    CHECK_EQ(engine.size(), std::size_t{1});
    CHECK_EQ(engine.diagnostics().front().code, std::string{"L001"});

    std::ostringstream output;
    engine.print(output);
    CHECK_EQ(output.str(),
             std::string{"test.bminor:3:5: error[L001]: unexpected character\n"});
}

void testWarningDiagnosticFormatting() {
    bminor::DiagnosticEngine engine;

    bminor::Diagnostic diagnostic;
    diagnostic.severity = bminor::Severity::Warning;
    diagnostic.code = "W001";
    diagnostic.message = "unused value";
    diagnostic.span = {{"test.bminor", 0, 1, 1}, {"test.bminor", 1, 1, 2}};

    engine.report(diagnostic);

    CHECK(!engine.hasErrors());
    CHECK(engine.hasWarnings());

    std::ostringstream output;
    engine.print(output);
    CHECK_EQ(output.str(), std::string{"test.bminor:1:1: warning[W001]: unused value\n"});
}

void testMultipleDiagnosticsKeepOrder() {
    bminor::DiagnosticEngine engine;

    bminor::Diagnostic first;
    first.code = "L001";
    first.message = "first";
    first.span = {{"file.bminor", 0, 1, 1}, {"file.bminor", 1, 1, 2}};

    bminor::Diagnostic second;
    second.code = "P002";
    second.message = "second";
    second.span = {{"file.bminor", 2, 1, 3}, {"file.bminor", 3, 1, 4}};

    engine.report(first);
    engine.report(second);

    CHECK_EQ(engine.size(), std::size_t{2});
    CHECK_EQ(engine.diagnostics()[0].code, std::string{"L001"});
    CHECK_EQ(engine.diagnostics()[1].code, std::string{"P002"});

    std::ostringstream output;
    engine.print(output);
    CHECK_EQ(output.str(),
             std::string{"file.bminor:1:1: error[L001]: first\n"
                         "file.bminor:1:3: error[P002]: second\n"});
}

void testClear() {
    bminor::DiagnosticEngine engine;

    bminor::Diagnostic diagnostic;
    diagnostic.message = "temporary";
    engine.report(diagnostic);

    CHECK(!engine.empty());
    engine.clear();
    CHECK(engine.empty());
    CHECK_EQ(engine.size(), std::size_t{0});
    CHECK(!engine.hasErrors());
    CHECK(!engine.hasWarnings());
}

void testSeverityNames() {
    CHECK_EQ(std::string{bminor::severityName(bminor::Severity::Error)}, std::string{"error"});
    CHECK_EQ(std::string{bminor::severityName(bminor::Severity::Warning)},
             std::string{"warning"});
}

struct TestCase {
    std::string_view name;
    void (*run)();
};

}  // namespace

int main() {
    const std::vector<TestCase> tests = {
        {"SourceLocation defaults", testSourceLocationDefaults},
        {"SourceLocation equality", testSourceLocationEquality},
        {"Error diagnostic formatting", testErrorDiagnosticFormatting},
        {"Warning diagnostic formatting", testWarningDiagnosticFormatting},
        {"Multiple diagnostics keep order", testMultipleDiagnosticsKeepOrder},
        {"DiagnosticEngine clear", testClear},
        {"Severity names", testSeverityNames},
    };

    for (const TestCase& test : tests) {
        std::cout << "[ RUN      ] " << test.name << '\n';
        test.run();
        std::cout << "[       OK ] " << test.name << '\n';
    }

    std::cout << "\n"
              << g_checks << " checks, " << g_failures << " failure(s)\n";

    return g_failures == 0 ? 0 : 1;
}
