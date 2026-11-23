#include "TestHarness.h"

#include "bminor/Ast.h"
#include "bminor/Diagnostic.h"
#include "bminor/Lexer.h"
#include "bminor/Parser.h"

#include <memory>
#include <sstream>
#include <string>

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

const bminor::FunctionDecl* firstFunction(const ParseOutput& output) {
    if (output.program == nullptr || output.program->declarations.empty()) {
        return nullptr;
    }
    return dynamic_cast<const bminor::FunctionDecl*>(
        output.program->declarations[0].get());
}

}  // namespace

TEST(MissingSemicolonRecoversAtNextDeclaration) {
    auto output = parse(
        "f: function void() = { x: integer = 1 y: integer = 2; }");

    CHECK(output.diagnostics.hasErrors());
    CHECK(output.program != nullptr);
    const auto* function = firstFunction(output);
    CHECK(function != nullptr);
    if (function != nullptr && function->body != nullptr) {
        CHECK_EQ(function->body->statements.size(), std::size_t{2});
    }
}

TEST(MissingClosingParenRecovers) {
    auto output = parse(
        "f: function void() = { if (x > 0 { print x; } }");

    CHECK(output.diagnostics.hasErrors());
    CHECK(output.program != nullptr);
    const auto* function = firstFunction(output);
    CHECK(function != nullptr);
    if (function != nullptr && function->body != nullptr) {
        CHECK_EQ(function->body->statements.size(), std::size_t{1});
        auto* ifStatement =
            dynamic_cast<bminor::IfStmt*>(function->body->statements[0].get());
        CHECK(ifStatement != nullptr);
        if (ifStatement != nullptr) {
            CHECK(ifStatement->thenBranch != nullptr);
        }
    }
}

TEST(StrayTokenRecoversAndKeepsFollowingStatement) {
    auto output = parse(
        "f: function void() = { ; x: integer = 1; }");

    CHECK(output.diagnostics.hasErrors());
    CHECK(output.program != nullptr);
    const auto* function = firstFunction(output);
    CHECK(function != nullptr);
    if (function != nullptr && function->body != nullptr) {
        CHECK_EQ(function->body->statements.size(), std::size_t{2});
        CHECK(dynamic_cast<bminor::VarDeclStmt*>(
                  function->body->statements[1].get()) != nullptr);
    }
}

TEST(MultipleErrorsDoNotStopParsing) {
    auto output = parse(
        "f: function void() = { x: integer = ; y: integer = 2 }");

    CHECK(output.diagnostics.diagnostics().size() >= std::size_t{2});
    CHECK(output.program != nullptr);
    const auto* function = firstFunction(output);
    CHECK(function != nullptr);
    if (function != nullptr && function->body != nullptr) {
        CHECK_EQ(function->body->statements.size(), std::size_t{2});
    }
}

TEST(MalformedFunctionBodyRecoversAtNextTopLevelDeclaration) {
    auto output = parse(
        "f: function integer( { return 1; } g: function void() = { return; }");

    CHECK(output.diagnostics.hasErrors());
    CHECK(output.program != nullptr);
    CHECK_EQ(output.program->declarations.size(), std::size_t{2});
    const auto* second = dynamic_cast<const bminor::FunctionDecl*>(
        output.program->declarations[1].get());
    CHECK(second != nullptr);
    if (second != nullptr) {
        CHECK_EQ(second->name, std::string{"g"});
    }
}

TEST(ValidCodeAfterErrorIsStillParsed) {
    auto output = parse(
        "f: function void() = { x: integer = 1 y: integer = 2; } "
        "g: function void() = { return; }");

    CHECK(output.diagnostics.hasErrors());
    CHECK(output.program != nullptr);
    CHECK_EQ(output.program->declarations.size(), std::size_t{2});
    const auto* second = dynamic_cast<const bminor::FunctionDecl*>(
        output.program->declarations[1].get());
    CHECK(second != nullptr);
    if (second != nullptr) {
        CHECK_EQ(second->name, std::string{"g"});
    }
}

TEST(DiagnosticPrinterShowsSourceLineAndCaret) {
    bminor::DiagnosticEngine diagnostics;
    diagnostics.setSource("line one\nline two\n");
    diagnostics.report(bminor::Diagnostic{
        bminor::Severity::Error,
        "P001",
        "unexpected token",
        bminor::SourceSpan{bminor::SourceLocation{"test.bminor", 9, 2, 5},
                           bminor::SourceLocation{"test.bminor", 14, 2, 10}},
    });

    std::ostringstream output;
    diagnostics.printWithSource(output);
    const std::string text = output.str();

    CHECK(text.find("test.bminor:2:5: error[P001]: unexpected token") !=
          std::string::npos);
    CHECK(text.find("line two") != std::string::npos);
    CHECK(text.find("    ^") != std::string::npos);
}

int main() {
    return test::runAll();
}
