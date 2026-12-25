#include "bminor/Completion.h"

#include <unordered_set>
#include <utility>

namespace bminor {

namespace {

bool isSkipped(TokenKind kind) {
    return kind == TokenKind::LineComment || kind == TokenKind::BlockComment ||
           kind == TokenKind::Eof;
}

}  // namespace

CompletionEngine::CompletionEngine(const SymbolTable& symbols,
                                   const std::vector<Token>& tokens,
                                   std::string source)
    : symbols_(symbols), tokens_(tokens), source_(std::move(source)) {}

const Token* CompletionEngine::previousSignificantToken(std::size_t offset) const {
    const Token* previous = nullptr;
    for (const Token& token : tokens_) {
        if (isSkipped(token.kind)) {
            continue;
        }
        if (token.span.end.offset <= offset) {
            previous = &token;
        } else if (token.span.begin.offset >= offset) {
            break;
        }
    }
    return previous;
}

const Token* CompletionEngine::tokenBefore(const Token* token) const {
    if (token == nullptr) {
        return nullptr;
    }

    for (std::size_t i = 0; i < tokens_.size(); ++i) {
        if (&tokens_[i] != token) {
            continue;
        }
        for (std::size_t j = i; j > 0; --j) {
            const Token& candidate = tokens_[j - 1];
            if (!isSkipped(candidate.kind)) {
                return &candidate;
            }
        }
        return nullptr;
    }
    return nullptr;
}

std::optional<std::pair<const Token*, std::size_t>> CompletionEngine::enclosingCall(
    std::size_t offset) const {
    std::vector<std::size_t> stack;

    for (std::size_t i = 0; i < tokens_.size(); ++i) {
        const Token& token = tokens_[i];
        if (isSkipped(token.kind)) {
            continue;
        }
        if (token.span.begin.offset >= offset) {
            break;
        }
        if (token.kind == TokenKind::LParen) {
            stack.push_back(i);
        } else if (token.kind == TokenKind::RParen && !stack.empty()) {
            stack.pop_back();
        }
    }

    if (stack.empty()) {
        return std::nullopt;
    }

    const std::size_t openIndex = stack.back();
    const Token* callee = tokenBefore(&tokens_[openIndex]);
    if (callee == nullptr || callee->kind != TokenKind::Identifier) {
        return std::nullopt;
    }

    std::size_t argumentIndex = 0;
    int depth = 0;
    for (std::size_t i = openIndex + 1; i < tokens_.size(); ++i) {
        const Token& token = tokens_[i];
        if (token.span.begin.offset >= offset) {
            break;
        }
        if (isSkipped(token.kind)) {
            continue;
        }
        switch (token.kind) {
            case TokenKind::LParen:
            case TokenKind::LBracket:
            case TokenKind::LBrace:
                ++depth;
                break;
            case TokenKind::RParen:
            case TokenKind::RBracket:
            case TokenKind::RBrace:
                if (depth > 0) {
                    --depth;
                }
                break;
            case TokenKind::Comma:
                if (depth == 0) {
                    ++argumentIndex;
                }
                break;
            default:
                break;
        }
    }

    return std::make_pair(callee, argumentIndex);
}

CompletionContextKind CompletionEngine::contextAt(std::size_t offset) const {
    const Token* previous = previousSignificantToken(offset);
    if (previous != nullptr && previous->kind == TokenKind::Colon) {
        const Token* beforeColon = tokenBefore(previous);
        if (beforeColon != nullptr && beforeColon->kind == TokenKind::Identifier) {
            const Token* beforeName = tokenBefore(beforeColon);
            if (beforeName == nullptr || beforeName->kind != TokenKind::Question) {
                return CompletionContextKind::TypeName;
            }
        }
    }

    if (enclosingCall(offset).has_value()) {
        return CompletionContextKind::CallArgument;
    }

    return CompletionContextKind::Expression;
}

std::vector<const Symbol*> CompletionEngine::visibleSymbols(std::size_t offset) const {
    std::vector<const Symbol*> result;
    std::unordered_set<std::string> seen;

    Scope* scope = symbols_.scopeAt(offset);
    for (Scope* current = scope; current != nullptr; current = current->parent) {
        for (const auto& entry : current->symbols) {
            if (seen.insert(entry.first).second) {
                result.push_back(entry.second);
            }
        }
    }

    return result;
}

std::vector<CompletionItem> CompletionEngine::complete(std::size_t offset) const {
    std::vector<CompletionItem> items;

    if (contextAt(offset) == CompletionContextKind::TypeName) {
        for (const auto& entry :
             std::vector<std::pair<std::string, std::string>>{
                 {"integer", "integer type"},
                 {"boolean", "boolean type"},
                 {"char", "character type"},
                 {"string", "string type"},
                 {"void", "void return type"},
                 {"array", "array[N] element-type"},
             }) {
            CompletionItem item;
            item.label = entry.first;
            item.kind = "type";
            item.detail = entry.second;
            items.push_back(std::move(item));
        }
        return items;
    }

    for (const Symbol* symbol : visibleSymbols(offset)) {
        CompletionItem item;
        item.label = symbol->name;
        item.kind = symbolKindName(symbol->kind);
        item.type = symbol->type;
        item.detail = symbol->kind == SymbolKind::Function
                          ? symbol->signatureString()
                          : symbol->type.toString();
        items.push_back(std::move(item));
    }

    return items;
}

}  // namespace bminor
