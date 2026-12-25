#include "SemanticTestUtils.h"
#include "TestHarness.h"

#include "bminor/SymbolTable.h"

#include <string>

namespace {

bool hasCode(const bminor::DiagnosticEngine& diagnostics, const std::string& code) {
    for (const auto& diagnostic : diagnostics.diagnostics()) {
        if (diagnostic.code == code) {
            return true;
        }
    }
    return false;
}

}  // namespace

TEST(UndefinedSymbolIsReported) {
    Analysis analysis("f: function void() = { print missing; }");

    CHECK(analysis.diagnostics.hasErrors());
    CHECK(hasCode(analysis.diagnostics, "U001"));
}

TEST(ForwardFunctionReferenceIsResolved) {
    Analysis analysis(
        "main: function void() = { print helper(); }\n"
        "helper: function integer() = { return 1; }\n");

    CHECK(!analysis.diagnostics.hasErrors());
    bminor::Symbol* helper =
        analysis.symbols->lookup(analysis.symbols->globalScope(), "helper");
    CHECK(helper != nullptr);
    if (helper != nullptr) {
        CHECK(helper->isUsed);
    }
}

TEST(IdentifierReferencesAreRecorded) {
    Analysis analysis(
        "x: integer = 1;\n"
        "f: function void() = { print x; print x; }\n");

    CHECK(!analysis.diagnostics.hasErrors());
    bminor::Symbol* x = analysis.symbols->lookup(analysis.symbols->globalScope(), "x");
    CHECK(x != nullptr);
    if (x != nullptr) {
        CHECK_EQ(x->references.size(), std::size_t{2});
        CHECK(x->isUsed);
    }
}

TEST(ShadowingStillResolvesToInnerSymbol) {
    Analysis analysis(
        "x: integer = 1;\n"
        "f: function void() = { x: integer = 2; print x; }\n");

    CHECK(!analysis.diagnostics.hasErrors());
    CHECK(hasCode(analysis.diagnostics, "U004"));

    bminor::Symbol* globalX = analysis.symbols->lookup(analysis.symbols->globalScope(), "x");
    CHECK(globalX != nullptr);
    if (globalX != nullptr) {
        CHECK_EQ(globalX->references.size(), std::size_t{0});
    }
}

TEST(UseBeforeInitializationWarns) {
    Analysis analysis("f: function void() = { x: integer; print x; }");

    CHECK(!analysis.diagnostics.hasErrors());
    CHECK(analysis.diagnostics.hasWarnings());
    CHECK(hasCode(analysis.diagnostics, "U002"));
}

TEST(UnusedVariableProducesInfo) {
    Analysis analysis("f: function void() = { x: integer = 1; }");

    CHECK(!analysis.diagnostics.hasErrors());
    CHECK(analysis.diagnostics.hasInfos());
    CHECK(hasCode(analysis.diagnostics, "U005"));
}

int main() {
    return test::runAll();
}
