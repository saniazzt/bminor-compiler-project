#include "bminor/Parser.h"

#include <stdexcept>
#include <utility>

namespace bminor {

namespace {

bool isAssignmentOperator(TokenKind kind) {
    switch (kind) {
        case TokenKind::Assign:
        case TokenKind::PlusAssign:
        case TokenKind::MinusAssign:
        case TokenKind::StarAssign:
        case TokenKind::SlashAssign:
        case TokenKind::PercentAssign:
        case TokenKind::CaretAssign:
            return true;
        default:
            return false;
    }
}

}  // namespace

Parser::Parser(std::vector<Token> tokens, DiagnosticEngine& diagnostics)
    : diagnostics_(diagnostics) {
    tokens_.reserve(tokens.size());
    for (Token& token : tokens) {
        if (!isComment(token.kind)) {
            tokens_.push_back(std::move(token));
        }
    }
}

std::unique_ptr<Program> Parser::parseProgram() {
    auto program = std::make_unique<Program>();
    program->span.begin = peek().span.begin;

    while (!atEnd()) {
        const std::size_t before = position_;
        std::unique_ptr<Decl> declaration = parseTopDecl();
        if (declaration) {
            program->declarations.push_back(std::move(declaration));
        }

        if (position_ == before) {
            advance();
        }
    }

    program->span.end = peek().span.end;
    return program;
}

bool Parser::atEnd() const {
    return peek().kind == TokenKind::Eof;
}

const Token& Parser::peek(std::size_t lookahead) const {
    const std::size_t index = position_ + lookahead;
    if (index >= tokens_.size()) {
        return tokens_.back();
    }
    return tokens_[index];
}

const Token& Parser::previous() const {
    if (position_ == 0) {
        return tokens_.front();
    }
    return tokens_[position_ - 1];
}

bool Parser::check(TokenKind kind) const {
    return peek().kind == kind;
}

bool Parser::match(TokenKind kind) {
    if (!check(kind)) {
        return false;
    }
    advance();
    return true;
}

const Token& Parser::advance() {
    if (!atEnd()) {
        ++position_;
    }
    return previous();
}

const Token& Parser::expect(TokenKind kind, const char* what) {
    if (check(kind)) {
        return advance();
    }
    errorAt(peek(), std::string{"expected "} + what + ", found '" + peek().lexeme + "'");
    return peek();
}

void Parser::errorAt(const Token& token, const std::string& message) {
    diagnostics_.report(Diagnostic{Severity::Error, "P001", message, token.span});
}

void Parser::synchronize() {
    while (!atEnd()) {
        if (check(TokenKind::Semicolon) || check(TokenKind::RBrace)) {
            advance();
            return;
        }
        if (check(TokenKind::KwIf) || check(TokenKind::KwFor) ||
            check(TokenKind::KwReturn) || check(TokenKind::KwPrint) ||
            check(TokenKind::KwElse)) {
            return;
        }
        // A top-level or local declaration always starts with `IDENT ':'`.
        // Stopping there lets the parser resume at the next declaration after
        // a malformed statement instead of discarding the rest of the file.
        if (check(TokenKind::Identifier) && peek(1).kind == TokenKind::Colon) {
            return;
        }
        advance();
    }
}

void Parser::skipUntilSemicolon() {
    while (!atEnd() && !check(TokenKind::Semicolon)) {
        advance();
    }
    if (check(TokenKind::Semicolon)) {
        advance();
    }
}

std::unique_ptr<Decl> Parser::parseTopDecl() {
    if (!check(TokenKind::Identifier)) {
        errorAt(peek(), "expected a declaration name");
        synchronize();
        return nullptr;
    }

    const Token nameToken = advance();
    if (!match(TokenKind::Colon)) {
        errorAt(peek(), "expected ':' after declaration name");
        synchronize();
        return nullptr;
    }

    if (match(TokenKind::KwFunction)) {
        return parseFunction(nameToken);
    }

    auto declaration = std::make_unique<VarDecl>();
    declaration->nameToken = nameToken;
    declaration->name = nameToken.lexeme;
    declaration->type = parseType();
    declaration->span.begin = nameToken.span.begin;

    if (match(TokenKind::Assign)) {
        declaration->initializer = parseExpression();
        expect(TokenKind::Semicolon, "';'");
    } else {
        expect(TokenKind::Semicolon, "';'");
    }

    declaration->span.end = previous().span.end;
    return declaration;
}

std::unique_ptr<FunctionDecl> Parser::parseFunction(const Token& nameToken) {
    auto function = std::make_unique<FunctionDecl>();
    function->nameToken = nameToken;
    function->name = nameToken.lexeme;
    function->returnType = parseType();

    expect(TokenKind::LParen, "'('");
    if (!check(TokenKind::RParen)) {
        function->parameters = parseParamList();
    }
    expect(TokenKind::RParen, "')'");

    if (match(TokenKind::Assign)) {
        function->body = parseBlock();
        function->isPrototype = false;
    } else {
        expect(TokenKind::Semicolon, "';'");
        function->isPrototype = true;
    }

    function->span.begin = nameToken.span.begin;
    function->span.end = previous().span.end;
    return function;
}

std::unique_ptr<TypeRef> Parser::parseType() {
    auto type = std::make_unique<TypeRef>();
    const Token token = peek();
    type->span.begin = token.span.begin;

    if (match(TokenKind::KwInteger)) {
        type->kind = TypeRef::Kind::Integer;
    } else if (match(TokenKind::KwBoolean)) {
        type->kind = TypeRef::Kind::Boolean;
    } else if (match(TokenKind::KwChar)) {
        type->kind = TypeRef::Kind::Char;
    } else if (match(TokenKind::KwString)) {
        type->kind = TypeRef::Kind::String;
    } else if (match(TokenKind::KwVoid)) {
        type->kind = TypeRef::Kind::Void;
    } else if (match(TokenKind::KwArray)) {
        type->kind = TypeRef::Kind::Array;
        expect(TokenKind::LBracket, "'['");
        if (check(TokenKind::IntegerLiteral)) {
            const Token sizeToken = advance();
            try {
                type->arraySize = static_cast<std::size_t>(std::stoull(sizeToken.lexeme));
            } catch (const std::exception&) {
                errorAt(sizeToken, "invalid array size");
            }
        } else {
            errorAt(peek(), "expected an array size");
        }
        expect(TokenKind::RBracket, "']'");
        type->element = parseType();
    } else {
        errorAt(token, "expected a type");
        type->kind = TypeRef::Kind::Error;
        advance();
    }

    type->span.end = previous().span.end;
    return type;
}

std::vector<std::unique_ptr<Param>> Parser::parseParamList() {
    std::vector<std::unique_ptr<Param>> parameters;

    while (!atEnd() && !check(TokenKind::RParen)) {
        auto parameter = std::make_unique<Param>();
        const Token nameToken = expect(TokenKind::Identifier, "parameter name");
        parameter->nameToken = nameToken;
        parameter->name = nameToken.lexeme;
        parameter->span.begin = nameToken.span.begin;
        expect(TokenKind::Colon, "':'");
        parameter->type = parseType();
        parameter->span.end = previous().span.end;
        parameters.push_back(std::move(parameter));

        if (!match(TokenKind::Comma)) {
            break;
        }
    }

    return parameters;
}

std::unique_ptr<BlockStmt> Parser::parseBlock() {
    auto block = std::make_unique<BlockStmt>();
    const Token open = expect(TokenKind::LBrace, "'{'");
    block->span.begin = open.span.begin;

    while (!atEnd() && !check(TokenKind::RBrace)) {
        const std::size_t before = position_;
        auto statement = parseStatement();
        if (statement) {
            block->statements.push_back(std::move(statement));
        }
        if (position_ == before) {
            errorAt(peek(), "expected a statement");
            synchronize();
            if (position_ == before) {
                advance();
            }
        }
    }

    expect(TokenKind::RBrace, "'}'");
    block->span.end = previous().span.end;
    return block;
}

std::unique_ptr<Stmt> Parser::parseStatement() {
    if (check(TokenKind::LBrace)) {
        return parseBlock();
    }
    if (check(TokenKind::KwIf)) {
        return parseIfStatement();
    }
    if (check(TokenKind::KwFor)) {
        return parseForStatement();
    }
    if (check(TokenKind::KwReturn)) {
        return parseReturnStatement();
    }
    if (check(TokenKind::KwPrint)) {
        return parsePrintStatement();
    }
    if (check(TokenKind::Identifier) && peek(1).kind == TokenKind::Colon) {
        return parseVarDeclStmt(true);
    }
    return parseExpressionStatement();
}

std::unique_ptr<Stmt> Parser::parseVarDeclStmt(bool consumeSemicolon) {
    auto declaration = std::make_unique<VarDecl>();
    const Token nameToken = expect(TokenKind::Identifier, "variable name");
    declaration->nameToken = nameToken;
    declaration->name = nameToken.lexeme;
    declaration->span.begin = nameToken.span.begin;

    expect(TokenKind::Colon, "':'");
    declaration->type = parseType();

    if (match(TokenKind::Assign)) {
        declaration->initializer = parseExpression();
    }
    if (consumeSemicolon) {
        expect(TokenKind::Semicolon, "';'");
    }
    declaration->span.end = previous().span.end;

    auto statement = std::make_unique<VarDeclStmt>();
    statement->declaration = std::move(declaration);
    statement->span = statement->declaration->span;
    return statement;
}

std::unique_ptr<Stmt> Parser::parseIfStatement() {
    const Token ifToken = expect(TokenKind::KwIf, "'if'");
    expect(TokenKind::LParen, "'('");
    auto condition = parseExpression();
    expect(TokenKind::RParen, "')'");
    auto thenBranch = parseStatement();

    std::unique_ptr<Stmt> elseBranch;
    if (match(TokenKind::KwElse)) {
        elseBranch = parseStatement();
    }

    auto statement = std::make_unique<IfStmt>();
    statement->span.begin = ifToken.span.begin;
    statement->span.end = elseBranch ? elseBranch->span.end : thenBranch->span.end;
    statement->condition = std::move(condition);
    statement->thenBranch = std::move(thenBranch);
    statement->elseBranch = std::move(elseBranch);
    return statement;
}

std::unique_ptr<Stmt> Parser::parseForStatement() {
    const Token forToken = expect(TokenKind::KwFor, "'for'");
    expect(TokenKind::LParen, "'('");

    auto init = parseForInit();
    expect(TokenKind::Semicolon, "';'");

    std::unique_ptr<Expr> condition;
    if (!check(TokenKind::Semicolon)) {
        condition = parseExpression();
    }
    expect(TokenKind::Semicolon, "';'");

    std::unique_ptr<Expr> step;
    if (!check(TokenKind::RParen)) {
        step = parseExpression();
    }
    expect(TokenKind::RParen, "')'");

    auto body = parseStatement();

    auto statement = std::make_unique<ForStmt>();
    statement->span.begin = forToken.span.begin;
    statement->span.end = body->span.end;
    statement->init = std::move(init);
    statement->condition = std::move(condition);
    statement->step = std::move(step);
    statement->body = std::move(body);
    return statement;
}

std::unique_ptr<Stmt> Parser::parseForInit() {
    if (check(TokenKind::Semicolon)) {
        return nullptr;
    }
    if (check(TokenKind::Identifier) && peek(1).kind == TokenKind::Colon) {
        return parseVarDeclStmt(false);
    }

    auto expression = parseExpression();
    auto statement = std::make_unique<ExprStmt>();
    statement->span = expression->span;
    statement->expression = std::move(expression);
    return statement;
}

std::unique_ptr<Stmt> Parser::parseReturnStatement() {
    const Token returnToken = expect(TokenKind::KwReturn, "'return'");
    std::unique_ptr<Expr> value;
    if (!check(TokenKind::Semicolon)) {
        value = parseExpression();
    }
    expect(TokenKind::Semicolon, "';'");

    auto statement = std::make_unique<ReturnStmt>();
    statement->span.begin = returnToken.span.begin;
    statement->span.end = previous().span.end;
    statement->value = std::move(value);
    return statement;
}

std::unique_ptr<Stmt> Parser::parsePrintStatement() {
    const Token printToken = expect(TokenKind::KwPrint, "'print'");
    auto statement = std::make_unique<PrintStmt>();
    statement->span.begin = printToken.span.begin;

    if (!check(TokenKind::Semicolon)) {
        do {
            statement->values.push_back(parseExpression());
        } while (match(TokenKind::Comma));
    }
    expect(TokenKind::Semicolon, "';'");
    statement->span.end = previous().span.end;
    return statement;
}

std::unique_ptr<Stmt> Parser::parseExpressionStatement() {
    auto expression = parseExpression();
    expect(TokenKind::Semicolon, "';'");

    auto statement = std::make_unique<ExprStmt>();
    statement->span.begin = expression->span.begin;
    statement->span.end = previous().span.end;
    statement->expression = std::move(expression);
    return statement;
}

std::unique_ptr<Expr> Parser::parseExpression() {
    return parseAssignment();
}

std::unique_ptr<Expr> Parser::parseAssignment() {
    auto expression = parseTernary();
    if (!isAssignmentOperator(peek().kind)) {
        return expression;
    }

    const Token op = advance();
    auto value = parseAssignment();

    auto assignment = std::make_unique<AssignExpr>();
    assignment->op = op.kind;
    assignment->span.begin = expression->span.begin;
    assignment->span.end = value->span.end;
    assignment->target = std::move(expression);
    assignment->value = std::move(value);
    return assignment;
}

std::unique_ptr<Expr> Parser::parseTernary() {
    auto condition = parseLogicalOr();
    if (!match(TokenKind::Question)) {
        return condition;
    }

    auto thenValue = parseExpression();
    expect(TokenKind::Colon, "':' in conditional expression");
    auto elseValue = parseTernary();

    auto ternary = std::make_unique<TernaryExpr>();
    ternary->span.begin = condition->span.begin;
    ternary->span.end = elseValue->span.end;
    ternary->condition = std::move(condition);
    ternary->thenValue = std::move(thenValue);
    ternary->elseValue = std::move(elseValue);
    return ternary;
}

std::unique_ptr<Expr> Parser::parseLogicalOr() {
    return parseLeftAssociative(&Parser::parseLogicalAnd, {TokenKind::PipePipe});
}

std::unique_ptr<Expr> Parser::parseLogicalAnd() {
    return parseLeftAssociative(&Parser::parseEquality, {TokenKind::AmpAmp});
}

std::unique_ptr<Expr> Parser::parseEquality() {
    return parseLeftAssociative(&Parser::parseComparison,
                                {TokenKind::EqualEqual, TokenKind::NotEqual});
}

std::unique_ptr<Expr> Parser::parseComparison() {
    return parseLeftAssociative(&Parser::parseAdditive,
                                {TokenKind::Less, TokenKind::LessEqual,
                                 TokenKind::Greater, TokenKind::GreaterEqual});
}

std::unique_ptr<Expr> Parser::parseAdditive() {
    return parseLeftAssociative(&Parser::parseMultiplicative,
                                {TokenKind::Plus, TokenKind::Minus});
}

std::unique_ptr<Expr> Parser::parseMultiplicative() {
    return parseLeftAssociative(&Parser::parseExponent,
                                {TokenKind::Star, TokenKind::Slash, TokenKind::Percent});
}

std::unique_ptr<Expr> Parser::parseExponent() {
    auto left = parseUnary();
    if (!match(TokenKind::Caret)) {
        return left;
    }

    auto right = parseExponent();
    auto binary = std::make_unique<BinaryExpr>();
    binary->op = TokenKind::Caret;
    binary->span.begin = left->span.begin;
    binary->span.end = right->span.end;
    binary->left = std::move(left);
    binary->right = std::move(right);
    return binary;
}

std::unique_ptr<Expr> Parser::parseUnary() {
    if (check(TokenKind::Minus) || check(TokenKind::Plus) || check(TokenKind::Bang)) {
        const Token op = advance();
        auto operand = parseUnary();

        auto unary = std::make_unique<UnaryExpr>();
        unary->op = op.kind;
        unary->span.begin = op.span.begin;
        unary->span.end = operand->span.end;
        unary->operand = std::move(operand);
        return unary;
    }

    return parsePostfix();
}

std::unique_ptr<Expr> Parser::parsePostfix() {
    auto expression = parsePrimary();

    while (true) {
        if (match(TokenKind::LBracket)) {
            auto index = parseExpression();
            expect(TokenKind::RBracket, "']'");

            auto indexed = std::make_unique<IndexExpr>();
            indexed->span.begin = expression->span.begin;
            indexed->span.end = previous().span.end;
            indexed->base = std::move(expression);
            indexed->index = std::move(index);
            expression = std::move(indexed);
        } else if (check(TokenKind::LParen)) {
            auto arguments = parseArguments();

            auto call = std::make_unique<CallExpr>();
            call->span.begin = expression->span.begin;
            call->span.end = previous().span.end;
            call->callee = std::move(expression);
            call->arguments = std::move(arguments);
            expression = std::move(call);
        } else if (check(TokenKind::PlusPlus) || check(TokenKind::MinusMinus)) {
            const Token op = advance();

            auto postfix = std::make_unique<PostfixExpr>();
            postfix->op = op.kind;
            postfix->span.begin = expression->span.begin;
            postfix->span.end = op.span.end;
            postfix->operand = std::move(expression);
            expression = std::move(postfix);
        } else {
            break;
        }
    }

    return expression;
}

std::unique_ptr<Expr> Parser::parsePrimary() {
    if (check(TokenKind::Identifier)) {
        const Token token = advance();
        auto identifier = std::make_unique<IdentifierExpr>();
        identifier->token = token;
        identifier->name = token.lexeme;
        identifier->span = token.span;
        return identifier;
    }

    if (check(TokenKind::IntegerLiteral)) {
        const Token token = advance();
        auto literal = std::make_unique<IntLiteral>();
        literal->lexeme = token.lexeme;
        literal->span = token.span;
        try {
            literal->value = std::stoll(token.lexeme);
        } catch (const std::exception&) {
            errorAt(token, "integer literal is out of range");
        }
        return literal;
    }

    if (check(TokenKind::StringLiteral)) {
        const Token token = advance();
        auto literal = std::make_unique<StringLiteral>();
        literal->lexeme = token.lexeme;
        literal->span = token.span;
        return literal;
    }

    if (check(TokenKind::CharLiteral)) {
        const Token token = advance();
        auto literal = std::make_unique<CharLiteral>();
        literal->lexeme = token.lexeme;
        literal->span = token.span;
        return literal;
    }

    if (check(TokenKind::KwTrue) || check(TokenKind::KwFalse)) {
        const Token token = advance();
        auto literal = std::make_unique<BoolLiteral>();
        literal->value = token.kind == TokenKind::KwTrue;
        literal->span = token.span;
        return literal;
    }

    if (match(TokenKind::LParen)) {
        auto expression = parseExpression();
        expect(TokenKind::RParen, "')'");
        return expression;
    }

    if (check(TokenKind::LBrace)) {
        return parseArrayLiteral();
    }

    errorAt(peek(), "expected an expression");
    const Token token = advance();
    auto error = std::make_unique<ErrorExpr>();
    error->span = token.span;
    return error;
}

std::unique_ptr<Expr> Parser::parseArrayLiteral() {
    auto literal = std::make_unique<ArrayLiteral>();
    const Token open = expect(TokenKind::LBrace, "'{'");
    literal->span.begin = open.span.begin;

    if (!check(TokenKind::RBrace)) {
        do {
            literal->elements.push_back(parseExpression());
        } while (match(TokenKind::Comma));
    }

    expect(TokenKind::RBrace, "'}'");
    literal->span.end = previous().span.end;
    return literal;
}

std::vector<std::unique_ptr<Expr>> Parser::parseArguments() {
    std::vector<std::unique_ptr<Expr>> arguments;
    expect(TokenKind::LParen, "'('");

    if (!check(TokenKind::RParen)) {
        do {
            arguments.push_back(parseExpression());
        } while (match(TokenKind::Comma));
    }

    expect(TokenKind::RParen, "')'");
    return arguments;
}

std::unique_ptr<Expr> Parser::parseLeftAssociative(ParseFunction next,
                                                   std::initializer_list<TokenKind> operators) {
    auto expression = (this->*next)();

    while (true) {
        bool matched = false;
        for (TokenKind op : operators) {
            if (!check(op)) {
                continue;
            }

            const Token opToken = advance();
            auto right = (this->*next)();

            auto binary = std::make_unique<BinaryExpr>();
            binary->op = opToken.kind;
            binary->span.begin = expression->span.begin;
            binary->span.end = right->span.end;
            binary->left = std::move(expression);
            binary->right = std::move(right);
            expression = std::move(binary);
            matched = true;
            break;
        }

        if (!matched) {
            break;
        }
    }

    return expression;
}

SourceSpan Parser::spanFrom(const Token& begin, const Token& end) const {
    return SourceSpan{begin.span.begin, end.span.end};
}

}  // namespace bminor
