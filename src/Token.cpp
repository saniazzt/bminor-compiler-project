#include "bminor/Token.h"

namespace bminor {

const char* tokenKindName(TokenKind kind) {
    switch (kind) {
        case TokenKind::Eof:
            return "EOF";
        case TokenKind::Invalid:
            return "INVALID";
        case TokenKind::Identifier:
            return "IDENT";
        case TokenKind::IntegerLiteral:
            return "INTEGER";
        case TokenKind::StringLiteral:
            return "STRING";
        case TokenKind::CharLiteral:
            return "CHAR";
        case TokenKind::KwArray:
            return "KW_ARRAY";
        case TokenKind::KwBoolean:
            return "KW_BOOLEAN";
        case TokenKind::KwChar:
            return "KW_CHAR";
        case TokenKind::KwElse:
            return "KW_ELSE";
        case TokenKind::KwFalse:
            return "KW_FALSE";
        case TokenKind::KwFor:
            return "KW_FOR";
        case TokenKind::KwFunction:
            return "KW_FUNCTION";
        case TokenKind::KwIf:
            return "KW_IF";
        case TokenKind::KwInteger:
            return "KW_INTEGER";
        case TokenKind::KwPrint:
            return "KW_PRINT";
        case TokenKind::KwReturn:
            return "KW_RETURN";
        case TokenKind::KwString:
            return "KW_STRING";
        case TokenKind::KwTrue:
            return "KW_TRUE";
        case TokenKind::KwVoid:
            return "KW_VOID";
        case TokenKind::KwWhile:
            return "KW_WHILE";
        case TokenKind::Plus:
            return "PLUS";
        case TokenKind::Minus:
            return "MINUS";
        case TokenKind::Star:
            return "STAR";
        case TokenKind::Slash:
            return "SLASH";
        case TokenKind::Percent:
            return "PERCENT";
        case TokenKind::Caret:
            return "CARET";
        case TokenKind::Assign:
            return "ASSIGN";
        case TokenKind::PlusAssign:
            return "PLUS_ASSIGN";
        case TokenKind::MinusAssign:
            return "MINUS_ASSIGN";
        case TokenKind::StarAssign:
            return "STAR_ASSIGN";
        case TokenKind::SlashAssign:
            return "SLASH_ASSIGN";
        case TokenKind::PercentAssign:
            return "PERCENT_ASSIGN";
        case TokenKind::CaretAssign:
            return "CARET_ASSIGN";
        case TokenKind::EqualEqual:
            return "EQEQ";
        case TokenKind::NotEqual:
            return "NOTEQ";
        case TokenKind::Less:
            return "LESS";
        case TokenKind::LessEqual:
            return "LESSEQ";
        case TokenKind::Greater:
            return "GREATER";
        case TokenKind::GreaterEqual:
            return "GREATEREQ";
        case TokenKind::AmpAmp:
            return "ANDAND";
        case TokenKind::PipePipe:
            return "OROR";
        case TokenKind::Bang:
            return "BANG";
        case TokenKind::PlusPlus:
            return "PLUSPLUS";
        case TokenKind::MinusMinus:
            return "MINUSMINUS";
        case TokenKind::Question:
            return "QUESTION";
        case TokenKind::Colon:
            return "COLON";
        case TokenKind::LParen:
            return "LPAREN";
        case TokenKind::RParen:
            return "RPAREN";
        case TokenKind::LBrace:
            return "LBRACE";
        case TokenKind::RBrace:
            return "RBRACE";
        case TokenKind::LBracket:
            return "LBRACKET";
        case TokenKind::RBracket:
            return "RBRACKET";
        case TokenKind::Comma:
            return "COMMA";
        case TokenKind::Semicolon:
            return "SEMICOLON";
        case TokenKind::LineComment:
            return "LINE_COMMENT";
        case TokenKind::BlockComment:
            return "BLOCK_COMMENT";
    }
    return "UNKNOWN";
}

bool isKeyword(TokenKind kind) {
    switch (kind) {
        case TokenKind::KwArray:
        case TokenKind::KwBoolean:
        case TokenKind::KwChar:
        case TokenKind::KwElse:
        case TokenKind::KwFalse:
        case TokenKind::KwFor:
        case TokenKind::KwFunction:
        case TokenKind::KwIf:
        case TokenKind::KwInteger:
        case TokenKind::KwPrint:
        case TokenKind::KwReturn:
        case TokenKind::KwString:
        case TokenKind::KwTrue:
        case TokenKind::KwVoid:
        case TokenKind::KwWhile:
            return true;
        default:
            return false;
    }
}

std::string_view keywordLexeme(TokenKind kind) {
    switch (kind) {
        case TokenKind::KwArray:
            return "array";
        case TokenKind::KwBoolean:
            return "boolean";
        case TokenKind::KwChar:
            return "char";
        case TokenKind::KwElse:
            return "else";
        case TokenKind::KwFalse:
            return "false";
        case TokenKind::KwFor:
            return "for";
        case TokenKind::KwFunction:
            return "function";
        case TokenKind::KwIf:
            return "if";
        case TokenKind::KwInteger:
            return "integer";
        case TokenKind::KwPrint:
            return "print";
        case TokenKind::KwReturn:
            return "return";
        case TokenKind::KwString:
            return "string";
        case TokenKind::KwTrue:
            return "true";
        case TokenKind::KwVoid:
            return "void";
        case TokenKind::KwWhile:
            return "while";
        default:
            return {};
    }
}

bool isComment(TokenKind kind) {
    return kind == TokenKind::LineComment || kind == TokenKind::BlockComment;
}

}  // namespace bminor
