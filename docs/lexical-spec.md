# B-Minor Lexical Specification

This document defines the token language accepted by the Phase 1 lexer. The
lexer converts a raw character stream into a sequence of `Token` values. Every
token carries its kind, its exact lexeme, and a `SourceSpan` with file name,
byte offset, line, and column.

## 1. Token categories

| Category | Token kind(s) | Formal rule |
|---|---|---|
| Keywords | `KW_ARRAY`, `KW_BOOLEAN`, `KW_CHAR`, `KW_ELSE`, `KW_FALSE`, `KW_FOR`, `KW_FUNCTION`, `KW_IF`, `KW_INTEGER`, `KW_PRINT`, `KW_RETURN`, `KW_STRING`, `KW_TRUE`, `KW_VOID`, `KW_WHILE` | finite set; checked after an identifier-shaped lexeme is scanned |
| Identifiers | `IDENT` | `[A-Za-z_][A-Za-z0-9_]{0,255}` |
| Integer literals | `INTEGER` | `[0-9]+` |
| String literals | `STRING` | `"([^"\\\n]\|\\.[^\\\n]){0,255}"` |
| Character literals | `CHAR` | `'([^'\\\n]\|\\.[^\\\n])'` |
| Boolean literals | `KW_TRUE`, `KW_FALSE` | `true` \| `false` |
| Operators | `PLUS`, `MINUS`, `STAR`, `SLASH`, `PERCENT`, `CARET`, `ASSIGN`, `PLUS_ASSIGN`, `MINUS_ASSIGN`, `STAR_ASSIGN`, `SLASH_ASSIGN`, `PERCENT_ASSIGN`, `CARET_ASSIGN`, `EQEQ`, `NOTEQ`, `LESS`, `LESSEQ`, `GREATER`, `GREATEREQ`, `ANDAND`, `OROR`, `BANG`, `PLUSPLUS`, `MINUSMINUS`, `QUESTION`, `COLON` | see the operator table below |
| Punctuation | `LPAREN`, `RPAREN`, `LBRACE`, `RBRACE`, `LBRACKET`, `RBRACKET`, `COMMA`, `SEMICOLON` | single characters |
| Comments | `LINE_COMMENT`, `BLOCK_COMMENT` | `//[^\n]*` and `/\*([^*]\|\*+[^*/])*\*+/` |
| Whitespace | discarded | `[ \t\r\n]+` |
| Invalid input | `INVALID` | any other byte |

The lexer always appends an `EOF` token.

## 2. Operator table

Longest match is applied first. The two-character operators are:

```text
++  --  +=  -=  *=  /=  %=  ^=  ==  !=  <=  >=  &&  ||
```

The single-character operators and delimiters are:

```text
+  -  *  /  %  ^  =  <  >  !  ?  :  (  )  {  }  [  ]  ,  ;
```

`&` and `|` are legal only as part of `&&` and `||`; a lone `&` or `|`
produces an `INVALID` token.

## 3. Disambiguation rules

### Longest match / maximal munch

At each input position the lexer consumes the longest prefix that matches any
token rule. Therefore:

- `<=` is one `LESSEQ` token, not `LESS` followed by `ASSIGN`.
- `++` is one `PLUSPLUS` token, not two `PLUS` tokens.
- `&&` is one `ANDAND` token, not two invalid `&` tokens.
- `/* ... */` is a block comment, not `SLASH` followed by `STAR`.

### Keyword before identifier

An identifier-shaped lexeme is first scanned as `IDENT`, then looked up in the
keyword table. If it matches a keyword, the keyword token kind wins. Thus `if`
is `KW_IF`, while `ifx` remains `IDENT`.

## 4. String and character escapes

Both string and character literals accept a backslash escape. The raw lexeme is
preserved for exact source reproduction; the escaped character is interpreted
as follows:

| Escape | Meaning |
|---|---|
| `\n` | line feed |
| `\0` | null |
| `\t` | tab |
| `\r` | carriage return |
| `\\` | backslash |
| `\"` | double quote |
| `\'` | single quote |
| `\x` (other) | the character `x` |

A string or character literal may not contain an unescaped newline. Strings
are limited to 256 characters. A character literal must contain exactly one
character or one escape.

## 5. Comments and whitespace

- `//` starts a line comment that ends before the newline.
- `/*` starts a block comment that ends at the first `*/`.
- Block comments do not nest.
- Comments are returned as tokens when `tokenize(true)` is used, because the
  highlighter must reproduce and color them. The parser calls
  `tokenize(false)` or filters comment tokens.
- Whitespace is tracked for line/column accounting but is not emitted as a
  token. The highlighter reconstructs it from token offsets.

## 6. Error handling

The lexer never throws and never stops at the first bad character.

| Code | Situation | Recovery |
|---|---|---|
| `L001` | unknown character or lone `&`/`|` | emit `INVALID`, advance one byte, continue |
| `L002` | unterminated string | emit `INVALID`, stop before the newline/EOF, continue |
| `L003` | unterminated character literal | emit `INVALID`, stop before the newline/EOF, continue |
| `L004` | unterminated block comment | emit `INVALID`, consume to EOF, report |
| `L005` | string longer than 256 characters | emit `STRING`, report, continue |
| `L006` | character literal without exactly one character | emit `INVALID`, continue |

## 7. Theory: regex to DFA

Each token class is a regular language. The complete scanner is the union of
these languages, with the disambiguation rules above layered on top.

1. Build a Thompson NFA for each regular expression.
2. Combine the NFAs with an epsilon transition from a new start state.
3. Apply subset construction to obtain a DFA.
4. Minimize the DFA with Hopcroft's algorithm.
5. Run the DFA over the input, remembering the last accepting position to
   implement maximal munch.

This implementation uses a hand-written scanner rather than a generated table,
but its behavior follows the same model: each character class transition is
explicit, multi-character operators are matched longest-first, and keyword
recognition is a final lookup after identifier scanning.
