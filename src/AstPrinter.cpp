#include "bminor/AstPrinter.h"

#include "bminor/Token.h"

#include <string>

namespace bminor {

namespace {

std::string typeName(const TypeRef* type) {
    if (type == nullptr) {
        return "<none>";
    }
    switch (type->kind) {
        case TypeRef::Kind::Integer:
            return "integer";
        case TypeRef::Kind::Boolean:
            return "boolean";
        case TypeRef::Kind::Char:
            return "char";
        case TypeRef::Kind::String:
            return "string";
        case TypeRef::Kind::Void:
            return "void";
        case TypeRef::Kind::Array: {
            std::string name = "array[";
            name += type->arraySize ? std::to_string(*type->arraySize) : "?";
            name += "] ";
            name += typeName(type->element.get());
            return name;
        }
        case TypeRef::Kind::Error:
            return "<error>";
    }
    return "<unknown>";
}

}  // namespace

std::string AstPrinter::print(Program& program) {
    output_.str("");
    output_.clear();
    indent_ = 0;
    program.accept(*this);
    return output_.str();
}

void AstPrinter::writeLine(const std::string& text) {
    output_ << std::string(static_cast<std::size_t>(indent_), ' ') << text << '\n';
}

void AstPrinter::printExpr(const std::unique_ptr<Expr>& expression) {
    if (expression) {
        expression->accept(*this);
    }
}

void AstPrinter::visit(Program& node) {
    writeLine("Program");
    indent_ += 2;
    for (const auto& declaration : node.declarations) {
        declaration->accept(*this);
    }
    indent_ -= 2;
}

void AstPrinter::visit(VarDecl& node) {
    writeLine("VarDecl " + node.name + " : " + typeName(node.type.get()));
    if (node.initializer) {
        indent_ += 2;
        node.initializer->accept(*this);
        indent_ -= 2;
    }
}

void AstPrinter::visit(Param& node) {
    writeLine("Param " + node.name + " : " + typeName(node.type.get()));
}

void AstPrinter::visit(BlockStmt& node) {
    writeLine("Block");
    indent_ += 2;
    for (const auto& statement : node.statements) {
        statement->accept(*this);
    }
    indent_ -= 2;
}

void AstPrinter::visit(FunctionDecl& node) {
    writeLine("FunctionDecl " + node.name + (node.isPrototype ? " (prototype)" : ""));
    indent_ += 2;
    writeLine("ReturnType " + typeName(node.returnType.get()));
    for (const auto& parameter : node.parameters) {
        parameter->accept(*this);
    }
    if (node.body) {
        node.body->accept(*this);
    }
    indent_ -= 2;
}

void AstPrinter::visit(VarDeclStmt& node) {
    writeLine("VarDeclStmt");
    indent_ += 2;
    if (node.declaration) {
        node.declaration->accept(*this);
    }
    indent_ -= 2;
}

void AstPrinter::visit(ExprStmt& node) {
    writeLine("ExprStmt");
    indent_ += 2;
    printExpr(node.expression);
    indent_ -= 2;
}

void AstPrinter::visit(IfStmt& node) {
    writeLine("IfStmt");
    indent_ += 2;
    writeLine("Condition");
    indent_ += 2;
    printExpr(node.condition);
    indent_ -= 2;
    writeLine("Then");
    indent_ += 2;
    if (node.thenBranch) {
        node.thenBranch->accept(*this);
    }
    indent_ -= 2;
    if (node.elseBranch) {
        writeLine("Else");
        indent_ += 2;
        node.elseBranch->accept(*this);
        indent_ -= 2;
    }
    indent_ -= 2;
}

void AstPrinter::visit(ForStmt& node) {
    writeLine("ForStmt");
    indent_ += 2;
    if (node.init) {
        writeLine("Init");
        indent_ += 2;
        node.init->accept(*this);
        indent_ -= 2;
    }
    if (node.condition) {
        writeLine("Condition");
        indent_ += 2;
        node.condition->accept(*this);
        indent_ -= 2;
    }
    if (node.step) {
        writeLine("Step");
        indent_ += 2;
        node.step->accept(*this);
        indent_ -= 2;
    }
    writeLine("Body");
    indent_ += 2;
    if (node.body) {
        node.body->accept(*this);
    }
    indent_ -= 2;
    indent_ -= 2;
}

void AstPrinter::visit(ReturnStmt& node) {
    writeLine("ReturnStmt");
    if (node.value) {
        indent_ += 2;
        node.value->accept(*this);
        indent_ -= 2;
    }
}

void AstPrinter::visit(PrintStmt& node) {
    writeLine("PrintStmt");
    indent_ += 2;
    for (const auto& value : node.values) {
        value->accept(*this);
    }
    indent_ -= 2;
}

void AstPrinter::visit(IntLiteral& node) {
    writeLine("IntLiteral " + node.lexeme);
}

void AstPrinter::visit(BoolLiteral& node) {
    writeLine(std::string{"BoolLiteral "} + (node.value ? "true" : "false"));
}

void AstPrinter::visit(CharLiteral& node) {
    writeLine("CharLiteral " + node.lexeme);
}

void AstPrinter::visit(StringLiteral& node) {
    writeLine("StringLiteral " + node.lexeme);
}

void AstPrinter::visit(IdentifierExpr& node) {
    writeLine("IdentifierExpr " + node.name);
}

void AstPrinter::visit(ArrayLiteral& node) {
    writeLine("ArrayLiteral");
    indent_ += 2;
    for (const auto& element : node.elements) {
        element->accept(*this);
    }
    indent_ -= 2;
}

void AstPrinter::visit(UnaryExpr& node) {
    writeLine(std::string{"UnaryExpr "} + tokenKindName(node.op));
    indent_ += 2;
    if (node.operand) {
        node.operand->accept(*this);
    }
    indent_ -= 2;
}

void AstPrinter::visit(BinaryExpr& node) {
    writeLine(std::string{"BinaryExpr "} + tokenKindName(node.op));
    indent_ += 2;
    if (node.left) {
        node.left->accept(*this);
    }
    if (node.right) {
        node.right->accept(*this);
    }
    indent_ -= 2;
}

void AstPrinter::visit(TernaryExpr& node) {
    writeLine("TernaryExpr");
    indent_ += 2;
    if (node.condition) {
        node.condition->accept(*this);
    }
    if (node.thenValue) {
        node.thenValue->accept(*this);
    }
    if (node.elseValue) {
        node.elseValue->accept(*this);
    }
    indent_ -= 2;
}

void AstPrinter::visit(AssignExpr& node) {
    writeLine(std::string{"AssignExpr "} + tokenKindName(node.op));
    indent_ += 2;
    if (node.target) {
        node.target->accept(*this);
    }
    if (node.value) {
        node.value->accept(*this);
    }
    indent_ -= 2;
}

void AstPrinter::visit(CallExpr& node) {
    writeLine("CallExpr");
    indent_ += 2;
    if (node.callee) {
        node.callee->accept(*this);
    }
    for (const auto& argument : node.arguments) {
        argument->accept(*this);
    }
    indent_ -= 2;
}

void AstPrinter::visit(IndexExpr& node) {
    writeLine("IndexExpr");
    indent_ += 2;
    if (node.base) {
        node.base->accept(*this);
    }
    if (node.index) {
        node.index->accept(*this);
    }
    indent_ -= 2;
}

void AstPrinter::visit(PostfixExpr& node) {
    writeLine(std::string{"PostfixExpr "} + tokenKindName(node.op));
    indent_ += 2;
    if (node.operand) {
        node.operand->accept(*this);
    }
    indent_ -= 2;
}

void AstPrinter::visit(ErrorExpr&) {
    writeLine("ErrorExpr");
}

}  // namespace bminor
