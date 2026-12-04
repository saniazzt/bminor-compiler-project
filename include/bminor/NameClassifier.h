#ifndef BMINOR_NAME_CLASSIFIER_H
#define BMINOR_NAME_CLASSIFIER_H

#include "bminor/Ast.h"
#include "bminor/AstVisitor.h"
#include "bminor/Highlight.h"

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace bminor {

/// Walks the AST and classifies identifier tokens as variables or functions.
/// It maintains a small scope stack for shadowing and parameter resolution;
/// it is not a full semantic analyser and does not perform type checking.
class NameClassifier : public AstVisitor {
public:
    [[nodiscard]] std::vector<HighlightClass> classify(Program& program,
                                                       std::size_t tokenCount);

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
    void pushScope();
    void popScope();
    void declare(const Token& token, HighlightClass highlightClass);
    void mark(const Token& token, HighlightClass highlightClass);
    [[nodiscard]] HighlightClass lookup(const std::string& name) const;

    std::vector<HighlightClass> classes_;
    std::vector<std::unordered_map<std::string, HighlightClass>> scopes_;
};

}  // namespace bminor

#endif  // BMINOR_NAME_CLASSIFIER_H
