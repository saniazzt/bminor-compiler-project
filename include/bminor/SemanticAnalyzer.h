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
};

}  // namespace bminor

#endif  // BMINOR_SEMANTIC_ANALYZER_H
