#ifndef BMINOR_DIAGNOSTIC_H
#define BMINOR_DIAGNOSTIC_H

#include "bminor/SourceLocation.h"

#include <iosfwd>
#include <string>
#include <vector>

namespace bminor {

enum class Severity {
    Info,
    Warning,
    Error,
};

/// A single compiler message tied to a source range.
///
/// `code` is a short stable identifier such as "L001" (lexical) or "P003"
/// (parser). Keeping codes stable makes tests and documentation easier to
/// maintain.
struct Diagnostic {
    Severity severity{Severity::Error};
    std::string code;
    std::string message;
    SourceSpan span;
};

/// Collects diagnostics produced by the lexer, parser, and later passes.
///
/// The engine owns no source text. Callers are responsible for keeping the
/// filename stored in each span valid.
class DiagnosticEngine {
public:
    void report(Diagnostic diagnostic);

    [[nodiscard]] bool hasErrors() const;
    [[nodiscard]] bool hasWarnings() const;
    [[nodiscard]] bool hasInfos() const;
    [[nodiscard]] bool empty() const;
    [[nodiscard]] std::size_t size() const;

    [[nodiscard]] const std::vector<Diagnostic>& diagnostics() const;
    void clear();

    /// Stores the source text used by `printWithSource`.
    void setSource(std::string source);

    /// Prints one line per diagnostic in the form:
    ///   file:line:column: error[CODE]: message
    void print(std::ostream& out) const;

    /// Prints each diagnostic followed by the offending source line and a
    /// caret. Falls back to `print` when no source text was provided.
    void printWithSource(std::ostream& out) const;

private:
    std::vector<Diagnostic> diagnostics_;
    std::string source_;
};

[[nodiscard]] const char* severityName(Severity severity);

}  // namespace bminor

#endif  // BMINOR_DIAGNOSTIC_H
