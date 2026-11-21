#include "TestHarness.h"

#include "bminor/Diagnostic.h"
#include "bminor/Lexer.h"
#include "bminor/Token.h"

#include <string>
#include <vector>

namespace {

std::vector<bminor::Token> lex(const std::string& source, bminor::DiagnosticEngine& diagnostics) {
    bminor::Lexer lexer(source, "test.bminor", diagnostics);
    return lexer.tokenize();
}

}  // namespace

TEST(KeywordsWinOverIdentifiers) {
    bminor::DiagnosticEngine diagnostics;
    const auto tokens = lex("if ifx integer integerx _count x1", diagnostics);

    CHECK_EQ(tokens.size(), std::size_t{7});
    CHECK(tokens[0].kind == bminor::TokenKind::KwIf);
    CHECK(tokens[1].kind == bminor::TokenKind::Identifier);
    CHECK(tokens[2].kind == bminor::TokenKind::KwInteger);
    CHECK(tokens[3].kind == bminor::TokenKind::Identifier);
    CHECK(tokens[4].kind == bminor::TokenKind::Identifier);
    CHECK(tokens[5].kind == bminor::TokenKind::Identifier);
    CHECK(tokens[6].kind == bminor::TokenKind::Eof);
    CHECK(!diagnostics.hasErrors());
}

TEST(OperatorsUseMaximalMunch) {
    bminor::DiagnosticEngine diagnostics;
    const auto tokens = lex("<= < = ++ + += == = && &", diagnostics);

    CHECK_EQ(tokens.size(), std::size_t{11});
    CHECK(tokens[0].kind == bminor::TokenKind::LessEqual);
    CHECK(tokens[1].kind == bminor::TokenKind::Less);
    CHECK(tokens[2].kind == bminor::TokenKind::Assign);
    CHECK(tokens[3].kind == bminor::TokenKind::PlusPlus);
    CHECK(tokens[4].kind == bminor::TokenKind::Plus);
    CHECK(tokens[5].kind == bminor::TokenKind::PlusAssign);
    CHECK(tokens[6].kind == bminor::TokenKind::EqualEqual);
    CHECK(tokens[7].kind == bminor::TokenKind::Assign);
    CHECK(tokens[8].kind == bminor::TokenKind::AmpAmp);
    CHECK(tokens[9].kind == bminor::TokenKind::Invalid);
    CHECK(tokens[10].kind == bminor::TokenKind::Eof);
    CHECK(diagnostics.hasErrors());
}

TEST(IntegerLiteralsAndPositions) {
    bminor::DiagnosticEngine diagnostics;
    const auto tokens = lex("if\nx 42", diagnostics);

    CHECK_EQ(tokens.size(), std::size_t{4});
    CHECK(tokens[0].kind == bminor::TokenKind::KwIf);
    CHECK_EQ(tokens[0].span.begin.line, 1);
    CHECK_EQ(tokens[0].span.begin.column, 1);
    CHECK(tokens[1].kind == bminor::TokenKind::Identifier);
    CHECK_EQ(tokens[1].span.begin.line, 2);
    CHECK_EQ(tokens[1].span.begin.column, 1);
    CHECK(tokens[2].kind == bminor::TokenKind::IntegerLiteral);
    CHECK_EQ(tokens[2].lexeme, std::string{"42"});
    CHECK_EQ(tokens[2].span.begin.column, 3);
    CHECK(!diagnostics.hasErrors());
}

TEST(InvalidCharacterIsReportedAndSkipped) {
    bminor::DiagnosticEngine diagnostics;
    const auto tokens = lex("@x", diagnostics);

    CHECK_EQ(tokens.size(), std::size_t{3});
    CHECK(tokens[0].kind == bminor::TokenKind::Invalid);
    CHECK_EQ(tokens[0].lexeme, std::string{"@"});
    CHECK(tokens[1].kind == bminor::TokenKind::Identifier);
    CHECK(diagnostics.hasErrors());
    CHECK_EQ(diagnostics.size(), std::size_t{1});
    CHECK_EQ(diagnostics.diagnostics().front().code, std::string{"L001"});
}

TEST(EmptyInputProducesEof) {
    bminor::DiagnosticEngine diagnostics;
    const auto tokens = lex("", diagnostics);

    CHECK_EQ(tokens.size(), std::size_t{1});
    CHECK(tokens[0].kind == bminor::TokenKind::Eof);
    CHECK_EQ(tokens[0].span.begin.line, 1);
    CHECK_EQ(tokens[0].span.begin.column, 1);
}

int main() {
    return test::runAll();
}
