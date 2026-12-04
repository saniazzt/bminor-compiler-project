#include "bminor/HtmlRenderer.h"

#include <cstddef>
#include <string>

namespace bminor {

namespace {

std::string escapeHtml(std::string_view text) {
    std::string escaped;
    escaped.reserve(text.size());
    for (char c : text) {
        switch (c) {
            case '&':
                escaped += "&amp;";
                break;
            case '<':
                escaped += "&lt;";
                break;
            case '>':
                escaped += "&gt;";
                break;
            case '"':
                escaped += "&quot;";
                break;
            case '\'':
                escaped += "&#39;";
                break;
            default:
                escaped += c;
                break;
        }
    }
    return escaped;
}

const char* baseCss() {
    return R"CSS(
:root { color-scheme: light; }
body {
  margin: 2rem;
  background: #ffffff;
  color: #1f2328;
  font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif;
}
h1 { font-size: 1.1rem; font-weight: 600; margin: 0 0 1rem; }
pre.bminor {
  margin: 0;
  padding: 1rem;
  overflow: auto;
  background: #f6f8fa;
  border: 1px solid #d0d7de;
  border-radius: 6px;
  line-height: 1.45;
  tab-size: 4;
}
code {
  font-family: "SFMono-Regular", Consolas, "Liberation Mono", Menlo, monospace;
  font-size: 14px;
}
.kw { color: #1f4fd8; font-weight: 700; }
.type { color: #008080; }
.ident { color: #1f2328; }
.func { color: #b8860b; font-weight: 600; }
.lit.num, .lit.bool { color: #d2691e; }
.lit.str, .lit.chr { color: #2e8b57; }
.op { color: #6e7781; }
.comment { color: #6a737d; font-style: italic; }
.error { color: #d1242f; text-decoration: underline wavy; }
.punct { color: #57606a; }
)CSS";
}

}  // namespace

std::string renderHtml(const std::string& source, const std::vector<Token>& tokens,
                       const std::vector<HighlightClass>& classes,
                       std::string_view title, std::string_view stylesheet) {
    std::string body;
    std::size_t cursor = 0;

    for (std::size_t i = 0; i < tokens.size(); ++i) {
        const Token& token = tokens[i];
        if (token.kind == TokenKind::Eof) {
            break;
        }

        const std::size_t begin = token.span.begin.offset;
        const std::size_t end = token.span.end.offset;
        if (begin < cursor || begin > source.size() || end > source.size()) {
            continue;
        }

        body += escapeHtml(std::string_view(source).substr(cursor, begin - cursor));
        const HighlightClass highlightClass =
            i < classes.size() ? classes[i] : defaultHighlightClass(token.kind);
        body += "<span class=\"";
        body += highlightClassCss(highlightClass);
        body += "\">";
        body += escapeHtml(std::string_view(source).substr(begin, end - begin));
        body += "</span>";
        cursor = end;
    }

    if (cursor < source.size()) {
        body += escapeHtml(std::string_view(source).substr(cursor));
    }

    std::string document;
    document += "<!doctype html>\n<html lang=\"en\">\n<head>\n";
    document += "<meta charset=\"utf-8\">\n";
    document += "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n";
    document += "<title>";
    document += escapeHtml(title);
    document += "</title>\n<style>";
    document += baseCss();
    document += "</style>\n";
    if (!stylesheet.empty()) {
        document += "<link rel=\"stylesheet\" href=\"";
        document += escapeHtml(stylesheet);
        document += "\">\n";
    }
    document += "</head>\n<body>\n<h1>";
    document += escapeHtml(title);
    document += "</h1>\n<pre class=\"bminor\"><code>";
    document += body;
    document += "</code></pre>\n</body>\n</html>\n";
    return document;
}

}  // namespace bminor
