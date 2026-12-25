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

TEST(NestedShadowingProducesWarnings) {
    Analysis analysis(
        "x: integer = 1;\n"
        "f: function void() = {\n"
        "  x: integer = 2;\n"
        "  { x: integer = 3; print x; }\n"
        "  print x;\n"
        "}\n");

    CHECK(!analysis.diagnostics.hasErrors());
    int shadowWarnings = 0;
    for (const auto& diagnostic : analysis.diagnostics.diagnostics()) {
        if (diagnostic.code == "U004") {
            ++shadowWarnings;
        }
    }
    CHECK(shadowWarnings >= 2);
}

TEST(PrototypeSupportsForwardCall) {
    Analysis analysis(
        "main: function void() = { print helper(1); }\n"
        "helper: function integer(x: integer);\n"
        "helper: function integer(x: integer) = { return x; }\n");

    CHECK(!analysis.diagnostics.hasErrors());
    bminor::Symbol* helper =
        analysis.symbols->lookup(analysis.symbols->globalScope(), "helper");
    CHECK(helper != nullptr);
    if (helper != nullptr) {
        CHECK(helper->isDefinition);
        CHECK(helper->isUsed);
    }
}

TEST(ReferencesIncludeReadsAndWrites) {
    Analysis analysis(
        "x: integer = 1;\n"
        "f: function void() = { x = 2; print x; }\n");

    CHECK(!analysis.diagnostics.hasErrors());
    bminor::Symbol* x = analysis.symbols->lookup(analysis.symbols->globalScope(), "x");
    CHECK(x != nullptr);
    if (x != nullptr) {
        CHECK_EQ(x->references.size(), std::size_t{2});
        CHECK(x->isUsed);
        CHECK(x->isInitialized);
    }
}

TEST(AssignmentToUndefinedNameIsReported) {
    Analysis analysis("f: function void() = { missing = 1; }");

    CHECK(analysis.diagnostics.hasErrors());
    CHECK(hasCode(analysis.diagnostics, "U001"));
}

TEST(UnusedParameterProducesInfo) {
    Analysis analysis("f: function void(p: integer) = { }");

    CHECK(!analysis.diagnostics.hasErrors());
    CHECK(analysis.diagnostics.hasInfos());
    CHECK(hasCode(analysis.diagnostics, "U005"));
}

int main() {
    return test::runAll();
}
