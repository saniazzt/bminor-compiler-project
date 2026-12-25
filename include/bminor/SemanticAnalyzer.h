#ifndef BMINOR_SEMANTIC_ANALYZER_H
#define BMINOR_SEMANTIC_ANALYZER_H

#include "bminor/Ast.h"
#include "bminor/Diagnostic.h"
#include "bminor/SymbolTable.h"

#include <cstddef>
#include <string>

namespace bminor {

class SemanticAnalyzer {
public:
    SemanticAnalyzer(Program& program, SymbolTable& symbols,
                     DiagnosticEngine& diagnostics);

    void analyze();

    [[nodiscard]] SymbolTable& symbolTable();
    [[nodiscard]] const SymbolTable& symbolTable() const;

private:
    void declareTopLevel();
    void resolveTopLevel();
    void resolveFunctionBody(FunctionDecl& declaration);
    void resolveBlock(BlockStmt& block, Scope* scope);
    void resolveStatement(Stmt& statement, Scope* scope);
    void resolveVariable(VarDecl& declaration, Scope* scope);
    Type resolveExpr(Expr& expression, Scope* scope);
    Type resolveLValue(Expr& expression, Scope* scope);
    Type resolveIndex(IndexExpr& index, Scope* scope);
    Symbol* resolveIdentifier(IdentifierExpr& expression, Scope* scope, bool read);
    void markType(Expr& expression, const Type& type);
    void emitUnusedVariables();
    Symbol* declareVariable(Scope* scope, VarDecl& declaration);
    Symbol* declareFunction(FunctionDecl& declaration);
    void scanFunctionBody(FunctionDecl& declaration, Symbol* symbol);
    void scanBlock(BlockStmt& block, Scope* scope);
    void scanStatement(Stmt& statement, Scope* scope);
    Symbol* declareInScope(Scope* scope, const Token& name, SymbolKind kind,
                           Type type, bool isDefinition);
    void checkFunctionSignature(Symbol& symbol, const FunctionDecl& declaration);
    void report(Severity severity, std::string code, std::string message,
                SourceSpan span);

    Program& program_;
    SymbolTable& symbols_;
    DiagnosticEngine& diagnostics_;
    bool analyzed_{false};
    FunctionDecl* currentFunction_{nullptr};
    Type currentReturnType_;
};

}  // namespace bminor

#endif  // BMINOR_SEMANTIC_ANALYZER_H
