# Phase 2 Semantic Analysis

This document records the semantic-analysis contract implemented in the
Phase-2 snapshots.

## 1. Symbol table

Each symbol stores:

| Field | Meaning |
|---|---|
| `name` | identifier string |
| `kind` | variable, function, or parameter |
| `type` | semantic type |
| `scope` | enclosing scope |
| `definition` | declaration file/line/column |
| `references` | every usage location |
| `parameterTypes` / `returnType` | function signature |
| `isInitialized` | initialized before a read |
| `isUsed` | read somewhere in its scope |

Scopes form a parent chain. The global scope is created first; function,
block, and `for` scopes are children. Lookup searches the current scope and
then walks outward to the global scope.

## 2. Two-pass analysis

1. **Declaration scan:** declare all top-level variables, function prototypes,
   and function definitions. Function prototypes and definitions with the same
   signature are merged. Function, block, and `for` scopes are created and
   parameters/locals are declared.
2. **Resolution and type-checking pass:** resolve every identifier through the
   scope chain, record references, check initialization/use state, infer
   expression types, and check every type rule below.

This allows calls to functions defined later in the file and calls through
prototypes.

## 3. Name rules

- Unknown identifier: `U001` error.
- Read of an uninitialized variable: `U002` warning.
- Duplicate declaration in the same scope: `U003` error.
- Local declaration shadowing an outer name: `U004` warning.
- Declared but never read: `U005` info.

## 4. Type rules

B-Minor is strictly typed; there are no implicit conversions.

| Construct | Rule |
|---|---|
| `integer`, `boolean`, `char`, `string` literals | their own types |
| unary `-`, `+` | integer operand, integer result |
| unary `!` | boolean operand, boolean result |
| `+ - * / % ^` | both operands integer, integer result |
| `< <= > >=` | same operand type, boolean result |
| `== !=` | same operand type, boolean result |
| `&& ||` | both operands boolean, boolean result |
| `?:` | boolean condition, equal branch types, that branch type |
| assignment | target and value types match exactly; compound assignment requires integers |
| function call | argument count and each argument type match the signature |
| return | value type matches the function return type; `void` returns no value |
| `if` / `for` condition | boolean |
| indexing | base is an array, index is integer, result is the element type |
| array literal | all elements have the same type; array size matches declared size |
| variable type | cannot be `void` |
| function signature | prototype and definition must agree |

## 5. Diagnostic codes

`U001`–`U005` are name/scope diagnostics; `T001`–`T015` are type/function
diagnostics. Every diagnostic keeps the Phase-1 severity, message, file, line,
column, and source span.
