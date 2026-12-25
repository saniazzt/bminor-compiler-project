#ifndef BMINOR_SEMANTIC_TEST_UTILS_H
#define BMINOR_SEMANTIC_TEST_UTILS_H

#include "bminor/Ast.h"
#include "bminor/Diagnostic.h"
#include "bminor/Lexer.h"
#include "bminor/Parser.h"
#include "bminor/SemanticAnalyzer.h"
#include "bminor/SymbolTable.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

struct Analysis {
    std::string source;
    bminor::DiagnosticEngine diagnostics;
    std::vector<bminor::Token> tokens;
    std::unique_ptr<bminor::Program> program;
    std::unique_ptr<bminor::SymbolTable> symbols;
    std::unique_ptr<bminor::SemanticAnalyzer> analyzer;

    explicit Analysis(std::string text) : source(std::move(text)) {
        bminor::Lexer lexer(source, "test.bminor", diagnostics);
        tokens = lexer.tokenize(true);
        bminor::Parser parser(tokens, diagnostics);
        program = parser.parseProgram();
        symbols = std::make_unique<bminor::SymbolTable>();
        analyzer = std::make_unique<bminor::SemanticAnalyzer>(*program, *symbols,
                                                              diagnostics);
        analyzer->analyze();
    }
};

#endif  // BMINOR_SEMANTIC_TEST_UTILS_H
