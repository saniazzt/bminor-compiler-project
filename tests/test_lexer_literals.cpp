#include "TestHarness.h"

#include "bminor/Diagnostic.h"
#include "bminor/Lexer.h"
#include "bminor/Token.h"

#include <string>
#include <vector>

namespace {

std::vector<bminor::Token> lex(const std::string& source, bminor::DiagnosticEngine& diagnostics,
                               bool keepComments = true) {
    bminor::Lexer lexer(source, "test.bminor", diagnostics);
    return lexer.tokenize(keepComments);
}

}  // namespace

TEST(StringAndCharLiterals) {
    bminor::DiagnosticEngine diagnostics;
    const auto tokens = lex(R"("hello\n" 'a' '\n')", diagnostics);

    CHECK_EQ(tokens.size(), std::size_t{4});
    CHECK(tokens[0].kind == bminor::TokenKind::StringLiteral);
    CHECK_EQ(tokens[0].lexeme, std::string{"\"hello\\n\""});
    CHECK(tokens[1].kind == bminor::TokenKind::CharLiteral);
    CHECK_EQ(tokens[1].lexeme, std::string{"'a'"});
    CHECK(tokens[2].kind == bminor::TokenKind::CharLiteral);
    CHECK_EQ(tokens[2].lexeme, std::string{"'\\n'"});
    CHECK(tokens[3].kind == bminor::TokenKind::Eof);
    CHECK(!diagnostics.hasErrors());
}

TEST(CommentsAreTokensWhenRequested) {
    bminor::DiagnosticEngine diagnostics;
    const auto tokens = lex("// line\n/* block */ x", diagnostics, true);

    CHECK_EQ(tokens.size(), std::size_t{4});
    CHECK(tokens[0].kind == bminor::TokenKind::LineComment);
    CHECK_EQ(tokens[0].lexeme, std::string{"// line"});
    CHECK(tokens[1].kind == bminor::TokenKind::BlockComment);
    CHECK_EQ(tokens[1].lexeme, std::string{"/* block */"});
    CHECK(tokens[2].kind == bminor::TokenKind::Identifier);
    CHECK(tokens[3].kind == bminor::TokenKind::Eof);
    CHECK(!diagnostics.hasErrors());
}

TEST(CommentsCanBeFilteredOut) {
    bminor::DiagnosticEngine diagnostics;
    const auto tokens = lex("// line\n/* block */ x", diagnostics, false);

    CHECK_EQ(tokens.size(), std::size_t{2});
    CHECK(tokens[0].kind == bminor::TokenKind::Identifier);
    CHECK(tokens[1].kind == bminor::TokenKind::Eof);
}

TEST(UnterminatedStringRecoversAtNewline) {
    bminor::DiagnosticEngine diagnostics;
    const auto tokens = lex("\"abc\nx", diagnostics);

    CHECK_EQ(tokens.size(), std::size_t{3});
    CHECK(tokens[0].kind == bminor::TokenKind::Invalid);
    CHECK(tokens[1].kind == bminor::TokenKind::Identifier);
    CHECK(tokens[2].kind == bminor::TokenKind::Eof);
    CHECK(diagnostics.hasErrors());
    CHECK_EQ(diagnostics.diagnostics().front().code, std::string{"L002"});
}

TEST(UnterminatedBlockCommentReportsError) {
    bminor::DiagnosticEngine diagnostics;
    const auto tokens = lex("/* abc", diagnostics);

    CHECK_EQ(tokens.size(), std::size_t{2});
    CHECK(tokens[0].kind == bminor::TokenKind::Invalid);
    CHECK(tokens[1].kind == bminor::TokenKind::Eof);
    CHECK(diagnostics.hasErrors());
    CHECK_EQ(diagnostics.diagnostics().front().code, std::string{"L004"});
}

TEST(CharLiteralRequiresExactlyOneCharacter) {
    bminor::DiagnosticEngine diagnostics;
    const auto tokens = lex("'ab'", diagnostics);

    CHECK_EQ(tokens.size(), std::size_t{2});
    CHECK(tokens[0].kind == bminor::TokenKind::Invalid);
    CHECK(tokens[1].kind == bminor::TokenKind::Eof);
    CHECK(diagnostics.hasErrors());
    CHECK_EQ(diagnostics.diagnostics().front().code, std::string{"L006"});
}

TEST(PositionsAdvanceAcrossBlockComments) {
    bminor::DiagnosticEngine diagnostics;
    const auto tokens = lex("/* a\nb */x", diagnostics);

    CHECK_EQ(tokens.size(), std::size_t{3});
    CHECK(tokens[0].kind == bminor::TokenKind::BlockComment);
    CHECK(tokens[1].kind == bminor::TokenKind::Identifier);
    CHECK_EQ(tokens[1].span.begin.line, 2);
    CHECK_EQ(tokens[1].span.begin.column, 5);
}

int main() {
    return test::runAll();
}
