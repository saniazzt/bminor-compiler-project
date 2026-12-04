#include "TestHarness.h"

#include "bminor/AnsiRenderer.h"
#include "bminor/Ast.h"
#include "bminor/Diagnostic.h"
#include "bminor/Highlight.h"
#include "bminor/HtmlRenderer.h"
#include "bminor/Lexer.h"
#include "bminor/Parser.h"
#include "bminor/Token.h"

#include <memory>
#include <string>
#include <vector>

namespace {

struct Analysis {
    bminor::DiagnosticEngine diagnostics;
    std::vector<bminor::Token> tokens;
    std::unique_ptr<bminor::Program> program;
    std::vector<bminor::HighlightClass> classes;
};

Analysis analyse(const std::string& source) {
    Analysis result;
    bminor::Lexer lexer(source, "test.bminor", result.diagnostics);
    result.tokens = lexer.tokenize(true);
    bminor::Parser parser(result.tokens, result.diagnostics);
    result.program = parser.parseProgram();
    if (result.program) {
        result.classes = bminor::computeHighlightClasses(*result.program, result.tokens);
    }
    return result;
}

}  // namespace

TEST(AnsiRendererUsesTheExpectedColors) {
    auto result = analyse("f: function integer(x: integer) = { return x + 1; }");

    const std::string output =
        bminor::renderAnsi("f: function integer(x: integer) = { return x + 1; }",
                           result.tokens, result.classes);

    CHECK(output.find("\033[1;34mfunction\033[0m") != std::string::npos);
    CHECK(output.find("\033[33mf\033[0m") != std::string::npos);
    CHECK(output.find("\033[36minteger\033[0m") != std::string::npos);
    CHECK(output.find("\033[38;5;208m1\033[0m") != std::string::npos);
}

TEST(HtmlRendererProducesStandaloneDocumentAndEscapesSource) {
    const std::string source = "f: function boolean(x: integer) = { return x < 10; }";
    auto result = analyse(source);

    const std::string html =
        bminor::renderHtml(source, result.tokens, result.classes, "demo.bminor");

    CHECK(html.find("<!doctype html>") != std::string::npos);
    CHECK(html.find("<pre class=\"bminor\"><code>") != std::string::npos);
    CHECK(html.find("<span class=\"kw\">function</span>") != std::string::npos);
    CHECK(html.find("<span class=\"func\">f</span>") != std::string::npos);
    CHECK(html.find("<span class=\"lit num\">10</span>") != std::string::npos);
    CHECK(html.find("&lt;") != std::string::npos);
    CHECK(html.find("<script") == std::string::npos);
}

TEST(CommentsAreHighlighted) {
    const std::string source = "// hello\nf: function void() = { return; }";
    auto result = analyse(source);

    const std::string html =
        bminor::renderHtml(source, result.tokens, result.classes, "comments.bminor");

    CHECK(html.find("<span class=\"comment\">// hello</span>") != std::string::npos);
}

TEST(InvalidTokenIsHighlightedAsAnError) {
    const std::string source = "f: function void() = { @ }";
    auto result = analyse(source);

    const std::string html =
        bminor::renderHtml(source, result.tokens, result.classes, "invalid.bminor");

    CHECK(result.diagnostics.hasErrors());
    CHECK(html.find("<span class=\"error\">@</span>") != std::string::npos);
}

TEST(HtmlCanLinkAnExternalStylesheet) {
    const std::string source = "x: integer = 1;";
    auto result = analyse(source);

    const std::string html = bminor::renderHtml(source, result.tokens, result.classes,
                                                "linked.bminor", "custom.css");

    CHECK(html.find("<link rel=\"stylesheet\" href=\"custom.css\">") !=
          std::string::npos);
}

int main() {
    return test::runAll();
}
