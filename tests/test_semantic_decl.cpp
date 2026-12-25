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

bminor::Scope* findScopeByLabel(const bminor::SymbolTable& symbols,
                                const std::string& label) {
    for (const auto& scope : symbols.scopes()) {
        if (scope->label == label) {
            return scope.get();
        }
    }
    return nullptr;
}

}  // namespace

TEST(DeclarationsCreateHierarchicalScopes) {
    Analysis analysis(
        "x: integer;\n"
        "f: function integer(a: integer) = {\n"
        "  y: integer = a;\n"
        "  { z: integer; }\n"
        "}\n");

    CHECK(!analysis.diagnostics.hasErrors());
    bminor::Scope* global = analysis.symbols->globalScope();
    CHECK(global != nullptr);
    CHECK(global->symbols.count("x") == 1);
    CHECK(global->symbols.count("f") == 1);

    bminor::Symbol* function = analysis.symbols->lookup(global, "f");
    CHECK(function != nullptr);
    CHECK(function->kind == bminor::SymbolKind::Function);
    CHECK_EQ(function->parameterTypes.size(), std::size_t{1});
    CHECK(function->parameterTypes[0] == bminor::Type::integer());
    CHECK(function->isDefinition);

    bminor::Scope* functionScope = findScopeByLabel(*analysis.symbols, "function f");
    CHECK(functionScope != nullptr);
    if (functionScope != nullptr) {
        CHECK(functionScope->symbols.count("a") == 1);
    }

    bool foundY = false;
    bool foundZ = false;
    for (const auto& scope : analysis.symbols->scopes()) {
        foundY = foundY || scope->symbols.count("y") == 1;
        foundZ = foundZ || scope->symbols.count("z") == 1;
    }
    CHECK(foundY);
    CHECK(foundZ);
}

TEST(DuplicateDeclarationIsError) {
    Analysis analysis("x: integer;\nx: integer;\n");

    CHECK(analysis.diagnostics.hasErrors());
    CHECK(hasCode(analysis.diagnostics, "U003"));
}

TEST(LocalDeclarationShadowingIsWarning) {
    Analysis analysis(
        "x: integer;\n"
        "f: function void() = { x: integer; }\n");

    CHECK(!analysis.diagnostics.hasErrors());
    CHECK(analysis.diagnostics.hasWarnings());
    CHECK(hasCode(analysis.diagnostics, "U004"));
}

TEST(PrototypeAndDefinitionMerge) {
    Analysis analysis(
        "f: function integer(x: integer);\n"
        "f: function integer(x: integer) = { return x; }\n");

    CHECK(!analysis.diagnostics.hasErrors());
    bminor::Symbol* function = analysis.symbols->lookup(analysis.symbols->globalScope(), "f");
    CHECK(function != nullptr);
    if (function != nullptr) {
        CHECK_EQ(function->parameterTypes.size(), std::size_t{1});
        CHECK(function->isDefinition);
    }
}

TEST(PrototypeSignatureMismatchIsError) {
    Analysis analysis(
        "f: function integer(x: integer);\n"
        "f: function boolean(x: integer) = { return true; }\n");

    CHECK(analysis.diagnostics.hasErrors());
    CHECK(hasCode(analysis.diagnostics, "T012"));
}

int main() {
    return test::runAll();
}
