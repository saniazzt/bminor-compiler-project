#ifndef BMINOR_PARSER_H
#define BMINOR_PARSER_H

#include "bminor/Ast.h"
#include "bminor/Diagnostic.h"
#include "bminor/Token.h"

#include <cstddef>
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
    std::unique_ptr<BlockStmt> parseBlockPlaceholder();

    [[nodiscard]] SourceSpan spanFrom(const Token& begin, const Token& end) const;

    std::vector<Token> tokens_;
    DiagnosticEngine& diagnostics_;
    std::size_t position_{0};
};

}  // namespace bminor

#endif  // BMINOR_PARSER_H
