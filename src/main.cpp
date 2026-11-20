#include <iostream>
#include <string_view>

#ifndef BMINOR_VERSION
#define BMINOR_VERSION "0.0.0"
#endif

namespace {

constexpr std::string_view kProgramName = "bminor";

void printUsage(std::ostream& out) {
    out << "Usage: " << kProgramName << " <command> [options] <file>\n"
        << "\n"
        << "Commands:\n"
        << "  tokens      Print the token stream (available in a later commit)\n"
        << "  ast         Print the abstract syntax tree (available in a later commit)\n"
        << "  check       Lex and parse a file, printing diagnostics (available in a later commit)\n"
        << "  highlight   Print syntax-highlighted source (available in a later commit)\n"
        << "\n"
        << "Options:\n"
        << "  -h, --help      Show this help message\n"
        << "  -v, --version   Show the program version\n";
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        printUsage(std::cerr);
        return 2;
    }

    const std::string_view argument = argv[1];

    if (argument == "-h" || argument == "--help") {
        printUsage(std::cout);
        return 0;
    }

    if (argument == "-v" || argument == "--version") {
        std::cout << kProgramName << ' ' << BMINOR_VERSION << '\n';
        return 0;
    }

    std::cerr << kProgramName << ": unknown or not-yet-implemented command '"
              << argument << "'\n\n";
    printUsage(std::cerr);
    return 2;
}
