#include "bminor/Diagnostic.h"

#include <algorithm>
#include <ostream>
#include <utility>

namespace bminor {

void DiagnosticEngine::report(Diagnostic diagnostic) {
    diagnostics_.push_back(std::move(diagnostic));
}

bool DiagnosticEngine::hasErrors() const {
    return std::any_of(diagnostics_.begin(), diagnostics_.end(),
                       [](const Diagnostic& diagnostic) {
                           return diagnostic.severity == Severity::Error;
                       });
}

bool DiagnosticEngine::hasWarnings() const {
    return std::any_of(diagnostics_.begin(), diagnostics_.end(),
                       [](const Diagnostic& diagnostic) {
                           return diagnostic.severity == Severity::Warning;
                       });
}

bool DiagnosticEngine::empty() const {
    return diagnostics_.empty();
}

std::size_t DiagnosticEngine::size() const {
    return diagnostics_.size();
}

const std::vector<Diagnostic>& DiagnosticEngine::diagnostics() const {
    return diagnostics_;
}

void DiagnosticEngine::clear() {
    diagnostics_.clear();
}

void DiagnosticEngine::print(std::ostream& out) const {
    for (const Diagnostic& diagnostic : diagnostics_) {
        const SourceLocation& location = diagnostic.span.begin;
        out << location.file << ':' << location.line << ':' << location.column
            << ": " << severityName(diagnostic.severity) << '[' << diagnostic.code
            << "]: " << diagnostic.message << '\n';
    }
}

const char* severityName(Severity severity) {
    switch (severity) {
        case Severity::Warning:
            return "warning";
        case Severity::Error:
            return "error";
    }
    return "error";
}

}  // namespace bminor
