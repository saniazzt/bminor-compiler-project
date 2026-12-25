#include "SemanticTestUtils.h"
#include "TestHarness.h"

#include <string>

namespace {

bool hasCode(const bminor::DiagnosticEngine& diagnostics, const std::string& code) {
    for (const auto& diagnostic : diagnostics.diagnostics()) {
        if (diagnostic.code == code) {
            return true;
        }
    }
    return false;
}

}  // namespace

TEST(ValidArithmeticAndAssignmentPass) {
    Analysis analysis(
        "f: function integer() = {\n"
        "  x: integer = 1 + 2 * 3;\n"
        "  x = x + 1;\n"
        "  return x;\n"
        "}\n");

    CHECK(!analysis.diagnostics.hasErrors());
}

TEST(AssignmentTypeMismatchIsError) {
    Analysis analysis(
        "f: function void() = {\n"
        "  x: integer = 1;\n"
        "  x = \"hello\";\n"
        "}\n");

    CHECK(analysis.diagnostics.hasErrors());
    CHECK(hasCode(analysis.diagnostics, "T001"));
}

TEST(ArithmeticRequiresIntegers) {
    Analysis analysis("x: integer = true + 1;");

    CHECK(analysis.diagnostics.hasErrors());
    CHECK(hasCode(analysis.diagnostics, "T002"));
}

TEST(LogicalOperatorsRequireBooleans) {
    Analysis analysis("x: boolean = 1 && true;");

    CHECK(analysis.diagnostics.hasErrors());
    CHECK(hasCode(analysis.diagnostics, "T002"));
}

TEST(ComparisonRequiresMatchingTypes) {
    Analysis analysis("x: boolean = 1 < true;");

    CHECK(analysis.diagnostics.hasErrors());
    CHECK(hasCode(analysis.diagnostics, "T002"));
}

TEST(UnaryOperatorsCheckOperandTypes) {
    Analysis analysis("x: integer = -true;");

    CHECK(analysis.diagnostics.hasErrors());
    CHECK(hasCode(analysis.diagnostics, "T003"));
}

TEST(TernaryChecksConditionAndBranches) {
    Analysis conditionAnalysis("x: integer = 1 ? 2 : 3;");
    CHECK(hasCode(conditionAnalysis.diagnostics, "T006"));

    Analysis branchAnalysis("x: integer = true ? 1 : false;");
    CHECK(hasCode(branchAnalysis.diagnostics, "T004"));
}

TEST(FunctionCallChecksArgumentCountAndTypes) {
    Analysis countAnalysis(
        "add: function integer(a: integer, b: integer) = { return a + b; }\n"
        "f: function void() = { print add(1); }\n");
    CHECK(hasCode(countAnalysis.diagnostics, "T013"));

    Analysis typeAnalysis(
        "add: function integer(a: integer, b: integer) = { return a + b; }\n"
        "f: function void() = { print add(1, true); }\n");
    CHECK(hasCode(typeAnalysis.diagnostics, "T014"));
}

TEST(ReturnStatementsAreChecked) {
    Analysis mismatch("f: function integer() = { return true; }");
    CHECK(hasCode(mismatch.diagnostics, "T005"));

    Analysis missing("f: function integer() = { return; }");
    CHECK(hasCode(missing.diagnostics, "T005"));

    Analysis voidValue("f: function void() = { return 1; }");
    CHECK(hasCode(voidValue.diagnostics, "T005"));
}

TEST(ConditionsMustBeBoolean) {
    Analysis analysis("f: function void() = { if (1) print 1; }");

    CHECK(analysis.diagnostics.hasErrors());
    CHECK(hasCode(analysis.diagnostics, "T006"));
}

TEST(ArrayIndexAndElementTypesAreChecked) {
    Analysis badIndex("a: array[2] integer = {1, 2};\nx: integer = a[true];");
    CHECK(hasCode(badIndex.diagnostics, "T007"));

    Analysis nonArray("x: integer = 1;\ny: integer = x[0];");
    CHECK(hasCode(nonArray.diagnostics, "T008"));

    Analysis valid("a: array[2] integer = {1, 2};\nx: integer = a[0];");
    CHECK(!valid.diagnostics.hasErrors());
}

TEST(ArrayInitializerSizeIsChecked) {
    Analysis analysis("a: array[2] integer = {1, 2, 3};");

    CHECK(analysis.diagnostics.hasErrors());
    CHECK(hasCode(analysis.diagnostics, "T011"));
}

TEST(VoidVariableIsRejected) {
    Analysis analysis("x: void;");

    CHECK(analysis.diagnostics.hasErrors());
    CHECK(hasCode(analysis.diagnostics, "T010"));
}

TEST(ValidFunctionCallPasses) {
    Analysis analysis(
        "add: function integer(a: integer, b: integer) = { return a + b; }\n"
        "f: function void() = { print add(1, 2); }\n");

    CHECK(!analysis.diagnostics.hasErrors());
}

TEST(CompoundAssignmentRequiresIntegers) {
    Analysis analysis(
        "f: function void() = {\n"
        "  x: integer = 1;\n"
        "  x += true;\n"
        "}\n");

    CHECK(analysis.diagnostics.hasErrors());
    CHECK(hasCode(analysis.diagnostics, "T002"));
}

int main() {
    return test::runAll();
}
