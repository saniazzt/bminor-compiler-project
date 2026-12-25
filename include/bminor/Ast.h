#ifndef BMINOR_AST_H
#define BMINOR_AST_H

#include "bminor/SourceLocation.h"
#include "bminor/Token.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace bminor {

class AstVisitor;
struct Symbol;
struct Scope;

/// A B-Minor type as written in the source. Array types nest through
/// `element`; for example `array [5] integer` has kind Array, size 5, and an
/// Integer element type.
struct TypeRef {
    enum class Kind {
        Error,
        Integer,
        Boolean,
        Char,
        String,
        Void,
        Array,
    };

    Kind kind{Kind::Error};
    std::unique_ptr<TypeRef> element;
    std::optional<std::size_t> arraySize;
    SourceSpan span;
};

/// Common base for every AST node.
struct Node {
    SourceSpan span;
    /// Filled by semantic analysis in Phase 2; null while the AST is first
    /// produced by the parser.
    std::optional<TypeRef> typeAnnotation;

    virtual ~Node() = default;
    virtual void accept(AstVisitor& visitor) = 0;
};

struct Decl : Node {
    ~Decl() override = default;
};

struct Stmt : Node {
    ~Stmt() override = default;
};

struct Expr : Node {
    ~Expr() override = default;
};

struct Program : Node {
    std::vector<std::unique_ptr<Decl>> declarations;
    void accept(AstVisitor& visitor) override;
};

struct VarDecl : Decl {
    Token nameToken;
    std::string name;
    std::unique_ptr<TypeRef> type;
    std::unique_ptr<Expr> initializer;
    Symbol* symbol{nullptr};
    void accept(AstVisitor& visitor) override;
};

struct Param : Node {
    Token nameToken;
    std::string name;
    std::unique_ptr<TypeRef> type;
    Symbol* symbol{nullptr};
    void accept(AstVisitor& visitor) override;
};

struct BlockStmt : Stmt {
    std::vector<std::unique_ptr<Stmt>> statements;
    Scope* scope{nullptr};
    void accept(AstVisitor& visitor) override;
};

struct FunctionDecl : Decl {
    Token nameToken;
    std::string name;
    std::unique_ptr<TypeRef> returnType;
    std::vector<std::unique_ptr<Param>> parameters;
    std::unique_ptr<BlockStmt> body;
    bool isPrototype{false};
    Symbol* symbol{nullptr};
    Scope* scope{nullptr};
    void accept(AstVisitor& visitor) override;
};

struct VarDeclStmt : Stmt {
    std::unique_ptr<VarDecl> declaration;
    void accept(AstVisitor& visitor) override;
};

struct ExprStmt : Stmt {
    std::unique_ptr<Expr> expression;
    void accept(AstVisitor& visitor) override;
};

struct IfStmt : Stmt {
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Stmt> thenBranch;
    std::unique_ptr<Stmt> elseBranch;
    void accept(AstVisitor& visitor) override;
};

struct ForStmt : Stmt {
    std::unique_ptr<Stmt> init;
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Expr> step;
    std::unique_ptr<Stmt> body;
    Scope* scope{nullptr};
    void accept(AstVisitor& visitor) override;
};

struct ReturnStmt : Stmt {
    std::unique_ptr<Expr> value;
    void accept(AstVisitor& visitor) override;
};

struct PrintStmt : Stmt {
    std::vector<std::unique_ptr<Expr>> values;
    void accept(AstVisitor& visitor) override;
};

struct IntLiteral : Expr {
    std::string lexeme;
    long long value{0};
    void accept(AstVisitor& visitor) override;
};

struct BoolLiteral : Expr {
    bool value{false};
    void accept(AstVisitor& visitor) override;
};

struct CharLiteral : Expr {
    std::string lexeme;
    void accept(AstVisitor& visitor) override;
};

struct StringLiteral : Expr {
    std::string lexeme;
    void accept(AstVisitor& visitor) override;
};

struct IdentifierExpr : Expr {
    Token token;
    std::string name;
    Symbol* symbol{nullptr};
    void accept(AstVisitor& visitor) override;
};

struct ArrayLiteral : Expr {
    std::vector<std::unique_ptr<Expr>> elements;
    void accept(AstVisitor& visitor) override;
};

struct UnaryExpr : Expr {
    TokenKind op{TokenKind::Invalid};
    std::unique_ptr<Expr> operand;
    void accept(AstVisitor& visitor) override;
};

struct BinaryExpr : Expr {
    TokenKind op{TokenKind::Invalid};
    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;
    void accept(AstVisitor& visitor) override;
};

struct TernaryExpr : Expr {
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Expr> thenValue;
    std::unique_ptr<Expr> elseValue;
    void accept(AstVisitor& visitor) override;
};

struct AssignExpr : Expr {
    TokenKind op{TokenKind::Invalid};
    std::unique_ptr<Expr> target;
    std::unique_ptr<Expr> value;
    void accept(AstVisitor& visitor) override;
};

struct CallExpr : Expr {
    std::unique_ptr<Expr> callee;
    std::vector<std::unique_ptr<Expr>> arguments;
    void accept(AstVisitor& visitor) override;
};

struct IndexExpr : Expr {
    std::unique_ptr<Expr> base;
    std::unique_ptr<Expr> index;
    void accept(AstVisitor& visitor) override;
};

struct PostfixExpr : Expr {
    TokenKind op{TokenKind::Invalid};
    std::unique_ptr<Expr> operand;
    void accept(AstVisitor& visitor) override;
};

struct ErrorExpr : Expr {
    void accept(AstVisitor& visitor) override;
};

}  // namespace bminor

#endif  // BMINOR_AST_H
