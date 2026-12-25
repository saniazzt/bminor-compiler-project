#include "SemanticTestUtils.h"
#include "TestHarness.h"

#include "bminor/Completion.h"

#include <algorithm>
#include <string>

namespace {

bool hasLabel(const std::vector<bminor::CompletionItem>& items, const std::string& label) {
    return std::any_of(items.begin(), items.end(), [&label](const auto& item) {
        return item.label == label;
    });
}

}  // namespace

TEST(TypePositionDetectsTypeContext) {
    Analysis analysis("f: function void() = {\n  x: integer;\n}\n");
    bminor::CompletionEngine engine(*analysis.symbols, analysis.tokens, analysis.source);

    const std::size_t typeOffset = analysis.source.find("integer");
    CHECK(engine.contextAt(typeOffset) == bminor::CompletionContextKind::TypeName);
    const auto items = engine.complete(typeOffset);
    CHECK(hasLabel(items, "integer"));
    CHECK(hasLabel(items, "boolean"));
}

TEST(ExpressionCompletionIncludesVisibleSymbols) {
    Analysis analysis(
        "x: integer = 1;\n"
        "f: function integer(p: integer) = {\n"
        "  y: integer = p;\n"
        "  print x, y;\n"
        "  return f(p);\n"
        "}\n");
    bminor::CompletionEngine engine(*analysis.symbols, analysis.tokens, analysis.source);

    const std::size_t offset = analysis.source.find("print x") + 6;
    const auto items = engine.complete(offset);
    CHECK(hasLabel(items, "x"));
    CHECK(hasLabel(items, "p"));
    CHECK(hasLabel(items, "y"));
    CHECK(hasLabel(items, "f"));
}

TEST(PrefixFiltersCompletions) {
    Analysis analysis(
        "f: function void() = {\n"
        "  alpha: integer = 1;\n"
        "  beta: integer = 2;\n"
        "  print alpha;\n"
        "}\n");
    bminor::CompletionEngine engine(*analysis.symbols, analysis.tokens, analysis.source);

    const std::size_t use = analysis.source.rfind("alpha");
    const auto items = engine.complete(use + 2);
    CHECK(hasLabel(items, "alpha"));
    CHECK(!hasLabel(items, "beta"));
}

TEST(CallArgumentCompletionFiltersByParameterType) {
    Analysis analysis(
        "add: function integer(a: integer, b: boolean) = { return a; }\n"
        "f: function void() = {\n"
        "  count: integer = 1;\n"
        "  flag: boolean = true;\n"
        "  print add(count, flag);\n"
        "}\n");
    bminor::CompletionEngine engine(*analysis.symbols, analysis.tokens, analysis.source);

    const std::size_t callArgument = analysis.source.rfind("flag");
    CHECK(engine.contextAt(callArgument) == bminor::CompletionContextKind::CallArgument);
    const auto items = engine.complete(callArgument);
    CHECK(hasLabel(items, "flag"));
    CHECK(hasLabel(items, "true"));
    CHECK(!hasLabel(items, "count"));
}

TEST(HoverShowsVariableInformation) {
    Analysis analysis(
        "x: integer = 1;\n"
        "f: function void() = { print x; }\n");
    bminor::CompletionEngine engine(*analysis.symbols, analysis.tokens, analysis.source);

    const std::size_t use = analysis.source.rfind("x");
    const auto info = engine.hover(use);
    CHECK(info.has_value());
    if (info.has_value()) {
        CHECK(info->find("x") != std::string::npos);
        CHECK(info->find("integer") != std::string::npos);
        CHECK(info->find("definition:") != std::string::npos);
        CHECK(info->find("references: 1") != std::string::npos);
    }
}

TEST(HoverShowsFunctionSignature) {
    Analysis analysis(
        "add: function integer(a: integer, b: integer) = { return a + b; }\n"
        "f: function void() = { print add(1, 2); }\n");
    bminor::CompletionEngine engine(*analysis.symbols, analysis.tokens, analysis.source);

    const std::size_t call = analysis.source.rfind("add");
    const auto info = engine.hover(call);
    CHECK(info.has_value());
    if (info.has_value()) {
        CHECK(info->find("function") != std::string::npos);
        CHECK(info->find("(integer, integer) -> integer") != std::string::npos);
        CHECK(info->find("signature:") != std::string::npos);
    }
}

TEST(HoverOnDeclarationNameWorks) {
    Analysis analysis("answer: integer = 42;");
    bminor::CompletionEngine engine(*analysis.symbols, analysis.tokens, analysis.source);

    const auto info = engine.hover(analysis.source.find("answer"));
    CHECK(info.has_value());
    if (info.has_value()) {
        CHECK(info->find("answer") != std::string::npos);
        CHECK(info->find("kind: variable") != std::string::npos);
    }
}

int main() {
    return test::runAll();
}
