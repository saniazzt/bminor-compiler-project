#ifndef BMINOR_PARSER_H
#define BMINOR_PARSER_H

#include "bminor/Ast.h"
#include "bminor/Diagnostic.h"
#include "bminor/Token.h"

#include <cstddef>
#include <initializer_list>
#include <memory>
#include <string>
#include <vector>

namespace bminor {

class Parser {
public:
    Parser(std::vector<Token> tokens, DiagnosticEngine& diagnostics);

    std::unique_ptr<Program> parseProgram();

private:
    [[nodiscard]] bool atEnd() const;
    [[nodiscard]] const Token& peek(std::size_t lookahead = 0) const;
    [[nodiscard]] const Token& previous() const;
    [[nodiscard]] bool check(TokenKind kind) const;
    bool match(TokenKind kind);
    const Token& advance();
    const Token& expect(TokenKind kind, const char* what);

    void errorAt(const Token& token, const std::string& message);
    void synchronize();
    void skipUntilSemicolon();

    std::unique_ptr<Decl> parseTopDecl();
    std::unique_ptr<FunctionDecl> parseFunction(const Token& nameToken);
    std::unique_ptr<TypeRef> parseType();
    std::vector<std::unique_ptr<Param>> parseParamList();
    std::unique_ptr<BlockStmt> parseBlock();

    std::unique_ptr<Stmt> parseStatement();
    std::unique_ptr<Stmt> parseVarDeclStmt(bool consumeSemicolon);
    std::unique_ptr<Stmt> parseIfStatement();
    std::unique_ptr<Stmt> parseForStatement();
    std::unique_ptr<Stmt> parseReturnStatement();
    std::unique_ptr<Stmt> parsePrintStatement();
    std::unique_ptr<Stmt> parseExpressionStatement();
    std::unique_ptr<Stmt> parseForInit();

    std::unique_ptr<Expr> parseExpression();
    std::unique_ptr<Expr> parseAssignment();
    std::unique_ptr<Expr> parseTernary();
    std::unique_ptr<Expr> parseLogicalOr();
    std::unique_ptr<Expr> parseLogicalAnd();
    std::unique_ptr<Expr> parseEquality();
    std::unique_ptr<Expr> parseComparison();
    std::unique_ptr<Expr> parseAdditive();
    std::unique_ptr<Expr> parseMultiplicative();
    std::unique_ptr<Expr> parseExponent();
    std::unique_ptr<Expr> parseUnary();
    std::unique_ptr<Expr> parsePostfix();
    std::unique_ptr<Expr> parsePrimary();
    std::unique_ptr<Expr> parseArrayLiteral();
    std::vector<std::unique_ptr<Expr>> parseArguments();

    using ParseFunction = std::unique_ptr<Expr> (Parser::*)();
    std::unique_ptr<Expr> parseLeftAssociative(ParseFunction next,
                                               std::initializer_list<TokenKind> operators);

    [[nodiscard]] SourceSpan spanFrom(const Token& begin, const Token& end) const;

    std::vector<Token> tokens_;
    DiagnosticEngine& diagnostics_;
    std::size_t position_{0};
};

}  // namespace bminor

#endif  // BMINOR_PARSER_H
