#ifndef BMINOR_AST_VISITOR_H
#define BMINOR_AST_VISITOR_H

namespace bminor {

struct Program;
struct VarDecl;
struct Param;
struct BlockStmt;
struct FunctionDecl;
struct VarDeclStmt;
struct ExprStmt;
struct IfStmt;
struct ForStmt;
struct ReturnStmt;
struct PrintStmt;
struct IntLiteral;
struct BoolLiteral;
struct CharLiteral;
struct StringLiteral;
struct IdentifierExpr;
struct ArrayLiteral;
struct UnaryExpr;
struct BinaryExpr;
struct TernaryExpr;
struct AssignExpr;
struct CallExpr;
struct IndexExpr;
struct PostfixExpr;
struct ErrorExpr;

/// Visitor with no-op defaults. Passes override only the nodes they care
/// about; `AstPrinter` and `NameClassifier` override the full set.
class AstVisitor {
public:
    virtual ~AstVisitor() = default;

    virtual void visit(Program&) {}
    virtual void visit(VarDecl&) {}
    virtual void visit(Param&) {}
    virtual void visit(BlockStmt&) {}
    virtual void visit(FunctionDecl&) {}
    virtual void visit(VarDeclStmt&) {}
    virtual void visit(ExprStmt&) {}
    virtual void visit(IfStmt&) {}
    virtual void visit(ForStmt&) {}
    virtual void visit(ReturnStmt&) {}
    virtual void visit(PrintStmt&) {}
    virtual void visit(IntLiteral&) {}
    virtual void visit(BoolLiteral&) {}
    virtual void visit(CharLiteral&) {}
    virtual void visit(StringLiteral&) {}
    virtual void visit(IdentifierExpr&) {}
    virtual void visit(ArrayLiteral&) {}
    virtual void visit(UnaryExpr&) {}
    virtual void visit(BinaryExpr&) {}
    virtual void visit(TernaryExpr&) {}
    virtual void visit(AssignExpr&) {}
    virtual void visit(CallExpr&) {}
    virtual void visit(IndexExpr&) {}
    virtual void visit(PostfixExpr&) {}
    virtual void visit(ErrorExpr&) {}
};

}  // namespace bminor

#endif  // BMINOR_AST_VISITOR_H
