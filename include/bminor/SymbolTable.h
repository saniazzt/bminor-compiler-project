#ifndef BMINOR_SYMBOL_TABLE_H
#define BMINOR_SYMBOL_TABLE_H

#include "bminor/SourceLocation.h"
#include "bminor/Token.h"
#include "bminor/Type.h"

#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace bminor {

struct Scope;

enum class SymbolKind {
    Variable,
    Function,
    Parameter,
};

struct Symbol {
    std::string name;
    SymbolKind kind{SymbolKind::Variable};
    Type type;
    Scope* scope{nullptr};
    SourceLocation definition;
    std::vector<SourceLocation> references;

    std::vector<Type> parameterTypes;
    Type returnType;
    bool hasReturnType{false};
    bool isInitialized{false};
    bool isUsed{false};
    bool isDefinition{false};

    [[nodiscard]] std::string signatureString() const;
};

struct Scope {
    Scope* parent{nullptr};
    SourceSpan span;
    int depth{0};
    std::string label;
    std::unordered_map<std::string, Symbol*> symbols;
};

class SymbolTable {
public:
    Scope* createScope(Scope* parent, SourceSpan span, std::string label);
    Symbol* declare(Scope* scope, std::string name, SymbolKind kind, Type type,
                    SourceLocation definition);

    [[nodiscard]] Symbol* lookup(Scope* scope, const std::string& name) const;
    [[nodiscard]] Symbol* lookupLocal(Scope* scope, const std::string& name) const;
    [[nodiscard]] Scope* globalScope() const;
    [[nodiscard]] Scope* scopeAt(std::size_t offset) const;

    void bindToken(const Token& token, Symbol* symbol);
    [[nodiscard]] Symbol* symbolForToken(const Token& token) const;

    [[nodiscard]] const std::vector<std::unique_ptr<Symbol>>& symbols() const;
    [[nodiscard]] const std::vector<std::unique_ptr<Scope>>& scopes() const;

    [[nodiscard]] std::string dump() const;

private:
    std::vector<std::unique_ptr<Scope>> scopes_;
    std::vector<std::unique_ptr<Symbol>> symbols_;
    std::unordered_map<std::size_t, Symbol*> tokenSymbols_;
};

[[nodiscard]] const char* symbolKindName(SymbolKind kind);

}  // namespace bminor

#endif  // BMINOR_SYMBOL_TABLE_H
