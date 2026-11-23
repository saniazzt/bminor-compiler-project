#include "TestHarness.h"

#include "bminor/Ast.h"
#include "bminor/Diagnostic.h"
#include "bminor/Lexer.h"
#include "bminor/Parser.h"

#include <memory>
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
    if (output.program->declarations.empty()) {
        return nullptr;
    }
    return dynamic_cast<const bminor::FunctionDecl*>(output.program->declarations[0].get());
}

}  // namespace

TEST(ParseFunctionBodyStatements) {
    auto output = parse(
        "f: function void() = { x: integer = 1; if (x > 0) { print x; } else { print 0; } }");

    CHECK(!output.diagnostics.hasErrors());
    const auto* function = firstFunction(output);
    CHECK(function != nullptr);
    if (function != nullptr) {
        CHECK(function->body != nullptr);
        CHECK_EQ(function->body->statements.size(), std::size_t{2});
        CHECK(dynamic_cast<bminor::VarDeclStmt*>(function->body->statements[0].get()) != nullptr);
        auto* ifStatement = dynamic_cast<bminor::IfStmt*>(function->body->statements[1].get());
        CHECK(ifStatement != nullptr);
        if (ifStatement != nullptr) {
            CHECK(ifStatement->elseBranch != nullptr);
        }
    }
}

TEST(ParseForLoop) {
    auto output = parse(
        "f: function void() = { for (i: integer = 0; i < 10; i++) { print i; } }");

    CHECK(!output.diagnostics.hasErrors());
    const auto* function = firstFunction(output);
    CHECK(function != nullptr);
    if (function != nullptr && function->body != nullptr) {
        CHECK_EQ(function->body->statements.size(), std::size_t{1});
        auto* loop = dynamic_cast<bminor::ForStmt*>(function->body->statements[0].get());
        CHECK(loop != nullptr);
        if (loop != nullptr) {
            CHECK(loop->init != nullptr);
            CHECK(loop->condition != nullptr);
            CHECK(loop->step != nullptr);
            CHECK(loop->body != nullptr);
        }
    }
}

TEST(ParsePrintWithMultipleValues) {
    auto output = parse("f: function void() = { print 1, \"x\", true; }");

    CHECK(!output.diagnostics.hasErrors());
    const auto* function = firstFunction(output);
    CHECK(function != nullptr);
    if (function != nullptr && function->body != nullptr) {
        auto* print = dynamic_cast<bminor::PrintStmt*>(function->body->statements[0].get());
        CHECK(print != nullptr);
        if (print != nullptr) {
            CHECK_EQ(print->values.size(), std::size_t{3});
        }
    }
}

TEST(ParseEmptyReturn) {
    auto output = parse("f: function void() = { return; }");

    CHECK(!output.diagnostics.hasErrors());
    const auto* function = firstFunction(output);
    CHECK(function != nullptr);
    if (function != nullptr && function->body != nullptr) {
        auto* returnStatement =
            dynamic_cast<bminor::ReturnStmt*>(function->body->statements[0].get());
        CHECK(returnStatement != nullptr);
        if (returnStatement != nullptr) {
            CHECK(returnStatement->value == nullptr);
        }
    }
}

TEST(ParseNestedBlocks) {
    auto output = parse("f: function void() = { { { x: integer; } } }");

    CHECK(!output.diagnostics.hasErrors());
    const auto* function = firstFunction(output);
    CHECK(function != nullptr);
    if (function != nullptr && function->body != nullptr) {
        auto* outer = dynamic_cast<bminor::BlockStmt*>(function->body->statements[0].get());
        CHECK(outer != nullptr);
        if (outer != nullptr) {
            CHECK_EQ(outer->statements.size(), std::size_t{1});
        }
    }
}

TEST(ElseBindsToNearestIf) {
    auto output = parse(
        "f: function void() = { if (a) if (b) print 1; else print 2; }");

    CHECK(!output.diagnostics.hasErrors());
    const auto* function = firstFunction(output);
    CHECK(function != nullptr);
    if (function != nullptr && function->body != nullptr) {
        auto* outer = dynamic_cast<bminor::IfStmt*>(function->body->statements[0].get());
        CHECK(outer != nullptr);
        if (outer != nullptr) {
            CHECK(outer->elseBranch == nullptr);
            auto* inner = dynamic_cast<bminor::IfStmt*>(outer->thenBranch.get());
            CHECK(inner != nullptr);
            if (inner != nullptr) {
                CHECK(inner->elseBranch != nullptr);
            }
        }
    }
}

int main() {
    return test::runAll();
}
