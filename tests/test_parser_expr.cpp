#include "TestHarness.h"

#include "bminor/Ast.h"
#include "bminor/Diagnostic.h"
#include "bminor/Lexer.h"
#include "bminor/Parser.h"

#include <memory>
#include <string>

namespace {

std::unique_ptr<bminor::Expr> initializer(const std::string& source,
                                          bminor::DiagnosticEngine& diagnostics) {
    bminor::Lexer lexer(source, "test.bminor", diagnostics);
    bminor::Parser parser(lexer.tokenize(false), diagnostics);
    auto program = parser.parseProgram();
    if (program->declarations.empty()) {
        return nullptr;
    }
    auto* declaration = dynamic_cast<bminor::VarDecl*>(program->declarations[0].get());
    if (declaration == nullptr) {
        return nullptr;
    }
    return std::move(declaration->initializer);
}

}  // namespace

TEST(MultiplicationBindsTighterThanAddition) {
    bminor::DiagnosticEngine diagnostics;
    auto expression = initializer("x: integer = 1 + 2 * 3;", diagnostics);

    CHECK(expression != nullptr);
    auto* addition = dynamic_cast<bminor::BinaryExpr*>(expression.get());
    CHECK(addition != nullptr);
    if (addition != nullptr) {
        CHECK(addition->op == bminor::TokenKind::Plus);
        auto* multiplication = dynamic_cast<bminor::BinaryExpr*>(addition->right.get());
        CHECK(multiplication != nullptr);
        if (multiplication != nullptr) {
            CHECK(multiplication->op == bminor::TokenKind::Star);
        }
    }
}

TEST(ParenthesesOverridePrecedence) {
    bminor::DiagnosticEngine diagnostics;
    auto expression = initializer("x: integer = (1 + 2) * 3;", diagnostics);

    auto* multiplication = dynamic_cast<bminor::BinaryExpr*>(expression.get());
    CHECK(multiplication != nullptr);
    if (multiplication != nullptr) {
        CHECK(multiplication->op == bminor::TokenKind::Star);
        auto* addition = dynamic_cast<bminor::BinaryExpr*>(multiplication->left.get());
        CHECK(addition != nullptr);
        if (addition != nullptr) {
            CHECK(addition->op == bminor::TokenKind::Plus);
        }
    }
}

TEST(ExponentiationIsRightAssociative) {
    bminor::DiagnosticEngine diagnostics;
    auto expression = initializer("x: integer = 2 ^ 3 ^ 2;", diagnostics);

    auto* outer = dynamic_cast<bminor::BinaryExpr*>(expression.get());
    CHECK(outer != nullptr);
    if (outer != nullptr) {
        CHECK(outer->op == bminor::TokenKind::Caret);
        auto* inner = dynamic_cast<bminor::BinaryExpr*>(outer->right.get());
        CHECK(inner != nullptr);
        if (inner != nullptr) {
            CHECK(inner->op == bminor::TokenKind::Caret);
        }
    }
}

TEST(AssignmentIsRightAssociative) {
    bminor::DiagnosticEngine diagnostics;
    auto expression = initializer("x: integer = a = b = 3;", diagnostics);

    auto* outer = dynamic_cast<bminor::AssignExpr*>(expression.get());
    CHECK(outer != nullptr);
    if (outer != nullptr) {
        CHECK(outer->op == bminor::TokenKind::Assign);
        auto* inner = dynamic_cast<bminor::AssignExpr*>(outer->value.get());
        CHECK(inner != nullptr);
    }
}

TEST(ParseCallWithArguments) {
    bminor::DiagnosticEngine diagnostics;
    auto expression = initializer("x: integer = f(a, b);", diagnostics);

    auto* call = dynamic_cast<bminor::CallExpr*>(expression.get());
    CHECK(call != nullptr);
    if (call != nullptr) {
        CHECK_EQ(call->arguments.size(), std::size_t{2});
        auto* callee = dynamic_cast<bminor::IdentifierExpr*>(call->callee.get());
        CHECK(callee != nullptr);
        if (callee != nullptr) {
            CHECK_EQ(callee->name, std::string{"f"});
        }
    }
}

TEST(ParseIndexAndPostfixIncrement) {
    bminor::DiagnosticEngine diagnostics;
    auto expression = initializer("x: integer = a[0]++;", diagnostics);

    auto* postfix = dynamic_cast<bminor::PostfixExpr*>(expression.get());
    CHECK(postfix != nullptr);
    if (postfix != nullptr) {
        CHECK(postfix->op == bminor::TokenKind::PlusPlus);
        auto* index = dynamic_cast<bminor::IndexExpr*>(postfix->operand.get());
        CHECK(index != nullptr);
    }
}

TEST(ParseTernaryExpression) {
    bminor::DiagnosticEngine diagnostics;
    auto expression = initializer("x: integer = c ? 1 : 2;", diagnostics);

    auto* ternary = dynamic_cast<bminor::TernaryExpr*>(expression.get());
    CHECK(ternary != nullptr);
}

TEST(ParseBooleanAndArrayLiterals) {
    bminor::DiagnosticEngine diagnostics;
    auto boolean = initializer("x: boolean = true;", diagnostics);
    CHECK(dynamic_cast<bminor::BoolLiteral*>(boolean.get()) != nullptr);

    auto array = initializer("x: integer = {1, 2, 3};", diagnostics);
    auto* literal = dynamic_cast<bminor::ArrayLiteral*>(array.get());
    CHECK(literal != nullptr);
    if (literal != nullptr) {
        CHECK_EQ(literal->elements.size(), std::size_t{3});
    }
}

int main() {
    return test::runAll();
}
