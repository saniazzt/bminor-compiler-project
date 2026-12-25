#include "bminor/AnsiRenderer.h"
#include "bminor/AstPrinter.h"
#include "bminor/Completion.h"
#include "bminor/Diagnostic.h"
#include "bminor/Highlight.h"
#include "bminor/HtmlRenderer.h"
#include "bminor/Lexer.h"
#include "bminor/Parser.h"
#include "bminor/SemanticAnalyzer.h"
#include "bminor/SymbolTable.h"
#include "bminor/Token.h"

#include <exception>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#ifndef BMINOR_VERSION
#define BMINOR_VERSION "0.0.0"
#endif

namespace {

constexpr std::string_view kProgramName = "bminor";

void printUsage(std::ostream& out) {
    out << "Usage: " << kProgramName << " <command> [options] <file>\n"
        << "\n"
        << "Commands:\n"
        << "  tokens      Print the token stream\n"
        << "  ast         Print the abstract syntax tree\n"
        << "  check       Lex, parse, and type-check a file\n"
        << "  semantic    Run semantic analysis and print diagnostics\n"
        << "  symbols     Print the symbol table after semantic analysis\n"
        << "  complete    Print completion candidates at --offset N\n"
        << "  hover       Print hover information at --offset N\n"
        << "  highlight   Print AST-aware syntax-highlighted source\n"
        << "\n"
        << "Highlight options:\n"
        << "  --format ansi|html   Output format (default: ansi)\n"
        << "  --out FILE           Write output to FILE instead of stdout\n"
        << "  --stylesheet FILE    Add a linked stylesheet to HTML output\n"
        << "\n"
        << "Options:\n"
        << "  -h, --help      Show this help message\n"
        << "  -v, --version   Show the program version\n";
}

bool readFile(const std::string& path, std::string& contents) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        return false;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    contents = buffer.str();
    return true;
}

int runTokens(const std::string& path) {
    std::string source;
    if (!readFile(path, source)) {
        std::cerr << kProgramName << ": cannot open '" << path << "'\n";
        return 2;
    }

    bminor::DiagnosticEngine diagnostics;
    diagnostics.setSource(source);
    bminor::Lexer lexer(source, path, diagnostics);
    const std::vector<bminor::Token> tokens = lexer.tokenize(true);

    for (const bminor::Token& token : tokens) {
        std::cout << token.span.begin.line << ':' << token.span.begin.column << '\t'
                  << bminor::tokenKindName(token.kind) << '\t' << token.lexeme << '\n';
    }

    diagnostics.printWithSource(std::cerr);
    return diagnostics.hasErrors() ? 1 : 0;
}

int runAst(const std::string& path) {
    std::string source;
    if (!readFile(path, source)) {
        std::cerr << kProgramName << ": cannot open '" << path << "'\n";
        return 2;
    }

    bminor::DiagnosticEngine diagnostics;
    diagnostics.setSource(source);
    bminor::Lexer lexer(source, path, diagnostics);
    bminor::Parser parser(lexer.tokenize(false), diagnostics);
    const std::unique_ptr<bminor::Program> program = parser.parseProgram();

    diagnostics.printWithSource(std::cerr);
    if (program) {
        bminor::AstPrinter printer;
        std::cout << printer.print(*program);
    }
    return diagnostics.hasErrors() ? 1 : 0;
}

int runSemanticAnalysis(const std::string& path, bool printSymbols) {
    std::string source;
    if (!readFile(path, source)) {
        std::cerr << kProgramName << ": cannot open '" << path << "'\n";
        return 2;
    }

    bminor::DiagnosticEngine diagnostics;
    diagnostics.setSource(source);
    bminor::Lexer lexer(source, path, diagnostics);
    bminor::Parser parser(lexer.tokenize(false), diagnostics);
    const std::unique_ptr<bminor::Program> program = parser.parseProgram();

    bminor::SymbolTable symbols;
    if (program) {
        bminor::SemanticAnalyzer analyzer(*program, symbols, diagnostics);
        analyzer.analyze();
    }

    diagnostics.printWithSource(std::cerr);
    if (printSymbols && program) {
        std::cout << symbols.dump();
    }
    return diagnostics.hasErrors() ? 1 : 0;
}

int runCheck(const std::string& path) {
    return runSemanticAnalysis(path, false);
}

int runSymbols(const std::string& path) {
    return runSemanticAnalysis(path, true);
}

int runCompletion(const std::string& path, std::size_t offset, bool hoverMode) {
    std::string source;
    if (!readFile(path, source)) {
        std::cerr << kProgramName << ": cannot open '" << path << "'\n";
        return 2;
    }

    bminor::DiagnosticEngine diagnostics;
    diagnostics.setSource(source);
    bminor::Lexer lexer(source, path, diagnostics);
    const std::vector<bminor::Token> tokens = lexer.tokenize(true);
    bminor::Parser parser(tokens, diagnostics);
    const std::unique_ptr<bminor::Program> program = parser.parseProgram();

    bminor::SymbolTable symbols;
    if (program) {
        bminor::SemanticAnalyzer analyzer(*program, symbols, diagnostics);
        analyzer.analyze();
    }

    diagnostics.printWithSource(std::cerr);

    if (!program) {
        return 1;
    }

    bminor::CompletionEngine engine(symbols, tokens, source);
    if (hoverMode) {
        const auto info = engine.hover(offset);
        if (info.has_value()) {
            std::cout << *info;
        }
    } else {
        for (const auto& item : engine.complete(offset)) {
            std::cout << item.label << '\t' << item.kind << '\t' << item.detail << '\n';
        }
    }

    return diagnostics.hasErrors() ? 1 : 0;
}

