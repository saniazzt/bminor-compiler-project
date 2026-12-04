#include "TestHarness.h"

#include "bminor/Ast.h"
#include "bminor/Diagnostic.h"
#include "bminor/Highlight.h"
#include "bminor/Lexer.h"
#include "bminor/Parser.h"
#include "bminor/Token.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace {

struct Analysis {
    bminor::DiagnosticEngine diagnostics;
    std::vector<bminor::Token> tokens;
    std::unique_ptr<bminor::Program> program;
    std::vector<bminor::HighlightClass> classes;
};

Analysis analyse(const std::string& source) {
    Analysis result;
    bminor::Lexer lexer(source, "test.bminor", result.diagnostics);
    result.tokens = lexer.tokenize(true);
    bminor::Parser parser(result.tokens, result.diagnostics);
    result.program = parser.parseProgram();
    if (result.program) {
        result.classes = bminor::computeHighlightClasses(*result.program, result.tokens);
    }
    return result;
}

std::size_t tokenIndex(const std::vector<bminor::Token>& tokens, const std::string& lexeme,
                       std::size_t occurrence = 0) {
    std::size_t seen = 0;
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        if (tokens[i].lexeme == lexeme) {
            if (seen == occurrence) {
                return i;
            }
            ++seen;
        }
    }
    return tokens.size();
}

}  // namespace

TEST(FunctionDeclarationAndCallAreFunctions) {
    auto result = analyse(
        "foo: function integer(x: integer) = { return x; }\n"
        "main: function void() = { y: integer = foo(2); }\n");

    CHECK(!result.diagnostics.hasErrors());
    const std::size_t declaration = tokenIndex(result.tokens, "foo", 0);
    const std::size_t call = tokenIndex(result.tokens, "foo", 1);
    CHECK(declaration < result.classes.size());
    CHECK(call < result.classes.size());
    CHECK(result.classes[declaration] == bminor::HighlightClass::Function);
    CHECK(result.classes[call] == bminor::HighlightClass::Function);
}

TEST(VariablesParametersAndLaterUsesAreVariables) {
    auto result = analyse(
        "global: integer = 1;\n"
        "foo: function integer(x: integer) = {\n"
        "  local: integer = x;\n"
        "  return local + global;\n"
        "}\n");

    CHECK(!result.diagnostics.hasErrors());
    for (const std::string& name : {"global", "x", "local"}) {
        const std::size_t index = tokenIndex(result.tokens, name, 0);
        CHECK(index < result.classes.size());
        CHECK(result.classes[index] == bminor::HighlightClass::Variable);
    }

    const std::size_t globalUse = tokenIndex(result.tokens, "global", 1);
    CHECK(globalUse < result.classes.size());
    CHECK(result.classes[globalUse] == bminor::HighlightClass::Variable);
}

TEST(KeywordsAndTypesUseTheirOwnClasses) {
    auto result = analyse("x: integer = 1;");

    const std::size_t type = tokenIndex(result.tokens, "integer");
    const std::size_t number = tokenIndex(result.tokens, "1");
    CHECK(result.classes[type] == bminor::HighlightClass::Type);
    CHECK(result.classes[number] == bminor::HighlightClass::Number);
}

int main() {
    return test::runAll();
}
