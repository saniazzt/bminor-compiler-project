#include "TestHarness.h"

#include "bminor/SymbolTable.h"

#include <string>

TEST(ScopesSupportLookupAndShadowing) {
    bminor::SymbolTable symbols;
    bminor::SourceSpan globalSpan{{"test.bminor", 0, 1, 1}, {"test.bminor", 100, 10, 1}};
    bminor::Scope* global = symbols.createScope(nullptr, globalSpan, "global");
    bminor::Symbol* globalX = symbols.declare(
        global, "x", bminor::SymbolKind::Variable, bminor::Type::integer(),
        bminor::SourceLocation{"test.bminor", 0, 1, 1});

    bminor::SourceSpan functionSpan{{"test.bminor", 10, 2, 1}, {"test.bminor", 80, 8, 1}};
    bminor::Scope* function = symbols.createScope(global, functionSpan, "function f");
    bminor::Symbol* parameterX = symbols.declare(
        function, "x", bminor::SymbolKind::Parameter, bminor::Type::boolean(),
        bminor::SourceLocation{"test.bminor", 12, 2, 3});

    CHECK(symbols.lookup(function, "x") == parameterX);
    CHECK(symbols.lookup(global, "x") == globalX);
    CHECK(symbols.lookupLocal(function, "x") == parameterX);
    CHECK(symbols.lookupLocal(global, "x") == globalX);
}

TEST(ScopeAtChoosesInnermostScope) {
    bminor::SymbolTable symbols;
    bminor::Scope* global = symbols.createScope(
        nullptr, {{"test.bminor", 0, 1, 1}, {"test.bminor", 100, 10, 1}}, "global");
    bminor::Scope* function = symbols.createScope(
        global, {{"test.bminor", 10, 2, 1}, {"test.bminor", 80, 8, 1}}, "function");

    CHECK(symbols.scopeAt(5) == global);
    CHECK(symbols.scopeAt(20) == function);
    CHECK(symbols.scopeAt(200) == global);
}

TEST(TokensCanBeBoundToSymbols) {
    bminor::SymbolTable symbols;
    bminor::Scope* global = symbols.createScope(
        nullptr, {{"test.bminor", 0, 1, 1}, {"test.bminor", 10, 1, 11}}, "global");
    bminor::Symbol* symbol = symbols.declare(
        global, "value", bminor::SymbolKind::Variable, bminor::Type::integer(),
        bminor::SourceLocation{"test.bminor", 0, 1, 1});

    bminor::Token token;
    token.kind = bminor::TokenKind::Identifier;
    token.lexeme = "value";
    token.index = 7;

    symbols.bindToken(token, symbol);
    CHECK(symbols.symbolForToken(token) == symbol);
}

TEST(SymbolDumpContainsKindTypeAndLocation) {
    bminor::SymbolTable symbols;
    bminor::Scope* global = symbols.createScope(
        nullptr, {{"test.bminor", 0, 1, 1}, {"test.bminor", 20, 2, 1}}, "global");
    symbols.declare(global, "count", bminor::SymbolKind::Variable,
                    bminor::Type::integer(),
                    bminor::SourceLocation{"test.bminor", 0, 1, 1});

    const std::string dump = symbols.dump();
    CHECK(dump.find("global") != std::string::npos);
    CHECK(dump.find("variable count") != std::string::npos);
    CHECK(dump.find("integer") != std::string::npos);
}

int main() {
    return test::runAll();
}