int runHighlight(const std::vector<std::string>& arguments) {
    std::string path;
    std::string format = "ansi";
    std::string outputPath;
    std::string stylesheet;

    for (std::size_t i = 0; i < arguments.size(); ++i) {
        const std::string& argument = arguments[i];
        if (argument == "--format") {
            if (++i >= arguments.size()) {
                std::cerr << kProgramName << ": --format requires ansi or html\n";
                return 2;
            }
            format = arguments[i];
        } else if (argument == "--out") {
            if (++i >= arguments.size()) {
                std::cerr << kProgramName << ": --out requires a file path\n";
                return 2;
            }
            outputPath = arguments[i];
        } else if (argument == "--stylesheet") {
            if (++i >= arguments.size()) {
                std::cerr << kProgramName << ": --stylesheet requires a file path\n";
                return 2;
            }
            stylesheet = arguments[i];
        } else if (!argument.empty() && argument.front() == '-') {
            std::cerr << kProgramName << ": unknown highlight option '" << argument << "'\n";
            return 2;
        } else if (path.empty()) {
            path = argument;
        } else {
            std::cerr << kProgramName << ": highlight accepts exactly one source file\n";
            return 2;
        }
    }

    if (path.empty()) {
        std::cerr << kProgramName << ": highlight requires a source file\n";
        return 2;
    }

    if (format != "ansi" && format != "html") {
        std::cerr << kProgramName << ": unsupported output format '" << format << "'\n";
        return 2;
    }

    std::string source;
    if (!readFile(path, source)) {
        std::cerr << kProgramName << ": cannot open '" << path << "'\n";
        return 2;
    }

    bminor::DiagnosticEngine diagnostics;
    diagnostics.setSource(source);

    bminor::Lexer lexer(source, path, diagnostics);
    const std::vector<bminor::Token> tokens = lexer.tokenize(true);
    bminor::Parser parser(tokens, diagnostics);
    const std::unique_ptr<bminor::Program> program = parser.parseProgram();

    diagnostics.printWithSource(std::cerr);

    std::vector<bminor::HighlightClass> classes;
    if (program) {
        classes = bminor::computeHighlightClasses(*program, tokens);
    }

    const std::string rendered =
        format == "html"
            ? bminor::renderHtml(source, tokens, classes, path, stylesheet)
            : bminor::renderAnsi(source, tokens, classes);

    if (outputPath.empty()) {
        std::cout << rendered;
    } else {
        std::ofstream output(outputPath, std::ios::binary);
        if (!output) {
            std::cerr << kProgramName << ": cannot write '" << outputPath << "'\n";
            return 2;
        }
        output << rendered;
    }

    return diagnostics.hasErrors() ? 1 : 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        printUsage(std::cerr);
        return 2;
    }

    const std::string_view command = argv[1];

    if (command == "-h" || command == "--help") {
        printUsage(std::cout);
        return 0;
    }

    if (command == "-v" || command == "--version") {
        std::cout << kProgramName << ' ' << BMINOR_VERSION << '\n';
        return 0;
    }

    if (command == "tokens") {
        if (argc < 3) {
            std::cerr << kProgramName << ": tokens requires a source file\n";
            return 2;
        }
        return runTokens(argv[2]);
    }

    if (command == "ast") {
        if (argc < 3) {
            std::cerr << kProgramName << ": ast requires a source file\n";
            return 2;
        }
        return runAst(argv[2]);
    }

    if (command == "check") {
        if (argc < 3) {
            std::cerr << kProgramName << ": check requires a source file\n";
            return 2;
        }
        return runCheck(argv[2]);
    }

    if (command == "semantic") {
        if (argc < 3) {
            std::cerr << kProgramName << ": semantic requires a source file\n";
            return 2;
        }
        return runSemanticAnalysis(argv[2], false);
    }

    if (command == "symbols") {
        if (argc < 3) {
            std::cerr << kProgramName << ": symbols requires a source file\n";
            return 2;
        }
        return runSymbols(argv[2]);
    }

    if (command == "complete" || command == "hover") {
        std::string path;
        std::size_t offset = 0;
        bool haveOffset = false;
        for (int i = 2; i < argc; ++i) {
            const std::string argument = argv[i];
            if (argument == "--offset") {
                if (i + 1 >= argc) {
                    std::cerr << kProgramName << ": --offset requires a number\n";
                    return 2;
                }
                try {
                    offset = static_cast<std::size_t>(std::stoull(argv[++i]));
                } catch (const std::exception&) {
                    std::cerr << kProgramName << ": invalid offset\n";
                    return 2;
                }
                haveOffset = true;
            } else if (path.empty()) {
                path = argument;
            } else {
                std::cerr << kProgramName << ": expected one source file\n";
                return 2;
            }
        }
        if (path.empty() || !haveOffset) {
            std::cerr << kProgramName << ": " << command
                      << " requires <file> --offset N\n";
            return 2;
        }
        return runCompletion(path, offset, command == "hover");
    }

    if (command == "highlight") {
        const std::vector<std::string> arguments(argv + 2, argv + argc);
        return runHighlight(arguments);
    }

    std::cerr << kProgramName << ": unknown or not-yet-implemented command '" << command
              << "'\n\n";
    printUsage(std::cerr);
    return 2;
}
