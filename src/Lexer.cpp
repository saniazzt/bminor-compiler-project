#include "bminor/Lexer.h"

#include <cctype>
#include <string_view>
#include <unordered_map>
#include <utility>

namespace bminor {

namespace {

const std::unordered_map<std::string, TokenKind>& keywordTable() {
    static const std::unordered_map<std::string, TokenKind> table = {
        {"array", TokenKind::KwArray},       {"boolean", TokenKind::KwBoolean},
        {"char", TokenKind::KwChar},         {"else", TokenKind::KwElse},
        {"false", TokenKind::KwFalse},       {"for", TokenKind::KwFor},
        {"function", TokenKind::KwFunction}, {"if", TokenKind::KwIf},
        {"integer", TokenKind::KwInteger},   {"print", TokenKind::KwPrint},
        {"return", TokenKind::KwReturn},     {"string", TokenKind::KwString},
        {"true", TokenKind::KwTrue},         {"void", TokenKind::KwVoid},
        {"while", TokenKind::KwWhile},
    };
    return table;
}

bool isIdentifierStart(char c) {
    const auto value = static_cast<unsigned char>(c);
    return std::isalpha(value) != 0 || c == '_';
}

bool isIdentifierContinue(char c) {
    const auto value = static_cast<unsigned char>(c);
    return std::isalnum(value) != 0 || c == '_';
}

bool isDigit(char c) {
    return std::isdigit(static_cast<unsigned char>(c)) != 0;
}

bool isOperatorStart(char c) {
    switch (c) {
        case '+':
        case '-':
        case '*':
        case '/':
        case '%':
        case '^':
        case '=':
        case '!':
        case '<':
        case '>':
        case '&':
        case '|':
        case '?':
        case ':':
        case '(':
        case ')':
        case '{':
        case '}':
        case '[':
        case ']':
        case ',':
        case ';':
            return true;
        default:
            return false;
    }
}

}  // namespace

Lexer::Lexer(std::string source, std::string filename, DiagnosticEngine& diagnostics)
    : source_(std::move(source)), filename_(std::move(filename)), diagnostics_(diagnostics) {}

std::vector<Token> Lexer::tokenize(bool keepComments) {
    std::vector<Token> tokens;

    while (!atEnd()) {
        skipWhitespace();
        if (atEnd()) {
            break;
        }

        const std::size_t startOffset = offset_;
        const SourceLocation startLocation = currentLocation();
        const char current = peek();

        Token token;
        if (isIdentifierStart(current)) {
            token = scanIdentifierOrKeyword();
        } else if (isDigit(current)) {
            token = scanNumber();
        } else if (current == '"') {
            token = scanString();
        } else if (current == '\'') {
            token = scanChar();
        } else if (current == '/' && peek(1) == '/') {
            token = scanLineComment();
        } else if (current == '/' && peek(1) == '*') {
            token = scanBlockComment();
        } else if (isOperatorStart(current)) {
            token = scanOperator();
        } else {
            advance();
            token = makeToken(TokenKind::Invalid, startOffset, startLocation);
            report("L001", "unexpected character '" + token.lexeme + "'", token.span);
        }

        if (isComment(token.kind) && !keepComments) {
            continue;
        }

        token.index = tokens.size();
        tokens.push_back(std::move(token));
    }

    Token eof = makeToken(TokenKind::Eof, offset_, currentLocation());
    eof.index = tokens.size();
    tokens.push_back(std::move(eof));
    return tokens;
}

bool Lexer::atEnd() const {
    return offset_ >= source_.size();
}

char Lexer::peek(std::size_t lookahead) const {
    const std::size_t position = offset_ + lookahead;
    if (position >= source_.size()) {
        return '\0';
    }
    return source_[position];
}

char Lexer::advance() {
    if (atEnd()) {
        return '\0';
    }

    const char c = source_[offset_++];
    if (c == '\n') {
        ++line_;
        column_ = 1;
    } else {
        ++column_;
    }
    return c;
}

SourceLocation Lexer::currentLocation() const {
    return SourceLocation{filename_, offset_, line_, column_};
}

SourceSpan Lexer::spanFrom(const SourceLocation& begin) const {
    return SourceSpan{begin, currentLocation()};
}

void Lexer::skipWhitespace() {
    while (!atEnd() && std::isspace(static_cast<unsigned char>(peek())) != 0) {
        advance();
    }
}

Token Lexer::scanIdentifierOrKeyword() {
    const std::size_t startOffset = offset_;
    const SourceLocation startLocation = currentLocation();

    while (!atEnd() && isIdentifierContinue(peek())) {
        advance();
    }

    Token token = makeToken(TokenKind::Identifier, startOffset, startLocation);
    const auto keyword = keywordTable().find(token.lexeme);
    if (keyword != keywordTable().end()) {
        token.kind = keyword->second;
    }
    return token;
}

Token Lexer::scanNumber() {
    const std::size_t startOffset = offset_;
    const SourceLocation startLocation = currentLocation();

    while (!atEnd() && isDigit(peek())) {
        advance();
    }

    return makeToken(TokenKind::IntegerLiteral, startOffset, startLocation);
}

Token Lexer::scanString() {
    const std::size_t startOffset = offset_;
    const SourceLocation startLocation = currentLocation();
    advance();  // opening quote

    bool terminated = false;
    bool tooLong = false;
    std::size_t characters = 0;

    while (!atEnd()) {
        const char c = peek();
        if (c == '"') {
            advance();
            terminated = true;
            break;
        }
        if (c == '\n') {
            break;
        }
        if (c == '\\') {
            advance();
            if (atEnd() || peek() == '\n') {
                break;
            }
            advance();
        } else {
            advance();
        }

        ++characters;
        if (characters > 256) {
            tooLong = true;
        }
    }

    Token token = makeToken(terminated ? TokenKind::StringLiteral : TokenKind::Invalid,
                            startOffset, startLocation);

    if (!terminated) {
        report("L002", "unterminated string literal", token.span);
    }
    if (tooLong) {
        report("L005", "string literal exceeds 256 characters", token.span);
    }

    return token;
}

Token Lexer::scanChar() {
    const std::size_t startOffset = offset_;
    const SourceLocation startLocation = currentLocation();
    advance();  // opening quote

    bool terminated = false;
    std::size_t characters = 0;

    while (!atEnd()) {
        const char c = peek();
        if (c == '\'') {
            advance();
            terminated = true;
            break;
        }
        if (c == '\n') {
            break;
        }
        if (c == '\\') {
            advance();
            if (atEnd() || peek() == '\n') {
                break;
            }
            advance();
        } else {
            advance();
        }
        ++characters;
    }

    const bool valid = terminated && characters == 1;
    Token token = makeToken(valid ? TokenKind::CharLiteral : TokenKind::Invalid,
                            startOffset, startLocation);

    if (!terminated) {
        report("L003", "unterminated character literal", token.span);
    } else if (characters != 1) {
        report("L006", "character literal must contain exactly one character", token.span);
    }

    return token;
}

Token Lexer::scanLineComment() {
    const std::size_t startOffset = offset_;
    const SourceLocation startLocation = currentLocation();

    advance();  // '/'
    advance();  // '/'
    while (!atEnd() && peek() != '\n') {
        advance();
    }

    return makeToken(TokenKind::LineComment, startOffset, startLocation);
}

Token Lexer::scanBlockComment() {
    const std::size_t startOffset = offset_;
    const SourceLocation startLocation = currentLocation();

    advance();  // '/'
    advance();  // '*'

    bool terminated = false;
    while (!atEnd()) {
        if (peek() == '*' && peek(1) == '/') {
            advance();
            advance();
            terminated = true;
            break;
        }
        advance();
    }

    Token token = makeToken(terminated ? TokenKind::BlockComment : TokenKind::Invalid,
                            startOffset, startLocation);
    if (!terminated) {
        report("L004", "unterminated block comment", token.span);
    }
    return token;
}

Token Lexer::scanOperator() {
    const std::size_t startOffset = offset_;
    const SourceLocation startLocation = currentLocation();
    const char c = advance();

    auto single = [&](TokenKind kind) {
        return makeToken(kind, startOffset, startLocation);
    };

    switch (c) {
        case '+':
            if (peek() == '+') {
                advance();
                return single(TokenKind::PlusPlus);
            }
            if (peek() == '=') {
                advance();
                return single(TokenKind::PlusAssign);
            }
            return single(TokenKind::Plus);
        case '-':
            if (peek() == '-') {
                advance();
                return single(TokenKind::MinusMinus);
            }
            if (peek() == '=') {
                advance();
                return single(TokenKind::MinusAssign);
            }
            return single(TokenKind::Minus);
        case '*':
            if (peek() == '=') {
                advance();
                return single(TokenKind::StarAssign);
            }
            return single(TokenKind::Star);
        case '/':
            if (peek() == '=') {
                advance();
                return single(TokenKind::SlashAssign);
            }
            return single(TokenKind::Slash);
        case '%':
            if (peek() == '=') {
                advance();
                return single(TokenKind::PercentAssign);
            }
            return single(TokenKind::Percent);
        case '^':
            if (peek() == '=') {
                advance();
                return single(TokenKind::CaretAssign);
            }
            return single(TokenKind::Caret);
        case '=':
            if (peek() == '=') {
                advance();
                return single(TokenKind::EqualEqual);
            }
            return single(TokenKind::Assign);
        case '!':
            if (peek() == '=') {
                advance();
                return single(TokenKind::NotEqual);
            }
            return single(TokenKind::Bang);
        case '<':
            if (peek() == '=') {
                advance();
                return single(TokenKind::LessEqual);
            }
            return single(TokenKind::Less);
        case '>':
            if (peek() == '=') {
                advance();
                return single(TokenKind::GreaterEqual);
            }
            return single(TokenKind::Greater);
        case '&':
            if (peek() == '&') {
                advance();
                return single(TokenKind::AmpAmp);
            }
            {
                Token token = single(TokenKind::Invalid);
                report("L001", "unexpected character '" + token.lexeme + "'", token.span);
                return token;
            }
        case '|':
            if (peek() == '|') {
                advance();
                return single(TokenKind::PipePipe);
            }
            {
                Token token = single(TokenKind::Invalid);
                report("L001", "unexpected character '" + token.lexeme + "'", token.span);
                return token;
            }
        case '?':
            return single(TokenKind::Question);
        case ':':
            return single(TokenKind::Colon);
        case '(':
            return single(TokenKind::LParen);
        case ')':
            return single(TokenKind::RParen);
        case '{':
            return single(TokenKind::LBrace);
        case '}':
            return single(TokenKind::RBrace);
        case '[':
            return single(TokenKind::LBracket);
        case ']':
            return single(TokenKind::RBracket);
        case ',':
            return single(TokenKind::Comma);
        case ';':
            return single(TokenKind::Semicolon);
        default:
            return single(TokenKind::Invalid);
    }
}

Token Lexer::makeToken(TokenKind kind, std::size_t startOffset,
                       const SourceLocation& startLocation) const {
    Token token;
    token.kind = kind;
    token.lexeme = source_.substr(startOffset, offset_ - startOffset);
    token.span = spanFrom(startLocation);
    return token;
}

void Lexer::report(std::string code, std::string message, const SourceSpan& span) {
    diagnostics_.report(Diagnostic{Severity::Error, std::move(code), std::move(message), span});
}

}  // namespace bminor
