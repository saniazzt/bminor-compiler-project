#ifndef BMINOR_ANSI_RENDERER_H
#define BMINOR_ANSI_RENDERER_H

#include "bminor/Highlight.h"
#include "bminor/Token.h"

#include <string>
#include <vector>

namespace bminor {

[[nodiscard]] std::string renderAnsi(const std::string& source,
                                     const std::vector<Token>& tokens,
                                     const std::vector<HighlightClass>& classes);

}  // namespace bminor

#endif  // BMINOR_ANSI_RENDERER_H
