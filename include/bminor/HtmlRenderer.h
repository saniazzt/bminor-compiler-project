#ifndef BMINOR_HTML_RENDERER_H
#define BMINOR_HTML_RENDERER_H

#include "bminor/Highlight.h"
#include "bminor/Token.h"

#include <string>
#include <string_view>
#include <vector>

namespace bminor {

/// Renders a complete standalone HTML document with embedded CSS. When
/// `stylesheet` is non-empty, an additional linked stylesheet is included.
[[nodiscard]] std::string renderHtml(const std::string& source,
                                     const std::vector<Token>& tokens,
                                     const std::vector<HighlightClass>& classes,
                                     std::string_view title,
                                     std::string_view stylesheet = {});

}  // namespace bminor

#endif  // BMINOR_HTML_RENDERER_H
