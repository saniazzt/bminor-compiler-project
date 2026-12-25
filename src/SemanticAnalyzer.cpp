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
    resolveTopLevel();
    emitUnusedVariables();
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
    symbols_.bindToken(declaration.nameToken, symbol);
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
        symbols_.bindToken(declaration.nameToken, existing);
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
    symbols_.bindToken(declaration.nameToken, symbol);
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
    declaration.scope = functionScope;

    for (const auto& parameter : declaration.parameters) {
        const Type parameterType =
            parameter->type ? Type::from(*parameter->type) : Type::error();
        if (parameterType.isVoid()) {
            report(Severity::Error, "T010", "a parameter cannot have type void",
                   parameter->span);
        }
        Symbol* parameterSymbol =
            declareInScope(functionScope, parameter->nameToken, SymbolKind::Parameter,
                           parameterType, true);
        parameterSymbol->isInitialized = true;
        parameter->symbol = parameterSymbol;
        symbols_.bindToken(parameter->nameToken, parameterSymbol);
    }

    scanBlock(*declaration.body, functionScope);
}

void SemanticAnalyzer::scanBlock(BlockStmt& block, Scope* scope) {
    Scope* blockScope = symbols_.createScope(scope, block.span, "block");
    block.scope = blockScope;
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
        forStatement->scope = forScope;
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

void SemanticAnalyzer::resolveTopLevel() {
    Scope* global = symbols_.globalScope();

    for (const auto& declaration : program_.declarations) {
        if (auto* variable = dynamic_cast<VarDecl*>(declaration.get())) {
            resolveVariable(*variable, global);
        } else if (auto* function = dynamic_cast<FunctionDecl*>(declaration.get())) {
            if (function->body) {
                resolveFunctionBody(*function);
            }
        }
    }
}

void SemanticAnalyzer::resolveFunctionBody(FunctionDecl& declaration) {
    if (!declaration.body) {
        return;
    }

    currentFunction_ = &declaration;
    currentReturnType_ = declaration.symbol ? declaration.symbol->returnType
                                            : Type::error();
    Scope* scope = declaration.scope ? declaration.scope : symbols_.globalScope();
    resolveBlock(*declaration.body, scope);
    currentFunction_ = nullptr;
    currentReturnType_ = Type::error();
}

void SemanticAnalyzer::resolveBlock(BlockStmt& block, Scope* scope) {
    Scope* blockScope = block.scope;
    if (blockScope == nullptr) {
        blockScope = symbols_.createScope(scope, block.span, "block");
        block.scope = blockScope;
    }

    for (const auto& statement : block.statements) {
        resolveStatement(*statement, blockScope);
    }
}

void SemanticAnalyzer::resolveStatement(Stmt& statement, Scope* scope) {
    if (auto* block = dynamic_cast<BlockStmt*>(&statement)) {
        resolveBlock(*block, scope);
        return;
    }
    if (auto* declaration = dynamic_cast<VarDeclStmt*>(&statement)) {
        if (declaration->declaration) {
            resolveVariable(*declaration->declaration, scope);
        }
        return;
    }
    if (auto* expressionStatement = dynamic_cast<ExprStmt*>(&statement)) {
        if (expressionStatement->expression) {
            resolveExpr(*expressionStatement->expression, scope);
        }
        return;
    }
    if (auto* ifStatement = dynamic_cast<IfStmt*>(&statement)) {
        if (ifStatement->condition) {
            const Type conditionType = resolveExpr(*ifStatement->condition, scope);
            if (!conditionType.isError() && conditionType != Type::boolean()) {
                report(Severity::Error, "T006",
                       "if condition must be boolean",
                       ifStatement->condition->span);
            }
        }
        if (ifStatement->thenBranch) {
            resolveStatement(*ifStatement->thenBranch, scope);
        }
        if (ifStatement->elseBranch) {
            resolveStatement(*ifStatement->elseBranch, scope);
        }
        return;
    }
    if (auto* forStatement = dynamic_cast<ForStmt*>(&statement)) {
        Scope* forScope = forStatement->scope ? forStatement->scope : scope;
        if (forStatement->init) {
            resolveStatement(*forStatement->init, forScope);
        }
        if (forStatement->condition) {
            const Type conditionType = resolveExpr(*forStatement->condition, forScope);
            if (!conditionType.isError() && conditionType != Type::boolean()) {
                report(Severity::Error, "T006",
                       "for condition must be boolean",
                       forStatement->condition->span);
            }
        }
        if (forStatement->step) {
            resolveExpr(*forStatement->step, forScope);
        }
        if (forStatement->body) {
            resolveStatement(*forStatement->body, forScope);
        }
        return;
    }
    if (auto* returnStatement = dynamic_cast<ReturnStmt*>(&statement)) {
        const Type returnType =
            returnStatement->value ? resolveExpr(*returnStatement->value, scope)
                                   : Type::voidType();
        if (!currentReturnType_.isError()) {
            if (currentReturnType_.isVoid()) {
                if (returnStatement->value) {
                    report(Severity::Error, "T005",
                           "void function cannot return a value",
                           returnStatement->span);
                }
            } else if (!returnStatement->value) {
                report(Severity::Error, "T005",
                       "missing return value in function returning " +
                           currentReturnType_.toString(),
                       returnStatement->span);
            } else if (!returnType.isError() && returnType != currentReturnType_) {
                report(Severity::Error, "T005",
                       "return type mismatch: expected " +
                           currentReturnType_.toString() + ", found " +
                           returnType.toString(),
                       returnStatement->span);
            }
        }
        return;
    }
    if (auto* printStatement = dynamic_cast<PrintStmt*>(&statement)) {
        for (const auto& value : printStatement->values) {
            resolveExpr(*value, scope);
        }
        return;
    }
}

void SemanticAnalyzer::resolveVariable(VarDecl& declaration, Scope* scope) {
    Symbol* symbol = declaration.symbol;
    const Type declaredType = symbol ? symbol->type : Type::error();

    if (!declaredType.isError() && declaredType.isVoid()) {
        report(Severity::Error, "T010", "a variable cannot have type void",
               declaration.nameToken.span);
    }

    if (declaration.initializer) {
        const Type initializerType = resolveExpr(*declaration.initializer, scope);
        if (!declaredType.isError() && !initializerType.isError()) {
            if (declaredType.isArray() && initializerType.isArray() &&
                declaredType.arraySize && initializerType.arraySize &&
                declaredType.arraySize != initializerType.arraySize) {
                report(Severity::Error, "T011",
                       "array initializer has " +
                           std::to_string(*initializerType.arraySize) +
                           " elements, expected " +
                           std::to_string(*declaredType.arraySize),
                       declaration.initializer->span);
            } else if (declaredType != initializerType) {
                report(Severity::Error, "T001",
                       "cannot initialize " + declaredType.toString() + " with " +
                           initializerType.toString(),
                       declaration.initializer->span);
            }
        }
    }

    if (symbol != nullptr) {
        symbol->isInitialized = declaration.initializer != nullptr || symbol->type.isArray();
    }
}

Type SemanticAnalyzer::resolveExpr(Expr& expression, Scope* scope) {
    Type type = Type::error();

    if (auto* identifier = dynamic_cast<IdentifierExpr*>(&expression)) {
        Symbol* symbol = resolveIdentifier(*identifier, scope, true);
        type = symbol ? symbol->type : Type::error();
    } else if (dynamic_cast<IntLiteral*>(&expression)) {
        type = Type::integer();
    } else if (dynamic_cast<BoolLiteral*>(&expression)) {
        type = Type::boolean();
    } else if (dynamic_cast<CharLiteral*>(&expression)) {
        type = Type::charType();
    } else if (dynamic_cast<StringLiteral*>(&expression)) {
        type = Type::string();
    } else if (auto* arrayLiteral = dynamic_cast<ArrayLiteral*>(&expression)) {
        Type elementType = Type::error();
        bool first = true;
        for (const auto& element : arrayLiteral->elements) {
            const Type current = resolveExpr(*element, scope);
            if (first) {
                elementType = current;
                first = false;
            } else if (!elementType.isError() && !current.isError() &&
                       current != elementType) {
                report(Severity::Error, "T001",
                       "array literal elements must have the same type", element->span);
            }
        }
        if (!arrayLiteral->elements.empty()) {
            type = Type::arrayOf(elementType, arrayLiteral->elements.size());
        }
    } else if (auto* unary = dynamic_cast<UnaryExpr*>(&expression)) {
        const Type operandType =
            unary->operand ? resolveExpr(*unary->operand, scope) : Type::error();
        if (!operandType.isError()) {
            if (unary->op == TokenKind::Minus || unary->op == TokenKind::Plus) {
                if (operandType == Type::integer()) {
                    type = Type::integer();
                } else {
                    report(Severity::Error, "T003",
                           "unary arithmetic operator requires an integer operand",
                           expression.span);
                }
            } else if (unary->op == TokenKind::Bang) {
                if (operandType == Type::boolean()) {
                    type = Type::boolean();
                } else {
                    report(Severity::Error, "T003",
                           "logical negation requires a boolean operand",
                           expression.span);
                }
            }
        }
    } else if (auto* binary = dynamic_cast<BinaryExpr*>(&expression)) {
        const Type leftType =
            binary->left ? resolveExpr(*binary->left, scope) : Type::error();
        const Type rightType =
            binary->right ? resolveExpr(*binary->right, scope) : Type::error();
        if (!leftType.isError() && !rightType.isError()) {
            switch (binary->op) {
                case TokenKind::Plus:
                case TokenKind::Minus:
                case TokenKind::Star:
                case TokenKind::Slash:
                case TokenKind::Percent:
                case TokenKind::Caret:
                    if (leftType == Type::integer() && rightType == Type::integer()) {
                        type = Type::integer();
                    } else {
                        report(Severity::Error, "T002",
                               "arithmetic operators require integer operands",
                               expression.span);
                    }
                    break;
                case TokenKind::AmpAmp:
                case TokenKind::PipePipe:
                    if (leftType == Type::boolean() && rightType == Type::boolean()) {
                        type = Type::boolean();
                    } else {
                        report(Severity::Error, "T002",
                               "logical operators require boolean operands",
                               expression.span);
                    }
                    break;
                case TokenKind::Less:
                case TokenKind::LessEqual:
                case TokenKind::Greater:
                case TokenKind::GreaterEqual:
                case TokenKind::EqualEqual:
                case TokenKind::NotEqual:
                    if (leftType == rightType && !leftType.isVoid()) {
                        type = Type::boolean();
                    } else {
                        report(Severity::Error, "T002",
                               "comparison operands must have the same type",
                               expression.span);
                    }
                    break;
                default:
                    break;
            }
        }
    } else if (auto* ternary = dynamic_cast<TernaryExpr*>(&expression)) {
        const Type conditionType =
            ternary->condition ? resolveExpr(*ternary->condition, scope) : Type::error();
        const Type thenType =
            ternary->thenValue ? resolveExpr(*ternary->thenValue, scope) : Type::error();
        const Type elseType =
            ternary->elseValue ? resolveExpr(*ternary->elseValue, scope) : Type::error();
        if (!conditionType.isError() && conditionType != Type::boolean()) {
            report(Severity::Error, "T006",
                   "conditional expression condition must be boolean", ternary->condition
                       ? ternary->condition->span
                       : expression.span);
        }
        if (!thenType.isError() && !elseType.isError()) {
            if (thenType == elseType) {
                type = thenType;
            } else {
                report(Severity::Error, "T004",
                       "conditional expression branches must have the same type",
                       expression.span);
            }
        }
    } else if (auto* assignment = dynamic_cast<AssignExpr*>(&expression)) {
        const Type targetType =
            assignment->target ? resolveLValue(*assignment->target, scope) : Type::error();
        const Type valueType =
            assignment->value ? resolveExpr(*assignment->value, scope) : Type::error();
        if (!targetType.isError() && !valueType.isError()) {
            if (assignment->op == TokenKind::Assign) {
                if (targetType == valueType) {
                    type = targetType;
                } else {
                    report(Severity::Error, "T001",
                           "cannot assign " + valueType.toString() + " to " +
                               targetType.toString(),
                           expression.span);
                }
            } else if (targetType == Type::integer() && valueType == Type::integer()) {
                type = Type::integer();
            } else {
                report(Severity::Error, "T002",
                       "compound assignment requires integer operands",
                       expression.span);
            }
        }
    } else if (auto* call = dynamic_cast<CallExpr*>(&expression)) {
        Type calleeType = Type::error();
        if (call->callee) {
            calleeType = resolveExpr(*call->callee, scope);
        }

        std::vector<Type> argumentTypes;
        argumentTypes.reserve(call->arguments.size());
        for (const auto& argument : call->arguments) {
            argumentTypes.push_back(resolveExpr(*argument, scope));
        }

        Symbol* functionSymbol = nullptr;
        if (auto* calleeIdentifier = dynamic_cast<IdentifierExpr*>(call->callee.get())) {
            functionSymbol = calleeIdentifier->symbol;
        }

        if (functionSymbol == nullptr) {
            if (!calleeType.isError()) {
                report(Severity::Error, "T015", "called expression is not a function",
                       call->span);
            }
        } else if (functionSymbol->kind != SymbolKind::Function) {
            report(Severity::Error, "T015",
                   "'" + functionSymbol->name + "' is not a function", call->span);
        } else {
            if (argumentTypes.size() != functionSymbol->parameterTypes.size()) {
                report(Severity::Error, "T013",
                       "function '" + functionSymbol->name + "' expects " +
                           std::to_string(functionSymbol->parameterTypes.size()) +
                           " argument(s), found " +
                           std::to_string(argumentTypes.size()),
                       call->span);
            } else {
                for (std::size_t i = 0; i < argumentTypes.size(); ++i) {
                    if (!argumentTypes[i].isError() &&
                        argumentTypes[i] != functionSymbol->parameterTypes[i]) {
                        report(Severity::Error, "T014",
                               "argument " + std::to_string(i + 1) +
                                   " of '" + functionSymbol->name + "' has type " +
                                   argumentTypes[i].toString() + ", expected " +
                                   functionSymbol->parameterTypes[i].toString(),
                               call->arguments[i]->span);
                    }
                }
            }
            if (functionSymbol->hasReturnType) {
                type = functionSymbol->returnType;
            }
        }
    } else if (auto* index = dynamic_cast<IndexExpr*>(&expression)) {
        type = resolveIndex(*index, scope);
    } else if (auto* postfix = dynamic_cast<PostfixExpr*>(&expression)) {
        const Type operandType =
            postfix->operand ? resolveLValue(*postfix->operand, scope) : Type::error();
        if (auto* identifier = dynamic_cast<IdentifierExpr*>(postfix->operand.get())) {
            if (identifier->symbol != nullptr) {
                identifier->symbol->isUsed = true;
            }
        }
        if (!operandType.isError()) {
            if (operandType == Type::integer()) {
                type = Type::integer();
            } else {
                report(Severity::Error, "T002",
                       "increment and decrement require an integer operand",
                       expression.span);
            }
        }
    }

    markType(expression, type);
    return type;
}

Type SemanticAnalyzer::resolveLValue(Expr& expression, Scope* scope) {
    if (auto* identifier = dynamic_cast<IdentifierExpr*>(&expression)) {
        Symbol* symbol = resolveIdentifier(*identifier, scope, false);
        const Type type = symbol ? symbol->type : Type::error();
        markType(expression, type);
        return type;
    }

    if (auto* index = dynamic_cast<IndexExpr*>(&expression)) {
        const Type result = resolveIndex(*index, scope);
        markType(expression, result);
        return result;
    }

    report(Severity::Error, "T009", "expression is not assignable", expression.span);
    return Type::error();
}

Type SemanticAnalyzer::resolveIndex(IndexExpr& index, Scope* scope) {
    const Type baseType = index.base ? resolveExpr(*index.base, scope) : Type::error();
    const Type indexType = index.index ? resolveExpr(*index.index, scope) : Type::error();
    if (baseType.isError()) {
        return Type::error();
    }
    if (!baseType.isArray()) {
        report(Severity::Error, "T008", "indexing requires an array value", index.span);
        return Type::error();
    }
    if (!indexType.isError() && indexType != Type::integer()) {
        report(Severity::Error, "T007", "array index must be an integer",
               index.index ? index.index->span : index.span);
        return Type::error();
    }
    return baseType.element ? *baseType.element : Type::error();
}

Symbol* SemanticAnalyzer::resolveIdentifier(IdentifierExpr& expression, Scope* scope,
                                          bool read) {
    Symbol* symbol = symbols_.lookup(scope, expression.name);
    if (symbol == nullptr) {
        report(Severity::Error, "U001",
               "undefined symbol '" + expression.name + "'", expression.span);
        return nullptr;
    }

    symbols_.bindToken(expression.token, symbol);
    symbol->references.push_back(expression.token.span.begin);
    expression.symbol = symbol;

    if (read) {
        symbol->isUsed = true;
        if (!symbol->isInitialized && symbol->kind != SymbolKind::Function) {
            report(Severity::Warning, "U002",
                   "use of uninitialized variable '" + expression.name + "'",
                   expression.span);
        }
    } else {
        symbol->isInitialized = true;
    }

    return symbol;
}

void SemanticAnalyzer::markType(Expr& expression, const Type& type) {
    auto annotation = toTypeRef(type, expression.span);
    if (annotation) {
        expression.typeAnnotation = std::move(*annotation);
    } else {
        expression.typeAnnotation.reset();
    }
}

void SemanticAnalyzer::emitUnusedVariables() {
    for (const auto& symbol : symbols_.symbols()) {
        if ((symbol->kind == SymbolKind::Variable ||
             symbol->kind == SymbolKind::Parameter) &&
            !symbol->isUsed) {
            report(Severity::Info, "U005", "unused variable '" + symbol->name + "'",
                   symbol->definition == SourceLocation{}
                       ? program_.span
                       : SourceSpan{symbol->definition, symbol->definition});
        }
    }
}

void SemanticAnalyzer::report(Severity severity, std::string code,
                              std::string message, SourceSpan span) {
    diagnostics_.report(
        Diagnostic{severity, std::move(code), std::move(message), std::move(span)});
}

}  // namespace bminor
