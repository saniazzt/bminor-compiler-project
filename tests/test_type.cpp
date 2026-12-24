#include "TestHarness.h"

#include "bminor/Ast.h"
#include "bminor/Type.h"

#include <memory>
#include <string>

TEST(AtomicTypeNamesAndEquality) {
    CHECK_EQ(bminor::Type::integer().toString(), std::string{"integer"});
    CHECK_EQ(bminor::Type::boolean().toString(), std::string{"boolean"});
    CHECK_EQ(bminor::Type::charType().toString(), std::string{"char"});
    CHECK_EQ(bminor::Type::string().toString(), std::string{"string"});
    CHECK_EQ(bminor::Type::voidType().toString(), std::string{"void"});
    CHECK(bminor::Type::integer() == bminor::Type::integer());
    CHECK(bminor::Type::integer() != bminor::Type::boolean());
}

TEST(ArrayTypesNestAndCompare) {
    const auto integer = bminor::Type::integer();
    const auto array = bminor::Type::arrayOf(integer, 3);
    CHECK_EQ(array.toString(), std::string{"array[3] integer"});
    CHECK(array == bminor::Type::arrayOf(integer, 3));
    CHECK(array != bminor::Type::arrayOf(integer, 4));
    CHECK(array != integer);
}

TEST(TypeRefRoundTrip) {
    bminor::TypeRef ref;
    ref.kind = bminor::TypeRef::Kind::Array;
    ref.arraySize = 5;
    ref.element = std::make_unique<bminor::TypeRef>();
    ref.element->kind = bminor::TypeRef::Kind::Char;

    const bminor::Type type = bminor::Type::from(ref);
    CHECK_EQ(type.toString(), std::string{"array[5] char"});

    const auto roundTrip = bminor::toTypeRef(type);
    CHECK(roundTrip != nullptr);
    CHECK(roundTrip->kind == bminor::TypeRef::Kind::Array);
    CHECK_EQ(roundTrip->arraySize.value(), std::size_t{5});
    CHECK(roundTrip->element != nullptr);
    CHECK(roundTrip->element->kind == bminor::TypeRef::Kind::Char);
}

int main() {
    return test::runAll();
}
