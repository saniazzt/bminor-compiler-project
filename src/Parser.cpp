#include "bminor/Parser.h"

#include <stdexcept>
#include <utility>

namespace bminor {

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
        if (check(TokenKind::Semicolon)) {
            advance();
            return;
        }
        if (check(TokenKind::RBrace)) {
            advance();
            return;
        }
        if (check(TokenKind::KwIf) || check(TokenKind::KwFor) ||
            check(TokenKind::KwReturn) || check(TokenKind::KwPrint)) {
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
        skipUntilSemicolon();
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
        function->body = parseBlockPlaceholder();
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

std::unique_ptr<BlockStmt> Parser::parseBlockPlaceholder() {
    auto block = std::make_unique<BlockStmt>();
    block->span.begin = peek().span.begin;

    if (!match(TokenKind::LBrace)) {
        errorAt(peek(), "expected '{'");
        return block;
    }

    int depth = 1;
    while (!atEnd() && depth > 0) {
        if (check(TokenKind::LBrace)) {
            ++depth;
        } else if (check(TokenKind::RBrace)) {
            --depth;
        }
        advance();
    }

    block->span.end = previous().span.end;
    return block;
}

SourceSpan Parser::spanFrom(const Token& begin, const Token& end) const {
    return SourceSpan{begin.span.begin, end.span.end};
}

}  // namespace bminor
