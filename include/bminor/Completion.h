#ifndef BMINOR_COMPLETION_H
#define BMINOR_COMPLETION_H

#include "bminor/SymbolTable.h"
#include "bminor/Token.h"

#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace bminor {

enum class CompletionContextKind {
    Expression,
    TypeName,
    CallArgument,
};

struct CompletionItem {
    std::string label;
    std::string kind;
    Type type;
    std::string detail;
    int score{0};
};

class CompletionEngine {
public:
    CompletionEngine(const SymbolTable& symbols, const std::vector<Token>& tokens,
                     std::string source);

    [[nodiscard]] CompletionContextKind contextAt(std::size_t offset) const;
    [[nodiscard]] std::vector<const Symbol*> visibleSymbols(std::size_t offset) const;
    [[nodiscard]] std::vector<CompletionItem> complete(std::size_t offset) const;
    [[nodiscard]] std::optional<std::string> hover(std::size_t offset) const;

private:
    [[nodiscard]] const Token* tokenAt(std::size_t offset) const;
    [[nodiscard]] std::optional<std::pair<const Token*, std::size_t>> enclosingCall(
        std::size_t offset) const;
    [[nodiscard]] const Token* previousSignificantToken(std::size_t offset) const;
    [[nodiscard]] const Token* tokenBefore(const Token* token) const;
    [[nodiscard]] std::string prefixAt(std::size_t offset) const;

    const SymbolTable& symbols_;
    const std::vector<Token>& tokens_;
    std::string source_;
};

}  // namespace bminor

#endif  // BMINOR_COMPLETION_H
