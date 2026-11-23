#include "bminor/AstPrinter.h"
#include "bminor/Diagnostic.h"
#include "bminor/Lexer.h"
#include "bminor/Parser.h"
#include "bminor/Token.h"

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
        << "  check       Lex and parse a file, printing diagnostics\n"
        << "  highlight   Print syntax-highlighted source (available in a later commit)\n"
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

int runCheck(const std::string& path) {
    std::string source;
    if (!readFile(path, source)) {
        std::cerr << kProgramName << ": cannot open '" << path << "'\n";
        return 2;
    }

    bminor::DiagnosticEngine diagnostics;
    diagnostics.setSource(source);
    bminor::Lexer lexer(source, path, diagnostics);
    bminor::Parser parser(lexer.tokenize(false), diagnostics);
    parser.parseProgram();

    diagnostics.printWithSource(std::cerr);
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

    std::cerr << kProgramName << ": unknown or not-yet-implemented command '" << command
              << "'\n\n";
    printUsage(std::cerr);
    return 2;
}
