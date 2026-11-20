#ifndef BMINOR_SOURCE_LOCATION_H
#define BMINOR_SOURCE_LOCATION_H

#include <cstddef>
#include <string>

namespace bminor {

/// A position in a source file.
///
/// `offset` is a zero-based byte offset into the source buffer. `line` and
/// `column` are one-based so they can be printed directly in diagnostics.
struct SourceLocation {
    std::string file;
    std::size_t offset{0};
    int line{1};
    int column{1};

    friend bool operator==(const SourceLocation& lhs, const SourceLocation& rhs) {
        return lhs.file == rhs.file && lhs.offset == rhs.offset &&
               lhs.line == rhs.line && lhs.column == rhs.column;
    }

    friend bool operator!=(const SourceLocation& lhs, const SourceLocation& rhs) {
        return !(lhs == rhs);
    }
};

/// A half-open range in a source file: [begin, end).
struct SourceSpan {
    SourceLocation begin;
    SourceLocation end;

    friend bool operator==(const SourceSpan& lhs, const SourceSpan& rhs) {
        return lhs.begin == rhs.begin && lhs.end == rhs.end;
    }

    friend bool operator!=(const SourceSpan& lhs, const SourceSpan& rhs) {
        return !(lhs == rhs);
    }
};

}  // namespace bminor

#endif  // BMINOR_SOURCE_LOCATION_H
