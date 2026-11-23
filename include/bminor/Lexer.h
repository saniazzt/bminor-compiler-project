#ifndef BMINOR_LEXER_H
#define BMINOR_LEXER_H

#include "bminor/Diagnostic.h"
#include "bminor/Token.h"

#include <cstddef>
#include <string>
#include <vector>

namespace bminor {

class Lexer {
public:
    Lexer(std::string source, std::string filename, DiagnosticEngine& diagnostics);

    std::vector<Token> tokenize(bool keepComments = true);

private:
    [[nodiscard]] bool atEnd() const;
    [[nodiscard]] char peek(std::size_t lookahead = 0) const;
    char advance();
    [[nodiscard]] SourceLocation currentLocation() const;
    [[nodiscard]] SourceSpan spanFrom(const SourceLocation& begin) const;

    void skipWhitespace();
    Token scanIdentifierOrKeyword();
    Token scanNumber();
    Token scanString();
    Token scanChar();
    Token scanLineComment();
    Token scanBlockComment();
    Token scanOperator();
    Token makeToken(TokenKind kind, std::size_t startOffset, const SourceLocation& startLocation) const;

    void report(std::string code, std::string message, const SourceSpan& span);

    std::string source_;
    std::string filename_;
    DiagnosticEngine& diagnostics_;
    std::size_t offset_{0};
    int line_{1};
    int column_{1};
};

}  // namespace bminor

#endif  // BMINOR_LEXER_H
