#ifndef BMINOR_AST_PRINTER_H
#define BMINOR_AST_PRINTER_H

#include "bminor/Ast.h"
#include "bminor/AstVisitor.h"

#include <sstream>
#include <string>

namespace bminor {

class AstPrinter : public AstVisitor {
public:
    std::string print(Program& program);

    void visit(Program& node) override;
    void visit(VarDecl& node) override;
    void visit(Param& node) override;
    void visit(BlockStmt& node) override;
    void visit(FunctionDecl& node) override;
    void visit(VarDeclStmt& node) override;
    void visit(ExprStmt& node) override;
    void visit(IfStmt& node) override;
    void visit(ForStmt& node) override;
    void visit(ReturnStmt& node) override;
    void visit(PrintStmt& node) override;
    void visit(IntLiteral& node) override;
    void visit(BoolLiteral& node) override;
    void visit(CharLiteral& node) override;
    void visit(StringLiteral& node) override;
    void visit(IdentifierExpr& node) override;
    void visit(ArrayLiteral& node) override;
    void visit(UnaryExpr& node) override;
    void visit(BinaryExpr& node) override;
    void visit(TernaryExpr& node) override;
    void visit(AssignExpr& node) override;
    void visit(CallExpr& node) override;
    void visit(IndexExpr& node) override;
    void visit(PostfixExpr& node) override;
    void visit(ErrorExpr& node) override;

private:
    void writeLine(const std::string& text);
    void printExpr(const std::unique_ptr<Expr>& expression);

    std::ostringstream output_;
    int indent_{0};
};

}  // namespace bminor

#endif  // BMINOR_AST_PRINTER_H
