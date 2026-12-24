#include "bminor/Type.h"

#include "bminor/Ast.h"

#include <utility>

namespace bminor {

Type Type::error() {
    return Type{Kind::Error, nullptr, std::nullopt};
}

Type Type::integer() {
    return Type{Kind::Integer, nullptr, std::nullopt};
}

Type Type::boolean() {
    return Type{Kind::Boolean, nullptr, std::nullopt};
}

Type Type::charType() {
    return Type{Kind::Char, nullptr, std::nullopt};
}

Type Type::string() {
    return Type{Kind::String, nullptr, std::nullopt};
}

Type Type::voidType() {
    return Type{Kind::Void, nullptr, std::nullopt};
}

Type Type::arrayOf(Type element, std::optional<std::size_t> size) {
    return Type{Kind::Array, std::make_shared<Type>(std::move(element)), size};
}

Type Type::from(const TypeRef& typeRef) {
    switch (typeRef.kind) {
        case TypeRef::Kind::Integer:
            return integer();
        case TypeRef::Kind::Boolean:
            return boolean();
        case TypeRef::Kind::Char:
            return charType();
        case TypeRef::Kind::String:
            return string();
        case TypeRef::Kind::Void:
            return voidType();
        case TypeRef::Kind::Array:
            return arrayOf(typeRef.element ? from(*typeRef.element) : error(),
                           typeRef.arraySize);
        case TypeRef::Kind::Error:
            return error();
    }
    return error();
}

bool Type::isError() const {
    return kind == Kind::Error;
}

bool Type::isVoid() const {
    return kind == Kind::Void;
}

bool Type::isArray() const {
    return kind == Kind::Array;
}

bool Type::isAtomic() const {
    return kind == Kind::Integer || kind == Kind::Boolean || kind == Kind::Char ||
           kind == Kind::String;
}

std::string Type::toString() const {
    switch (kind) {
        case Kind::Error:
            return "<error>";
        case Kind::Integer:
            return "integer";
        case Kind::Boolean:
            return "boolean";
        case Kind::Char:
            return "char";
        case Kind::String:
            return "string";
        case Kind::Void:
            return "void";
        case Kind::Array: {
            std::string name = "array[";
            name += arraySize ? std::to_string(*arraySize) : "";
            name += "] ";
            name += element ? element->toString() : "<error>";
            return name;
        }
    }
    return "<error>";
}

bool operator==(const Type& lhs, const Type& rhs) {
    if (lhs.kind != rhs.kind) {
        return false;
    }
    if (lhs.kind != Type::Kind::Array) {
        return true;
    }
    if (lhs.arraySize != rhs.arraySize) {
        return false;
    }
    if (!lhs.element || !rhs.element) {
        return lhs.element == rhs.element;
    }
    return *lhs.element == *rhs.element;
}

std::unique_ptr<TypeRef> toTypeRef(const Type& type, SourceSpan span) {
    auto result = std::make_unique<TypeRef>();
    result->span = span;

    switch (type.kind) {
        case Type::Kind::Error:
            result->kind = TypeRef::Kind::Error;
            break;
        case Type::Kind::Integer:
            result->kind = TypeRef::Kind::Integer;
            break;
        case Type::Kind::Boolean:
            result->kind = TypeRef::Kind::Boolean;
            break;
        case Type::Kind::Char:
            result->kind = TypeRef::Kind::Char;
            break;
        case Type::Kind::String:
            result->kind = TypeRef::Kind::String;
            break;
        case Type::Kind::Void:
            result->kind = TypeRef::Kind::Void;
            break;
        case Type::Kind::Array:
            result->kind = TypeRef::Kind::Array;
            result->arraySize = type.arraySize;
            if (type.element) {
                result->element = toTypeRef(*type.element, span);
            }
            break;
    }

    return result;
}

}  // namespace bminor
