#include "bminor/SymbolTable.h"

#include <algorithm>
#include <limits>
#include <sstream>
#include <utility>

namespace bminor {

const char* symbolKindName(SymbolKind kind) {
    switch (kind) {
        case SymbolKind::Variable:
            return "variable";
        case SymbolKind::Function:
            return "function";
        case SymbolKind::Parameter:
            return "parameter";
    }
    return "variable";
}

std::string Symbol::signatureString() const {
    std::string result = "(";
    for (std::size_t i = 0; i < parameterTypes.size(); ++i) {
        if (i > 0) {
            result += ", ";
        }
        result += parameterTypes[i].toString();
    }
    result += ") -> ";
    result += hasReturnType ? returnType.toString() : "?";
    return result;
}

Scope* SymbolTable::createScope(Scope* parent, SourceSpan span, std::string label) {
    auto scope = std::make_unique<Scope>();
    scope->parent = parent;
    scope->span = span;
    scope->depth = parent ? parent->depth + 1 : 0;
    scope->label = std::move(label);

    Scope* result = scope.get();
    scopes_.push_back(std::move(scope));
    return result;
}

Symbol* SymbolTable::declare(Scope* scope, std::string name, SymbolKind kind,
                             Type type, SourceLocation definition) {
    auto symbol = std::make_unique<Symbol>();
    symbol->name = std::move(name);
    symbol->kind = kind;
    symbol->type = std::move(type);
    symbol->scope = scope;
    symbol->definition = std::move(definition);

    Symbol* result = symbol.get();
    symbols_.push_back(std::move(symbol));
    if (scope != nullptr) {
        scope->symbols[result->name] = result;
    }
    return result;
}

Symbol* SymbolTable::lookup(Scope* scope, const std::string& name) const {
    for (Scope* current = scope; current != nullptr; current = current->parent) {
        const auto found = current->symbols.find(name);
        if (found != current->symbols.end()) {
            return found->second;
        }
    }
    return nullptr;
}

Symbol* SymbolTable::lookupLocal(Scope* scope, const std::string& name) const {
    if (scope == nullptr) {
        return nullptr;
    }
    const auto found = scope->symbols.find(name);
    return found == scope->symbols.end() ? nullptr : found->second;
}

Scope* SymbolTable::globalScope() const {
    return scopes_.empty() ? nullptr : scopes_.front().get();
}

Scope* SymbolTable::scopeAt(std::size_t offset) const {
    Scope* best = nullptr;
    int bestDepth = -1;
    std::size_t bestLength = std::numeric_limits<std::size_t>::max();

    for (const auto& scope : scopes_) {
        if (offset < scope->span.begin.offset || offset > scope->span.end.offset) {
            continue;
        }
        const std::size_t length =
            scope->span.end.offset >= scope->span.begin.offset
                ? scope->span.end.offset - scope->span.begin.offset
                : 0;
        if (scope->depth > bestDepth ||
            (scope->depth == bestDepth && length < bestLength)) {
            best = scope.get();
            bestDepth = scope->depth;
            bestLength = length;
        }
    }

    return best != nullptr ? best : globalScope();
}

void SymbolTable::bindToken(const Token& token, Symbol* symbol) {
    if (symbol != nullptr) {
        tokenSymbols_[token.index] = symbol;
    }
}

Symbol* SymbolTable::symbolForToken(const Token& token) const {
    const auto found = tokenSymbols_.find(token.index);
    return found == tokenSymbols_.end() ? nullptr : found->second;
}

const std::vector<std::unique_ptr<Symbol>>& SymbolTable::symbols() const {
    return symbols_;
}

const std::vector<std::unique_ptr<Scope>>& SymbolTable::scopes() const {
    return scopes_;
}

std::string SymbolTable::dump() const {
    std::ostringstream out;
    for (const auto& scope : scopes_) {
        out << "scope " << (scope->label.empty() ? "<anonymous>" : scope->label)
            << " depth=" << scope->depth << " [" << scope->span.begin.line << ':'
            << scope->span.begin.column << " - " << scope->span.end.line << ':'
            << scope->span.end.column << "]\n";

        std::vector<const Symbol*> ordered;
        ordered.reserve(scope->symbols.size());
        for (const auto& entry : scope->symbols) {
            ordered.push_back(entry.second);
        }
        std::sort(ordered.begin(), ordered.end(),
                  [](const Symbol* lhs, const Symbol* rhs) {
                      return lhs->name < rhs->name;
                  });

        for (const Symbol* symbol : ordered) {
            out << "  " << symbolKindName(symbol->kind) << ' ' << symbol->name
                << " : " << symbol->type.toString() << " def="
                << symbol->definition.line << ':' << symbol->definition.column
                << " refs=" << symbol->references.size()
                << " init=" << (symbol->isInitialized ? "yes" : "no")
                << " used=" << (symbol->isUsed ? "yes" : "no");
            if (symbol->kind == SymbolKind::Function) {
                out << " signature=" << symbol->signatureString();
            }
            out << '\n';
        }
    }
    return out.str();
}

}  // namespace bminor
