# Phase 2 IntelliSense

## Completion contexts

`CompletionEngine::contextAt(offset)` recognizes:

- **Type position:** after `IDENT :` in a declaration, so type keywords are
  suggested.
- **Call argument:** inside a call such as `f(arg1, |)`, where the expected
  parameter type is taken from the resolved function signature.
- **Expression:** anywhere else; visible variables, parameters, and functions
  from the current scope and all enclosing scopes are suggested.

## Filtering and ranking

- Candidates are filtered by the identifier prefix immediately before the
  cursor.
- In call arguments, candidates are filtered by the expected parameter type.
- Inner-scope symbols rank above outer-scope symbols; exact prefix matches
  rank first; variables/parameters rank above functions.
- `true` and `false` are offered where a boolean expression is valid.

## Hover

`CompletionEngine::hover(offset)` finds the identifier at the offset and looks
it up in the symbol table. For a variable it shows name, kind, type,
initialization, definition location, reference count, use state, and scope. For
a function it shows name, kind, signature, return type, definition, reference
count, use state, and scope.

## CLI

```bash
bminor complete <file> --offset N
bminor hover <file> --offset N
bminor semantic <file>
bminor symbols <file>
```

`semantic` prints diagnostics with the offending source line and caret.
`symbols` prints the hierarchical scope and symbol table.
