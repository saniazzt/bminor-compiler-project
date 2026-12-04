#include "bminor/NameClassifier.h"

namespace bminor {

std::vector<HighlightClass> NameClassifier::classify(Program& program,
                                                     std::size_t tokenCount) {
    classes_.assign(tokenCount, HighlightClass::Unknown);
    scopes_.clear();
    program.accept(*this);
    return classes_;
}

void NameClassifier::pushScope() {
    scopes_.emplace_back();
}

void NameClassifier::popScope() {
    if (!scopes_.empty()) {
        scopes_.pop_back();
    }
}

void NameClassifier::declare(const Token& token, HighlightClass highlightClass) {
    mark(token, highlightClass);
    if (!scopes_.empty()) {
        scopes_.back()[token.lexeme] = highlightClass;
    }
}

void NameClassifier::mark(const Token& token, HighlightClass highlightClass) {
    if (token.index < classes_.size()) {
        classes_[token.index] = highlightClass;
    }
}

HighlightClass NameClassifier::lookup(const std::string& name) const {
    for (auto scope = scopes_.rbegin(); scope != scopes_.rend(); ++scope) {
        const auto found = scope->find(name);
        if (found != scope->end()) {
            return found->second;
        }
    }
    return HighlightClass::Variable;
}

void NameClassifier::visit(Program& node) {
    pushScope();
    for (const auto& declaration : node.declarations) {
        declaration->accept(*this);
    }
    popScope();
}

void NameClassifier::visit(VarDecl& node) {
    declare(node.nameToken, HighlightClass::Variable);
    if (node.initializer) {
        node.initializer->accept(*this);
    }
}

void NameClassifier::visit(Param& node) {
    declare(node.nameToken, HighlightClass::Variable);
}

void NameClassifier::visit(BlockStmt& node) {
    pushScope();
    for (const auto& statement : node.statements) {
        statement->accept(*this);
    }
    popScope();
}

void NameClassifier::visit(FunctionDecl& node) {
    declare(node.nameToken, HighlightClass::Function);
    pushScope();
    for (const auto& parameter : node.parameters) {
        parameter->accept(*this);
    }
    if (node.body) {
        node.body->accept(*this);
    }
    popScope();
}

void NameClassifier::visit(VarDeclStmt& node) {
    if (node.declaration) {
        node.declaration->accept(*this);
    }
}

void NameClassifier::visit(ExprStmt& node) {
    if (node.expression) {
        node.expression->accept(*this);
    }
}

void NameClassifier::visit(IfStmt& node) {
    if (node.condition) {
        node.condition->accept(*this);
    }
    if (node.thenBranch) {
        node.thenBranch->accept(*this);
    }
    if (node.elseBranch) {
        node.elseBranch->accept(*this);
    }
}

void NameClassifier::visit(ForStmt& node) {
    pushScope();
    if (node.init) {
        node.init->accept(*this);
    }
    if (node.condition) {
        node.condition->accept(*this);
    }
    if (node.step) {
        node.step->accept(*this);
    }
    if (node.body) {
        node.body->accept(*this);
    }
    popScope();
}

void NameClassifier::visit(ReturnStmt& node) {
    if (node.value) {
        node.value->accept(*this);
    }
}

void NameClassifier::visit(PrintStmt& node) {
    for (const auto& value : node.values) {
        value->accept(*this);
    }
}

void NameClassifier::visit(IntLiteral&) {}

void NameClassifier::visit(BoolLiteral&) {}

void NameClassifier::visit(CharLiteral&) {}

void NameClassifier::visit(StringLiteral&) {}

void NameClassifier::visit(IdentifierExpr& node) {
    mark(node.token, lookup(node.name));
}

void NameClassifier::visit(ArrayLiteral& node) {
    for (const auto& element : node.elements) {
        element->accept(*this);
    }
}

void NameClassifier::visit(UnaryExpr& node) {
    if (node.operand) {
        node.operand->accept(*this);
    }
}

void NameClassifier::visit(BinaryExpr& node) {
    if (node.left) {
        node.left->accept(*this);
    }
    if (node.right) {
        node.right->accept(*this);
    }
}

void NameClassifier::visit(TernaryExpr& node) {
    if (node.condition) {
        node.condition->accept(*this);
    }
    if (node.thenValue) {
        node.thenValue->accept(*this);
    }
    if (node.elseValue) {
        node.elseValue->accept(*this);
    }
}

void NameClassifier::visit(AssignExpr& node) {
    if (node.target) {
        node.target->accept(*this);
    }
    if (node.value) {
        node.value->accept(*this);
    }
}

void NameClassifier::visit(CallExpr& node) {
    if (node.callee) {
        if (auto* identifier = dynamic_cast<IdentifierExpr*>(node.callee.get())) {
            mark(identifier->token, HighlightClass::Function);
        } else {
            node.callee->accept(*this);
        }
    }
    for (const auto& argument : node.arguments) {
        argument->accept(*this);
    }
}

void NameClassifier::visit(IndexExpr& node) {
    if (node.base) {
        node.base->accept(*this);
    }
    if (node.index) {
        node.index->accept(*this);
    }
}

void NameClassifier::visit(PostfixExpr& node) {
    if (node.operand) {
        node.operand->accept(*this);
    }
}

void NameClassifier::visit(ErrorExpr&) {}

}  // namespace bminor
