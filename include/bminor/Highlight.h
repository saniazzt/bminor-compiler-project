#ifndef BMINOR_HIGHLIGHT_H
#define BMINOR_HIGHLIGHT_H

#include "bminor/Token.h"

#include <cstddef>
#include <vector>

namespace bminor {

struct Program;

enum class HighlightClass {
    Unknown,
    Keyword,
    Type,
    Variable,
    Function,
    Number,
    String,
    Char,
    Boolean,
    Operator,
    Comment,
    Error,
    Punctuation,
};

/// Computes a highlight class for every token. Names are resolved through the
/// AST, so a call target is a Function and a variable is a Variable even when
/// both have the same spelling in different scopes.
[[nodiscard]] std::vector<HighlightClass> computeHighlightClasses(
    Program& program, const std::vector<Token>& tokens);

[[nodiscard]] HighlightClass defaultHighlightClass(TokenKind kind);

[[nodiscard]] const char* highlightClassCss(HighlightClass highlightClass);

}  // namespace bminor

#endif  // BMINOR_HIGHLIGHT_H
