#include "bminor/SemanticAnalyzer.h"

#include "bminor/Type.h"

#include <utility>

namespace bminor {

SemanticAnalyzer::SemanticAnalyzer(Program& program, SymbolTable& symbols,
                                   DiagnosticEngine& diagnostics)
    : program_(program), symbols_(symbols), diagnostics_(diagnostics) {}

void SemanticAnalyzer::analyze() {
    if (analyzed_) {
        return;
    }
    analyzed_ = true;

    symbols_.createScope(nullptr, program_.span, "global");
    declareTopLevel();
}

SymbolTable& SemanticAnalyzer::symbolTable() {
    return symbols_;
}

const SymbolTable& SemanticAnalyzer::symbolTable() const {
    return symbols_;
}

void SemanticAnalyzer::declareTopLevel() {
    Scope* global = symbols_.globalScope();

    for (const auto& declaration : program_.declarations) {
        if (auto* variable = dynamic_cast<VarDecl*>(declaration.get())) {
            declareVariable(global, *variable);
        } else if (auto* function = dynamic_cast<FunctionDecl*>(declaration.get())) {
            declareFunction(*function);
        }
    }

    // Bodies are scanned only after all top-level names exist, which makes
    // forward references and prototypes visible everywhere.
    for (const auto& declaration : program_.declarations) {
        if (auto* function = dynamic_cast<FunctionDecl*>(declaration.get())) {
            if (function->body) {
                scanFunctionBody(*function, function->symbol);
            }
        }
    }
}

Symbol* SemanticAnalyzer::declareVariable(Scope* scope, VarDecl& declaration) {
    const Type type = declaration.type ? Type::from(*declaration.type) : Type::error();
    Symbol* symbol = declareInScope(scope, declaration.nameToken,
                                    SymbolKind::Variable, type, true);
    symbol->type = type;
    symbol->isInitialized = declaration.initializer != nullptr || type.isArray();
    declaration.symbol = symbol;
    return symbol;
}

Symbol* SemanticAnalyzer::declareFunction(FunctionDecl& declaration) {
    Scope* global = symbols_.globalScope();
    const Type returnType = declaration.returnType
                                ? Type::from(*declaration.returnType)
                                : Type::error();

    Symbol* existing = symbols_.lookupLocal(global, declaration.name);
    if (existing != nullptr && existing->kind == SymbolKind::Function) {
        const bool newIsDefinition = !declaration.isPrototype;
        if (existing->isDefinition && newIsDefinition) {
            report(Severity::Error, "U003",
                   "duplicate declaration of function '" + declaration.name + "'",
                   declaration.nameToken.span);
        } else {
            checkFunctionSignature(*existing, declaration);
            if (newIsDefinition) {
                existing->isDefinition = true;
                existing->definition = declaration.nameToken.span.begin;
            }
        }
        existing->returnType = returnType;
        existing->hasReturnType = true;
        declaration.symbol = existing;
        return existing;
    }

    Symbol* symbol = declareInScope(global, declaration.nameToken, SymbolKind::Function,
                                    returnType, !declaration.isPrototype);
    symbol->returnType = returnType;
    symbol->hasReturnType = true;
    symbol->isInitialized = true;
    symbol->isDefinition = !declaration.isPrototype;
    for (const auto& parameter : declaration.parameters) {
        symbol->parameterTypes.push_back(
            parameter->type ? Type::from(*parameter->type) : Type::error());
    }
    declaration.symbol = symbol;
    return symbol;
}

void SemanticAnalyzer::checkFunctionSignature(Symbol& symbol,
                                              const FunctionDecl& declaration) {
    if (symbol.parameterTypes.size() != declaration.parameters.size()) {
        report(Severity::Error, "T012",
               "function prototype and definition have different parameter counts",
               declaration.nameToken.span);
        return;
    }

    for (std::size_t i = 0; i < declaration.parameters.size(); ++i) {
        const Type parameterType = declaration.parameters[i]->type
                                       ? Type::from(*declaration.parameters[i]->type)
                                       : Type::error();
        if (symbol.parameterTypes[i] != parameterType) {
            report(Severity::Error, "T012",
                   "function prototype and definition have different parameter types",
                   declaration.parameters[i]->span);
            return;
        }
    }

    const Type returnType = declaration.returnType
                                ? Type::from(*declaration.returnType)
                                : Type::error();
    if (symbol.hasReturnType && symbol.returnType != returnType) {
        report(Severity::Error, "T012",
               "function prototype and definition have different return types",
               declaration.span);
    }
}

void SemanticAnalyzer::scanFunctionBody(FunctionDecl& declaration, Symbol* symbol) {
    (void)symbol;
    if (!declaration.body) {
        return;
    }

    Scope* functionScope = symbols_.createScope(
        symbols_.globalScope(), declaration.body->span,
        "function " + declaration.name);

    for (const auto& parameter : declaration.parameters) {
        const Type parameterType =
            parameter->type ? Type::from(*parameter->type) : Type::error();
        Symbol* parameterSymbol =
            declareInScope(functionScope, parameter->nameToken, SymbolKind::Parameter,
                           parameterType, true);
        parameterSymbol->isInitialized = true;
        parameter->symbol = parameterSymbol;
    }

    scanBlock(*declaration.body, functionScope);
}

void SemanticAnalyzer::scanBlock(BlockStmt& block, Scope* scope) {
    Scope* blockScope = symbols_.createScope(scope, block.span, "block");
    for (const auto& statement : block.statements) {
        scanStatement(*statement, blockScope);
    }
}

void SemanticAnalyzer::scanStatement(Stmt& statement, Scope* scope) {
    if (auto* block = dynamic_cast<BlockStmt*>(&statement)) {
        scanBlock(*block, scope);
        return;
    }
    if (auto* declaration = dynamic_cast<VarDeclStmt*>(&statement)) {
        if (declaration->declaration) {
            declareVariable(scope, *declaration->declaration);
        }
        return;
    }
    if (auto* ifStatement = dynamic_cast<IfStmt*>(&statement)) {
        if (ifStatement->thenBranch) {
            scanStatement(*ifStatement->thenBranch, scope);
        }
        if (ifStatement->elseBranch) {
            scanStatement(*ifStatement->elseBranch, scope);
        }
        return;
    }
    if (auto* forStatement = dynamic_cast<ForStmt*>(&statement)) {
        Scope* forScope = symbols_.createScope(scope, forStatement->span, "for");
        if (forStatement->init) {
            scanStatement(*forStatement->init, forScope);
        }
        if (forStatement->body) {
            scanStatement(*forStatement->body, forScope);
        }
        return;
    }
}

Symbol* SemanticAnalyzer::declareInScope(Scope* scope, const Token& name,
                                         SymbolKind kind, Type type,
                                         bool isDefinition) {
    if (scope == nullptr) {
        scope = symbols_.globalScope();
    }

    Symbol* existing = symbols_.lookupLocal(scope, name.lexeme);
    if (existing != nullptr) {
        report(Severity::Error, "U003",
               "duplicate declaration of '" + name.lexeme + "'", name.span);
    } else if (scope->parent != nullptr &&
               symbols_.lookup(scope->parent, name.lexeme) != nullptr) {
        report(Severity::Warning, "U004",
               "declaration of '" + name.lexeme + "' shadows an outer declaration",
               name.span);
    }

    Symbol* symbol = symbols_.declare(scope, name.lexeme, kind, std::move(type),
                                      name.span.begin);
    symbol->isDefinition = isDefinition;
    return symbol;
}

void SemanticAnalyzer::report(Severity severity, std::string code,
                              std::string message, SourceSpan span) {
    diagnostics_.report(
        Diagnostic{severity, std::move(code), std::move(message), std::move(span)});
}

}  // namespace bminor
