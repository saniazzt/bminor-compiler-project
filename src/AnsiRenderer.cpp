#include "bminor/AnsiRenderer.h"

#include <cstddef>

namespace bminor {

namespace {

const char* ansiCode(HighlightClass highlightClass) {
    switch (highlightClass) {
        case HighlightClass::Keyword:
            return "\033[1;34m";
        case HighlightClass::Type:
            return "\033[36m";
        case HighlightClass::Variable:
            return "\033[0m";
        case HighlightClass::Function:
            return "\033[33m";
        case HighlightClass::Number:
        case HighlightClass::Boolean:
            return "\033[38;5;208m";
        case HighlightClass::String:
        case HighlightClass::Char:
            return "\033[32m";
        case HighlightClass::Operator:
            return "\033[90m";
        case HighlightClass::Comment:
            return "\033[3;90m";
        case HighlightClass::Error:
            return "\033[4;31m";
        case HighlightClass::Punctuation:
        case HighlightClass::Unknown:
            return "\033[0m";
    }
    return "\033[0m";
}

}  // namespace

std::string renderAnsi(const std::string& source, const std::vector<Token>& tokens,
                       const std::vector<HighlightClass>& classes) {
    std::string output;
    std::size_t cursor = 0;

    for (std::size_t i = 0; i < tokens.size(); ++i) {
        const Token& token = tokens[i];
        if (token.kind == TokenKind::Eof) {
            break;
        }

        const std::size_t begin = token.span.begin.offset;
        const std::size_t end = token.span.end.offset;
        if (begin < cursor || begin > source.size() || end > source.size()) {
            continue;
        }

        output.append(source, cursor, begin - cursor);
        const HighlightClass highlightClass =
            i < classes.size() ? classes[i] : defaultHighlightClass(token.kind);
        output += ansiCode(highlightClass);
        output.append(source, begin, end - begin);
        output += "\033[0m";
        cursor = end;
    }

    if (cursor < source.size()) {
        output.append(source, cursor, source.size() - cursor);
    }

    return output;
}

}  // namespace bminor
