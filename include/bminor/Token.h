#ifndef BMINOR_TOKEN_H
#define BMINOR_TOKEN_H

#include "bminor/SourceLocation.h"

#include <cstddef>
#include <string>
#include <string_view>

namespace bminor {

enum class TokenKind {
    Eof,
    Invalid,

    Identifier,
    IntegerLiteral,
    StringLiteral,
    CharLiteral,

    KwArray,
    KwBoolean,
    KwChar,
    KwElse,
    KwFalse,
    KwFor,
    KwFunction,
    KwIf,
    KwInteger,
    KwPrint,
    KwReturn,
    KwString,
    KwTrue,
    KwVoid,
    KwWhile,

    Plus,
    Minus,
    Star,
    Slash,
    Percent,
    Caret,
    Assign,
    PlusAssign,
    MinusAssign,
    StarAssign,
    SlashAssign,
    PercentAssign,
    CaretAssign,
    EqualEqual,
    NotEqual,
    Less,
    LessEqual,
    Greater,
    GreaterEqual,
    AmpAmp,
    PipePipe,
    Bang,
    PlusPlus,
    MinusMinus,
    Question,
    Colon,

    LParen,
    RParen,
    LBrace,
    RBrace,
    LBracket,
    RBracket,
    Comma,
    Semicolon,

    LineComment,
    BlockComment,
};

struct Token {
    TokenKind kind{TokenKind::Invalid};
    std::string lexeme;
    SourceSpan span;
    std::size_t index{0};

    [[nodiscard]] bool is(TokenKind expected) const { return kind == expected; }
};

[[nodiscard]] const char* tokenKindName(TokenKind kind);
[[nodiscard]] bool isKeyword(TokenKind kind);
[[nodiscard]] std::string_view keywordLexeme(TokenKind kind);
[[nodiscard]] bool isComment(TokenKind kind);

}  // namespace bminor

#endif  // BMINOR_TOKEN_H
