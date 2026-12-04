#include "bminor/Highlight.h"

#include "bminor/Ast.h"
#include "bminor/NameClassifier.h"

#include <vector>

namespace bminor {

namespace {

bool isOperatorToken(TokenKind kind) {
    switch (kind) {
        case TokenKind::Plus:
        case TokenKind::Minus:
        case TokenKind::Star:
        case TokenKind::Slash:
        case TokenKind::Percent:
        case TokenKind::Caret:
        case TokenKind::Assign:
        case TokenKind::PlusAssign:
        case TokenKind::MinusAssign:
        case TokenKind::StarAssign:
        case TokenKind::SlashAssign:
        case TokenKind::PercentAssign:
        case TokenKind::CaretAssign:
        case TokenKind::EqualEqual:
        case TokenKind::NotEqual:
        case TokenKind::Less:
        case TokenKind::LessEqual:
        case TokenKind::Greater:
        case TokenKind::GreaterEqual:
        case TokenKind::AmpAmp:
        case TokenKind::PipePipe:
        case TokenKind::Bang:
        case TokenKind::PlusPlus:
        case TokenKind::MinusMinus:
        case TokenKind::Question:
            return true;
        default:
            return false;
    }
}

bool isTypeKeyword(TokenKind kind) {
    switch (kind) {
        case TokenKind::KwArray:
        case TokenKind::KwBoolean:
        case TokenKind::KwChar:
        case TokenKind::KwInteger:
        case TokenKind::KwString:
        case TokenKind::KwVoid:
            return true;
        default:
            return false;
    }
}

}  // namespace

HighlightClass defaultHighlightClass(TokenKind kind) {
    if (kind == TokenKind::KwTrue || kind == TokenKind::KwFalse) {
        return HighlightClass::Boolean;
    }
    if (isTypeKeyword(kind)) {
        return HighlightClass::Type;
    }
    if (isKeyword(kind)) {
        return HighlightClass::Keyword;
    }
    if (isOperatorToken(kind)) {
        return HighlightClass::Operator;
    }

    switch (kind) {
        case TokenKind::Identifier:
            return HighlightClass::Variable;
        case TokenKind::IntegerLiteral:
            return HighlightClass::Number;
        case TokenKind::StringLiteral:
            return HighlightClass::String;
        case TokenKind::CharLiteral:
            return HighlightClass::Char;
        case TokenKind::LineComment:
        case TokenKind::BlockComment:
            return HighlightClass::Comment;
        case TokenKind::Invalid:
            return HighlightClass::Error;
        case TokenKind::LParen:
        case TokenKind::RParen:
        case TokenKind::LBrace:
        case TokenKind::RBrace:
        case TokenKind::LBracket:
        case TokenKind::RBracket:
        case TokenKind::Comma:
        case TokenKind::Semicolon:
        case TokenKind::Colon:
            return HighlightClass::Punctuation;
        default:
            return HighlightClass::Unknown;
    }
}

std::vector<HighlightClass> computeHighlightClasses(Program& program,
                                                    const std::vector<Token>& tokens) {
    NameClassifier classifier;
    std::vector<HighlightClass> classes = classifier.classify(program, tokens.size());

    for (std::size_t i = 0; i < tokens.size(); ++i) {
        if (classes[i] == HighlightClass::Unknown) {
            classes[i] = defaultHighlightClass(tokens[i].kind);
        }
    }

    return classes;
}

const char* highlightClassCss(HighlightClass highlightClass) {
    switch (highlightClass) {
        case HighlightClass::Keyword:
            return "kw";
        case HighlightClass::Type:
            return "type";
        case HighlightClass::Variable:
            return "ident";
        case HighlightClass::Function:
            return "func";
        case HighlightClass::Number:
            return "lit num";
        case HighlightClass::String:
            return "lit str";
        case HighlightClass::Char:
            return "lit chr";
        case HighlightClass::Boolean:
            return "lit bool";
        case HighlightClass::Operator:
            return "op";
        case HighlightClass::Comment:
            return "comment";
        case HighlightClass::Error:
            return "error";
        case HighlightClass::Punctuation:
            return "punct";
        case HighlightClass::Unknown:
            return "ident";
    }
    return "ident";
}

}  // namespace bminor
