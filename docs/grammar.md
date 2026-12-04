# B-Minor Grammar and Parsing Strategy

This document records the grammar implemented by the Phase 1 parser and the
decisions that make it suitable for recursive-descent parsing. The machine
readable grammar is in [`grammar.ebnf`](grammar.ebnf); the lexical rules are in
[`lexical-spec.md`](lexical-spec.md).

## 1. Notation

The grammar uses EBNF:

| Form | Meaning |
|---|---|
| `A B` | sequence |
| `A | B` | choice |
| `[ A ]` | optional `A` |
| `{ A }` | zero or more repetitions of `A` |
| `"x"` | terminal token |
| `IDENT`, `INTEGER`, ... | token classes from the lexer |

`EOF` is the end-of-file token. Comments are removed before parsing, but remain
available to the highlighter.

## 2. Top-level declarations

A B-Minor file is a sequence of declarations:

```ebnf
program       = { top_decl } EOF ;
top_decl      = IDENT ":" top_decl_tail ;
top_decl_tail = type [ "=" expr ] ";"
              | "function" type "(" [ param_list ] ")" function_body ;
```

This covers:

- global variables: `x: integer;`
- initialized globals: `x: integer = 1;`
- fixed-size arrays: `a: array [5] integer;`
- function prototypes: `f: function integer(x: integer);`
- function definitions:

```bminor
square: function integer(x: integer) = {
    return x * x;
}
```

A function definition ends with `}` and has **no** trailing semicolon.

## 3. Types

```ebnf
type = "integer" | "boolean" | "char" | "string" | "void"
     | "array" "[" INTEGER "]" type ;
```

Arrays nest through the element type, so `array [2] array [3] integer` is a
two-dimensional array type. `void` is accepted by the parser and is intended
for function return types; rejecting `void x;` is a semantic-checking job.

## 4. Statements

```ebnf
statement = block
          | if_statement
          | for_statement
          | return_statement
          | print_statement
          | local_decl
          | expr_statement ;
```

Supported forms:

- blocks: `{ ... }`
- `if` / `else`, with `else` binding to the nearest unmatched `if`
- C-style `for` loops, including a declaration in the initializer
- `return` with an optional expression
- `print` with zero or more comma-separated expressions
- local declarations such as `x: integer = 0;`
- expression statements such as `x = x + 1;`

`for (;;)` is accepted; an omitted initializer, condition, or step is
represented by an empty optional AST field. A lone `;` in statement position is
not a valid statement, but it is reported and recovered from.

## 5. Expressions and precedence

From lowest to highest precedence:

| Level | Operators | Associativity |
|---|---|---|
| assignment | `=`, `+=`, `-=`, `*=`, `/=`, `%=`, `^=` | right |
| conditional | `?:` | right |
| logical or | `||` | left |
| logical and | `&&` | left |
| equality | `==`, `!=` | left |
| comparison | `<`, `<=`, `>`, `>=` | left |
| additive | `+`, `-` | left |
| multiplicative | `*`, `/`, `%` | left |
| exponentiation | `^` | right |
| unary | `-`, `+`, `!` | right |
| postfix | `[]`, `()`, `++`, `--` | left |
| primary | literals, identifiers, `( expr )`, array literals | — |

Examples:

```bminor
1 + 2 * 3          // 1 + (2 * 3)
2 ^ 3 ^ 2          // 2 ^ (3 ^ 2)
a = b = 3          // a = (b = 3)
f(x, y)[0]++       // postfix chain
```

## 6. LL(1) / LL(2) strategy

The parser is a hand-written recursive-descent parser. Each nonterminal has a
corresponding function, and the grammar has been written without left
recursion.

There is exactly one place where one token of lookahead is not enough:

```ebnf
statement = ... | local_decl | expr_statement ;
local_decl = IDENT ":" type ... ;
```

Both a local declaration and an expression statement can begin with `IDENT`.
The parser therefore uses **two tokens** of lookahead:

- `IDENT ':'` → local declaration
- otherwise → expression statement

The same rule is used in `for_init`. This is the only LL(2) decision in the
grammar; everywhere else is LL(1).

## 7. Left recursion

The natural expression grammar is left-recursive:

```ebnf
additive = additive ( "+" | "-" ) multiplicative | multiplicative ;
```

The implemented grammar removes this by iterating inside the parser:

```ebnf
additive = multiplicative { ( "+" | "-" ) multiplicative } ;
```

The same transformation is used for `||`, `&&`, equality, comparison, and
multiplication. `^` and assignment are right-associative and are written with
direct right recursion, which is safe for recursive descent.

## 8. FIRST/FOLLOW summary

| Nonterminal | FIRST | FOLLOW |
|---|---|---|
| `program` | `IDENT`, `EOF` | `EOF` |
| `top_decl` | `IDENT` | `IDENT`, `EOF` |
| `type` | `integer`, `boolean`, `char`, `string`, `void`, `array` | `IDENT`, `(`, `)`, `,`, `;`, `=` |
| `block` | `{` | `}`, `IDENT`, `if`, `for`, `return`, `print` |
| `statement` | `{`, `if`, `for`, `return`, `print`, `IDENT` | `}`, `if`, `else`, `for`, `return`, `print`, `IDENT` |
| `expr` | `IDENT`, `INTEGER`, `STRING`, `CHAR`, `true`, `false`, `(`, `{`, unary operators | `;`, `)`, `]`, `,`, `:`, `}` |
| `primary` | `IDENT`, literals, `(`, `{` | postfix operators, binary operators, `;`, `)`, `]`, `,`, `:` |

The only FIRST/FIRST overlap affecting statement selection is the
`IDENT`-based local declaration versus expression statement, handled by the
two-token lookahead described above. The dangling-`else` ambiguity is resolved
by attaching `else` to the nearest unmatched `if`.

## 9. Error recovery

The parser uses panic-mode recovery. After a syntax error it skips tokens until
one of these synchronization points:

- `;` or `}`
- `if`, `for`, `return`, `print`, or `else`
- a declaration start `IDENT ':'`

Every recovery path consumes at least one token or stops at a token the caller
will consume, so the parser cannot loop forever. `expect` reports
`expected X, found 'Y'` without throwing. The parser then continues, which
allows later declarations and statements to be analysed and reported.

## 10. AST mapping

| Grammar construct | AST node |
|---|---|
| declaration | `VarDecl` / `FunctionDecl` |
| parameter | `Param` |
| block | `BlockStmt` |
| local declaration | `VarDeclStmt` |
| `if` / `for` / `return` / `print` | `IfStmt` / `ForStmt` / `ReturnStmt` / `PrintStmt` |
| expression statement | `ExprStmt` |
| identifier / literal | `IdentifierExpr` / `IntLiteral`, `BoolLiteral`, `CharLiteral`, `StringLiteral` |
| unary / binary / ternary | `UnaryExpr` / `BinaryExpr` / `TernaryExpr` |
| assignment | `AssignExpr` |
| call / index / postfix | `CallExpr` / `IndexExpr` / `PostfixExpr` |
| array literal | `ArrayLiteral` |

Every node carries a `SourceSpan` and an optional `typeAnnotation`. The latter
is empty in Phase 1 and is intended to be filled by the Phase 2 semantic
analyser.
