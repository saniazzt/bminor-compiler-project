# B-Minor IDE — Compiler Front-End (Phase 1)

A C++20 implementation of the front-end tooling for the B-Minor language:
lexical analysis, recursive-descent parsing, AST construction, and AST-aware
syntax highlighting for the terminal and HTML.

This repository follows a staged commit history. This first stage establishes
the project skeleton, build system, source-location model, and diagnostic
infrastructure used by every later component.

## Requirements

- CMake 3.20 or newer
- A C++20-capable compiler (Clang, GCC, or MSVC)

## Build

```bash
cmake -S . -B build
cmake --build build
```

## Test

```bash
ctest --test-dir build --output-on-failure
```

## Run

```bash
./build/bminor --help
./build/bminor --version
```

## Current status

- [x] CMake project and warning-clean build
- [x] Source locations and spans
- [x] Diagnostic collection and formatting
- [x] Test harness wired into CTest
- [ ] Lexer
- [ ] Parser and AST
- [ ] Syntax highlighting
- [ ] LaTeX report

## Layout

```text
include/bminor/   public headers
src/              implementation and CLI
tests/            unit tests
examples/         B-Minor sample programs (later commits)
docs/             language and design documentation (later commits)
report/           LaTeX report (later commit)
```
