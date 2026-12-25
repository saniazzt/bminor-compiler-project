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

bool DiagnosticEngine::hasInfos() const {
    return std::any_of(diagnostics_.begin(), diagnostics_.end(),
                       [](const Diagnostic& diagnostic) {
                           return diagnostic.severity == Severity::Info;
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

void DiagnosticEngine::setSource(std::string source) {
    source_ = std::move(source);
}

void DiagnosticEngine::print(std::ostream& out) const {
    for (const Diagnostic& diagnostic : diagnostics_) {
        const SourceLocation& location = diagnostic.span.begin;
        out << location.file << ':' << location.line << ':' << location.column
            << ": " << severityName(diagnostic.severity) << '[' << diagnostic.code
            << "]: " << diagnostic.message << '\n';
    }
}

void DiagnosticEngine::printWithSource(std::ostream& out) const {
    if (source_.empty()) {
        print(out);
        return;
    }

    for (const Diagnostic& diagnostic : diagnostics_) {
        const SourceLocation& location = diagnostic.span.begin;
        out << location.file << ':' << location.line << ':' << location.column
            << ": " << severityName(diagnostic.severity) << '[' << diagnostic.code
            << "]: " << diagnostic.message << '\n';

        std::size_t lineStart = 0;
        int lineNumber = 1;
        while (lineNumber < location.line && lineStart < source_.size()) {
            const std::size_t newline = source_.find('\n', lineStart);
            if (newline == std::string::npos) {
                lineStart = source_.size();
                break;
            }
            lineStart = newline + 1;
            ++lineNumber;
        }

        if (lineNumber != location.line || lineStart >= source_.size()) {
            continue;
        }

        std::size_t lineEnd = source_.find('\n', lineStart);
        if (lineEnd == std::string::npos) {
            lineEnd = source_.size();
        }

        std::string line = source_.substr(lineStart, lineEnd - lineStart);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        out << line << '\n';

        const std::size_t column = location.column > 0
                                       ? static_cast<std::size_t>(location.column - 1)
                                       : 0;
        for (std::size_t i = 0; i < column && i < line.size(); ++i) {
            out << (line[i] == '\t' ? '\t' : ' ');
        }
        out << "^\n";
    }
}

const char* severityName(Severity severity) {
    switch (severity) {
        case Severity::Info:
            return "info";
        case Severity::Warning:
            return "warning";
        case Severity::Error:
            return "error";
    }
    return "error";
}

}  // namespace bminor
