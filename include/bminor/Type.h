#ifndef BMINOR_TYPE_H
#define BMINOR_TYPE_H

#include "bminor/SourceLocation.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>

namespace bminor {

struct TypeRef;

/// A copyable semantic type. Unlike `TypeRef`, which is a move-only AST node,
/// `Type` can be stored freely in symbols, signatures, and diagnostic helpers.
struct Type {
    enum class Kind {
        Error,
        Integer,
        Boolean,
        Char,
        String,
        Void,
        Array,
    };

    Kind kind{Kind::Error};
    std::shared_ptr<Type> element;
    std::optional<std::size_t> arraySize;

    [[nodiscard]] static Type error();
    [[nodiscard]] static Type integer();
    [[nodiscard]] static Type boolean();
    [[nodiscard]] static Type charType();
    [[nodiscard]] static Type string();
    [[nodiscard]] static Type voidType();
    [[nodiscard]] static Type arrayOf(Type element, std::optional<std::size_t> size);
    [[nodiscard]] static Type from(const TypeRef& typeRef);

    [[nodiscard]] bool isError() const;
    [[nodiscard]] bool isVoid() const;
    [[nodiscard]] bool isArray() const;
    [[nodiscard]] bool isAtomic() const;
    [[nodiscard]] std::string toString() const;

    friend bool operator==(const Type& lhs, const Type& rhs);
    friend bool operator!=(const Type& lhs, const Type& rhs) {
        return !(lhs == rhs);
    }
};

[[nodiscard]] std::unique_ptr<TypeRef> toTypeRef(const Type& type,
                                                 SourceSpan span = {});

}  // namespace bminor

#endif  // BMINOR_TYPE_H
