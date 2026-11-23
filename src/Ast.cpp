#include "bminor/Ast.h"

#include "bminor/AstVisitor.h"

namespace bminor {

#define BMINOR_ACCEPT(Type) \
    void Type::accept(AstVisitor& visitor) { visitor.visit(*this); }

BMINOR_ACCEPT(Program)
BMINOR_ACCEPT(VarDecl)
BMINOR_ACCEPT(Param)
BMINOR_ACCEPT(BlockStmt)
BMINOR_ACCEPT(FunctionDecl)
BMINOR_ACCEPT(VarDeclStmt)
BMINOR_ACCEPT(ExprStmt)
BMINOR_ACCEPT(IfStmt)
BMINOR_ACCEPT(ForStmt)
BMINOR_ACCEPT(ReturnStmt)
BMINOR_ACCEPT(PrintStmt)
BMINOR_ACCEPT(IntLiteral)
BMINOR_ACCEPT(BoolLiteral)
BMINOR_ACCEPT(CharLiteral)
BMINOR_ACCEPT(StringLiteral)
BMINOR_ACCEPT(IdentifierExpr)
BMINOR_ACCEPT(ArrayLiteral)
BMINOR_ACCEPT(UnaryExpr)
BMINOR_ACCEPT(BinaryExpr)
BMINOR_ACCEPT(TernaryExpr)
BMINOR_ACCEPT(AssignExpr)
BMINOR_ACCEPT(CallExpr)
BMINOR_ACCEPT(IndexExpr)
BMINOR_ACCEPT(PostfixExpr)
BMINOR_ACCEPT(ErrorExpr)

#undef BMINOR_ACCEPT

}  // namespace bminor
