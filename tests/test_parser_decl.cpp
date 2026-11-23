#include "TestHarness.h"

#include "bminor/Ast.h"
#include "bminor/Diagnostic.h"
#include "bminor/Lexer.h"
#include "bminor/Parser.h"

#include <memory>
#include <string>
#include <utility>

namespace {

struct ParseOutput {
    bminor::DiagnosticEngine diagnostics;
    std::unique_ptr<bminor::Program> program;
};

ParseOutput parse(const std::string& source) {
    ParseOutput output;
    bminor::Lexer lexer(source, "test.bminor", output.diagnostics);
    bminor::Parser parser(lexer.tokenize(false), output.diagnostics);
    output.program = parser.parseProgram();
    return output;
}

}  // namespace

TEST(ParseGlobalVariableDeclaration) {
    auto output = parse("x: integer;");

    CHECK(!output.diagnostics.hasErrors());
    CHECK(output.program != nullptr);
    CHECK_EQ(output.program->declarations.size(), std::size_t{1});

    const auto* declaration =
        dynamic_cast<const bminor::VarDecl*>(output.program->declarations[0].get());
    CHECK(declaration != nullptr);
    if (declaration != nullptr) {
        CHECK_EQ(declaration->name, std::string{"x"});
        CHECK(declaration->type != nullptr);
        CHECK(declaration->type->kind == bminor::TypeRef::Kind::Integer);
        CHECK(declaration->initializer == nullptr);
    }
}

TEST(ParseArrayType) {
    auto output = parse("a: array [5] integer;");

    CHECK(!output.diagnostics.hasErrors());
    CHECK_EQ(output.program->declarations.size(), std::size_t{1});

    const auto* declaration =
        dynamic_cast<const bminor::VarDecl*>(output.program->declarations[0].get());
    CHECK(declaration != nullptr);
    if (declaration != nullptr) {
        CHECK(declaration->type->kind == bminor::TypeRef::Kind::Array);
        CHECK(declaration->type->arraySize.has_value());
        CHECK_EQ(declaration->type->arraySize.value(), std::size_t{5});
        CHECK(declaration->type->element != nullptr);
        CHECK(declaration->type->element->kind == bminor::TypeRef::Kind::Integer);
    }
}

TEST(ParseFunctionDeclarationAndParameters) {
    auto output = parse("square: function integer(x: integer) = { return x; }");

    CHECK(!output.diagnostics.hasErrors());
    CHECK_EQ(output.program->declarations.size(), std::size_t{1});

    const auto* declaration =
        dynamic_cast<const bminor::FunctionDecl*>(output.program->declarations[0].get());
    CHECK(declaration != nullptr);
    if (declaration != nullptr) {
        CHECK_EQ(declaration->name, std::string{"square"});
        CHECK(declaration->returnType->kind == bminor::TypeRef::Kind::Integer);
        CHECK_EQ(declaration->parameters.size(), std::size_t{1});
        CHECK_EQ(declaration->parameters[0]->name, std::string{"x"});
        CHECK(declaration->body != nullptr);
        CHECK(!declaration->isPrototype);
    }
}

TEST(ParseFunctionPrototype) {
    auto output = parse("f: function void();");

    CHECK(!output.diagnostics.hasErrors());
    CHECK_EQ(output.program->declarations.size(), std::size_t{1});

    const auto* declaration =
        dynamic_cast<const bminor::FunctionDecl*>(output.program->declarations[0].get());
    CHECK(declaration != nullptr);
    if (declaration != nullptr) {
        CHECK(declaration->isPrototype);
        CHECK(declaration->parameters.empty());
        CHECK(declaration->returnType->kind == bminor::TypeRef::Kind::Void);
    }
}

TEST(ParseMultipleTopLevelDeclarations) {
    auto output = parse("x: integer;\ny: boolean;\nf: function char();");

    CHECK(!output.diagnostics.hasErrors());
    CHECK_EQ(output.program->declarations.size(), std::size_t{3});
}

TEST(MissingColonProducesDiagnostic) {
    auto output = parse("x integer;");

    CHECK(output.diagnostics.hasErrors());
    CHECK_EQ(output.diagnostics.diagnostics().front().code, std::string{"P001"});
}

int main() {
    return test::runAll();
}
