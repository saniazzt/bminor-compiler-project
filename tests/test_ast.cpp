#include "TestHarness.h"

#include "bminor/Ast.h"
#include "bminor/AstVisitor.h"

#include <memory>

namespace {

class CountingVisitor : public bminor::AstVisitor {
public:
    void visit(bminor::Program&) override { ++programs; }
    void visit(bminor::IdentifierExpr&) override { ++identifiers; }

    int programs{0};
    int identifiers{0};
};

}  // namespace

TEST(NewNodesHaveNoTypeAnnotation) {
    bminor::IntLiteral literal;
    CHECK(!literal.typeAnnotation.has_value());

    bminor::IdentifierExpr identifier;
    CHECK(!identifier.typeAnnotation.has_value());
}

TEST(ArrayTypeNestsElementType) {
    bminor::TypeRef array;
    array.kind = bminor::TypeRef::Kind::Array;
    array.arraySize = 5;
    array.element = std::make_unique<bminor::TypeRef>();
    array.element->kind = bminor::TypeRef::Kind::Integer;

    CHECK(array.kind == bminor::TypeRef::Kind::Array);
    CHECK(array.arraySize.has_value());
    CHECK_EQ(array.arraySize.value(), std::size_t{5});
    CHECK(array.element != nullptr);
    CHECK(array.element->kind == bminor::TypeRef::Kind::Integer);
}

TEST(VisitorDispatchReachesNode) {
    bminor::Program program;
    CountingVisitor visitor;

    program.accept(visitor);

    CHECK_EQ(visitor.programs, 1);
    CHECK_EQ(visitor.identifiers, 0);
}

TEST(IdentifierExprKeepsTokenAndSpan) {
    bminor::IdentifierExpr identifier;
    identifier.token.kind = bminor::TokenKind::Identifier;
    identifier.token.lexeme = "counter";
    identifier.token.span = {{"test.bminor", 0, 1, 1}, {"test.bminor", 7, 1, 8}};
    identifier.name = "counter";
    identifier.span = identifier.token.span;

    CHECK_EQ(identifier.name, std::string{"counter"});
    CHECK_EQ(identifier.span.begin.column, 1);
    CHECK_EQ(identifier.span.end.column, 8);
}

int main() {
    return test::runAll();
}
