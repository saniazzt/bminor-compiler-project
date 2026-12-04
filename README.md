# B-Minor IDE — Compiler Front-End (Phase 1)

A C++20 implementation of the Phase 1 B-Minor front end:

- lexical analysis with maximal munch, keyword priority, comments, escapes, and
  recoverable lexical errors
- recursive-descent parser with panic-mode recovery
- typed AST with source spans
- AST-aware syntax highlighting for **ANSI terminals** and **standalone HTML/CSS**
- a Persian LaTeX report and complete B-Minor grammar documentation

The highlighter is not regex-based: it walks the AST and resolves names, so
function declarations and calls are distinguished from variable identifiers.

## Requirements

- CMake 3.20 or newer
- A C++20 compiler (Clang, GCC, or MSVC)
- XeLaTeX and the Vazirmatn font for the Persian report

## Build and test

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j 4
ctest --test-dir build --output-on-failure
```

Or:

```bash
./scripts/check.sh
```

## CLI

```bash
./build/bminor tokens examples/valid/full.bminor
./build/bminor ast examples/valid/full.bminor
./build/bminor check examples/valid/full.bminor
./build/bminor highlight examples/valid/full.bminor
```

HTML output:

```bash
./build/bminor highlight --format html \
    --out highlight.html examples/valid/full.bminor
```

Linked stylesheet:

```bash
./build/bminor highlight --format html \
    --stylesheet custom.css --out highlight.html \
    examples/valid/full.bminor
```

`check` exits with status 1 when diagnostics contain errors. `highlight`
still emits output for invalid files (error tokens are painted red), and also
exits with status 1.

## Layout

```text
include/bminor/   lexer, AST, parser, diagnostics, highlighting
src/              implementation and CLI
tests/            unit and CLI tests
examples/valid/   valid B-Minor programs
examples/invalid/ recovery examples
docs/             token specification and EBNF grammar
report/           Persian LaTeX implementation report
scripts/          build/test helper scripts
```

## Documentation

- [`docs/lexical-spec.md`](docs/lexical-spec.md) — token regexes, longest
  match, keyword priority, error recovery
- [`docs/grammar.ebnf`](docs/grammar.ebnf) — machine-readable B-Minor grammar
- [`docs/grammar.md`](docs/grammar.md) — grammar explanation, LL strategy,
  left-recursion removal, FIRST/FOLLOW summary
- [`report/main.tex`](report/main.tex) — Persian implementation report



## Current scope

Phase 1 implements lexing, parsing, AST construction, error recovery, and
syntax highlighting.
