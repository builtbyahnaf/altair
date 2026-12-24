# Altair Language Specification

This document is the authoritative description of the `.altair` language as
implemented in Phase 2. It covers the source model, lexical structure, grammar,
AST, parser recovery behavior, diagnostics, and frontend API.

The language is purely declarative. Phase 2 defines syntax and structure only:
no semantic validation, project model construction, path resolution, or build
execution is performed by the frontend. Those responsibilities belong to later
phases.

## Source model

An `.altair` source file is UTF-8 text. Every location is represented two ways:

- **Byte offsets:** zero-based, half-open (`start_offset` inclusive,
  `end_offset` exclusive) indexes into the original source text.
- **Line and column:** one-based positions. Columns count bytes from the start
  of the line. A `\n` advances the line and resets the column to 1.

A carriage return (`\r`) is treated as whitespace, so a CRLF line ending
produces one newline token and advances the line once. The lexer does not
special-case a UTF-8 BOM.

## Lexical structure

### Whitespace and newlines

Spaces, tabs, and carriage returns separate tokens and are otherwise ignored.
Each `\n` produces a `Newline` token; newlines are syntactically significant as
declaration separators.

### Comments

- Line comments begin with `//` and end immediately before the next newline
  (the newline itself is still emitted as a `Newline` token).
- Block comments begin with `/*` and end with `*/`. They nest: an inner `/*`
  increases depth and the matching `*/` decreases it. An unterminated block
  comment reports `LEX005` at its opening `/*`.
- A `/` that does not start a comment is an invalid character (`LEX001`).

### Identifiers and keywords

```text
identifier := [A-Za-z_][A-Za-z0-9_-]*
```

Identifiers start with an ASCII letter or underscore and continue with ASCII
letters, digits, underscores, or hyphens. A trailing hyphen is lexically valid.

Three exact, case-sensitive words are keywords:

| Word | Token |
|---|---|
| `project` | `KeywordProject` |
| `true` | `KeywordTrue` |
| `false` | `KeywordFalse` |

Keywords cannot be used as declaration names, because declaration names must
be identifiers. `Project`, `True`, and `False` are ordinary identifiers.

### Strings

A string is enclosed in double quotes and must end on the same line.

```text
string := '"' ( unescaped-char | escape )* '"'
```

- A raw newline or carriage return before the closing quote is an error
  (`LEX002`, reported at the opening quote). The lexer still emits a
  `StringLiteral` token for the text read so far.
- The supported escape sequences are `\"`, `\\`, `\n`, `\r`, and `\t`.
- Any other `\x` reports `LEX003` at the backslash. Recovery keeps the escaped
  character `x` in the decoded string text.
- A backslash immediately before a newline, carriage return, or end of file
  leaves the string unterminated and reports `LEX002`.
- A `StringLiteral` token's `text` is the decoded value, without the enclosing
  quotes.

### Numeric literals

Numeric literals are decimal.

```text
integer := '-'? digit ( '_'? digit )*
float   := integer ( '.' digit ( '_'? digit )*
                   | ( 'e' | 'E' ) ( '+' | '-' )? digit ( '_'? digit )* )
```

- A leading `-` is part of the literal only when immediately followed by a
  digit. A `+` sign is not accepted.
- Underscores may appear only singly between digits. A trailing or doubled
  underscore in a numeric literal is malformed. An underscore at the start of a
  word begins an identifier, not a number.
- A fractional part requires at least one digit after the `.`.
- An exponent requires at least one digit after `e`/`E` and an optional sign.
- Integers must fit the signed 64-bit range
  (`-9223372036854775808` to `9223372036854775807`).
- Digits followed by identifier characters or another `.` (for example `12abc`
  or `1.2.3`) are consumed as one malformed literal and report `LEX004`.
- A malformed or out-of-range literal still produces a recovery token of the
  appropriate numeric kind with value `0` (or `0.0`), so parsing can continue.
- For valid numeric tokens, `text` is the source spelling with underscores
  removed, and the parsed value is stored in `int_value` or `float_value`.

### Punctuation

Single-character tokens: `=`, `{`, `}`, `[`, `]`, `,`, `;`.

Any other byte that does not start a valid token reports `LEX001` and is
skipped; lexing continues at the next byte.

### Token model

`src/language/token.nrqba` defines a flat `TokenKind` enum and a `Token`
struct. The enum has no payloads; all payload data lives in the token fields.

| `TokenKind` | Meaning | `text` contents |
|---|---|---|
| `Identifier` | Name | source spelling |
| `KeywordProject` | `project` | `project` |
| `KeywordTrue` | `true` | `true` |
| `KeywordFalse` | `false` | `false` |
| `StringLiteral` | String | decoded string value |
| `IntegerLiteral` | Integer | spelling without underscores |
| `FloatLiteral` | Float | spelling without underscores |
| `Equals` | `=` | `=` |
| `LeftBrace` | `{` | `{` |
| `RightBrace` | `}` | `}` |
| `LeftBracket` | `[` | `[` |
| `RightBracket` | `]` | `]` |
| `Comma` | `,` | `,` |
| `Semicolon` | `;` | `;` |
| `Newline` | `\n` | empty |
| `Eof` | end of input | empty |

Every token carries `line`, `column`, `start_offset`, and `end_offset`. The
lexer always appends a final `Eof` token whose location is the end of the
source. A token list produced by the lexer therefore always ends in `Eof`.

Helper functions in `token.nrqba`: `kind_name`, `is_separator` (newline or
semicolon), `is_literal` (string, integer, float, `true`, `false`, identifier),
and `describe` (human-readable text used in parser diagnostics).

## Grammar

The grammar is expressed over lexer tokens. `separator` is a `Newline` or
`Semicolon`.

```ebnf
document      := separator* declaration ( separator+ declaration )* separator* EOF
               | separator* EOF ;

declaration   := project_decl | block_decl | property_decl ;

project_decl  := "project" "{" body "}" ;
block_decl    := IDENT "{" body "}" ;
property_decl := IDENT "=" value ;

body          := separator* ( declaration ( separator+ declaration )* )? separator* ;

value         := STRING | INTEGER | FLOAT | "true" | "false" | IDENT
               | array ;

array         := "[" array_body "]" ;
array_body    := newline* ( array_item ( newline* "," newline* array_item )*
                            newline* ","? )? newline* ;
array_item    := value ;
```

Clarifications and exact parser behavior:

- **Declarations are separated by newlines or semicolons.** Semicolons are
  optional and never required. A closing `}` or `EOF` also terminates the final
  declaration in a body.
- **A declaration may have zero or more separators after it** inside a body;
  leading separators before the first declaration are allowed at the top level
  and inside every body.
- **Top-level content** is a sequence of declarations. A single `project`
  declaration is the normal shape, but the parser does not require one and
  allows other top-level declarations; Phase 3 semantic analysis enforces
  project rules.
- **`project` is only meaningful at the top level.** A nested `project`
  declaration is still parsed structurally as a block-like declaration, and
  emits `PARSE009` at the `project` keyword.
- **Block and project bodies** contain declarations only. Properties may not
  contain child declarations.
- **Arrays** ignore newlines around items and commas and accept a trailing
  comma. Semicolons are not allowed inside arrays. Items may be any value,
  including nested arrays. An array may be empty (`[]`).
- **Block declaration names** must be identifiers. `project` cannot be used as
  a property or block name; `true` and `false` cannot be used as names.
- **No commas between declarations**, no assignment operator alternatives, and
  no value concatenation or interpolation exist in this version.

### Nesting limit

Blocks and arrays share one nesting depth counter. The default limit is
`PARSER_DEFAULT_MAX_DEPTH = 64`. When a `{` or `[` is encountered at or beyond
the limit, the parser reports `PARSE008` at that delimiter and skips the
balanced body without recursing. `parse_tokens_with_max_depth` accepts an
explicit limit; values below 1 are raised to 1.

## Parser structure and recovery

The parser is a recursive-descent parser over the token list. It never throws.
On an error it records a located diagnostic and recovers:

- **Invalid declaration start:** emits `PARSE004`, skips the current token, then
  skips tokens until a newline, semicolon, `}`, or end of file. Parsing resumes
  with the following declaration.
- **Declaration name not followed by `=` or `{`:** emits `PARSE001` (or
  `PARSE002` at end of file), then skips to the next declaration boundary.
- **Missing value after `=`:** emits `PARSE005` at the offending token (or
  `PARSE002` at end of file) and leaves the property value unset
  (`AST_NONE`). The offending token is consumed unless it is a separator,
  `}`, or `]`.
- **Missing `{` after `project`:** emits `PARSE001` (or `PARSE002` at end of
  file) and keeps the `project` declaration as an empty root.
- **Unclosed block or project:** emits `PARSE007` at the opening `{` when
  `EOF` is reached before `}`.
- **Unclosed array:** emits `PARSE006` at the opening `[` when `EOF` or `}` is
  reached before `]`. When a `}` is found, it is not consumed so the enclosing
  block can still close.
- **Missing comma in an array:** emits `PARSE001` at the token that follows the
  item. If that token starts a value, it is parsed as the next item; otherwise
  it is skipped.
- **Missing separator between declarations:** emits `PARSE001` at the token
  after the completed declaration and continues parsing it as the next
  declaration.
- **Extra `}` at the top level:** emits `PARSE001` at the brace and skips it.
- **Nesting limit:** emits `PARSE008` at the opening delimiter and skips the
  balanced body; an unclosed skipped body also emits `PARSE007`/`PARSE006`.

## Diagnostics

Frontend diagnostics are created with `frontend_error(code, message, hint,
file, line, column)` in `src/language/frontend_diagnostics.nrqba`. They have
`Severity.Error`, a stable code, an owned message, an optional hint, and the
source file with one-based line and column.

### Lexical codes

| Code | Constant | Condition | Location |
|---|---|---|---|
| `LEX001` | `CODE_INVALID_CHARACTER` | Byte cannot start a token | The byte |
| `LEX002` | `CODE_UNTERMINATED_STRING` | String ends at newline or EOF without `"` | Opening `"` |
| `LEX003` | `CODE_INVALID_ESCAPE` | Unsupported escape sequence | The `\` |
| `LEX004` | `CODE_INVALID_NUMBER` | Malformed or out-of-range numeric literal | First byte of the literal |
| `LEX005` | `CODE_UNTERMINATED_COMMENT` | Block comment reaches EOF with open nesting | Opening `/*` |

### Syntax codes

| Code | Constant | Condition | Location |
|---|---|---|---|
| `PARSE001` | `CODE_UNEXPECTED_TOKEN` | Token does not fit the grammar, including a missing `{`, `=`, separator, or comma, or a stray `}` | The token |
| `PARSE002` | `CODE_UNEXPECTED_EOF` | End of file where a token was required | The `Eof` token |
| `PARSE003` | `CODE_EXPECTED_IDENTIFIER` | Reserved for a required identifier; not emitted by the Phase 2 parser | -- |
| `PARSE004` | `CODE_EXPECTED_DECLARATION` | Body item is not a declaration | The token |
| `PARSE005` | `CODE_EXPECTED_VALUE` | `=` is not followed by a value | The offending token |
| `PARSE006` | `CODE_UNCLOSED_BRACKET` | Array is not closed with `]` | The opening `[` |
| `PARSE007` | `CODE_UNCLOSED_BRACE` | Block or project is not closed with `}` | The opening `{` |
| `PARSE008` | `CODE_NESTING_TOO_DEEP` | Block or array exceeds the nesting limit | The opening `{` or `[` |
| `PARSE009` | `CODE_PROJECT_NOT_TOP_LEVEL` | `project` appears inside a block | The `project` keyword |

## AST model

`src/language/ast.nrqba` defines a flat, inspectable AST. All nodes live in
parallel owned lists inside one `AstDocument`; nodes are addressed by stable
zero-based `int32` handles, and `AST_NONE = -1` is the null handle.

### Declarations

Declaration kinds are `Project`, `Property`, and `Block`.

| Kind | Source shape | Name | Value | Children |
|---|---|---|---|---|
| `Project` | `project { ... }` | `"project"` | `AST_NONE` | yes |
| `Block` | `name { ... }` | `name` | `AST_NONE` | yes |
| `Property` | `name = value` | `name` | value handle or `AST_NONE` | no |

Declarations link as ordered roots (`first_root`, `root_count`) and as ordered
children under a `Project` or `Block` (`declaration_first_child`,
`declaration_child_count`, `declaration_next`). A child link under a `Property`
is rejected and returns `false`. Invalid handles are guarded: accessors return
safe defaults rather than crashing.

Location rules:

- A `Project`, `Block`, or `Property` declaration's location starts at its
  keyword or name token and its end offset is the end of that head token.
- A scalar value's location is its token span.
- An array value's location starts at `[`; once the closing `]` is parsed, its
  end offset is updated to the end of `]` via `set_value_end_offset`. An
  unclosed array keeps the opening bracket's span.

### Values

Value kinds are `String`, `Integer`, `Float`, `Boolean`, `Identifier`, and
`Array`.

- `String`: decoded text in `value_text`.
- `Integer`: 64-bit value in `value_integer`, normalized spelling in
  `value_text`.
- `Float`: double value in `value_float`, normalized spelling in `value_text`.
- `Boolean`: `value_boolean`, with `value_text` equal to `true` or `false`.
- `Identifier`: name in `value_text`.
- `Array`: ordered items linked through `array_first`, `array_next`, and
  indexed by `array_at`; `array_count` returns the item count. Nested arrays are
  ordinary array values.

Every declaration and value carries an `AstLocation` with `line`, `column`,
`start_offset`, and `end_offset`.

### Public API summary

`AstDocument` provides:

- Creation and identity: `create(source_file)`, `source_file()`.
- Construction: `make_project`, `make_block`, `make_property`,
  `add_root_declaration`, `add_child_declaration`, `make_string_value`,
  `make_integer_value`, `make_float_value`, `make_boolean_value`,
  `make_identifier_value`, `make_array_value`, `set_value_end_offset`,
  `add_array_item`.
- Inspection: `declaration_count`, `root_count`, `first_root`,
  `declaration_kind`, `declaration_name`, `declaration_value`,
  `declaration_location`, `declaration_first_child`,
  `declaration_child_count`, `declaration_next`, `value_count`, `value_kind`,
  `value_text`, `value_integer`, `value_float`, `value_boolean`,
  `value_location`, `array_count`, `array_first`, `array_next`, `array_at`.
- Canonical names: `declaration_kind_name`, `value_kind_name`.

## Canonical rendering

`src/language/ast_render.nrqba` renders an `AstDocument` as valid,
deterministic `.altair` source:

- Two-space indentation per nesting level.
- One declaration per line; every block and project is always multi-line,
  including empty bodies (`name {\n}\n`).
- Properties render as `name = value\n`; a property with no value (`AST_NONE`)
  renders as `name = <missing>\n` to make recovery state explicit.
- Arrays render on one line as `[a, b]`, including nested arrays and a comma
  followed by a space between items.
- Strings are quoted and escaped with `\"`, `\\`, `\n`, `\r`, and `\t`.
- Other scalar values render their `value_text`.
- An empty document renders as an empty string.
- Comments, original whitespace, and source locations are not reproduced.

`render` is used by tests as a structural snapshot and is not intended to
preserve formatting.

## Frontend API

`src/language/frontend.nrqba` is the unified lex-and-parse entry point.

```text
struct FrontendResult {
    AstDocument document;
    List<Diagnostic> diagnostics;
}
```

- `parse_source(file, source)` lexes and parses an in-memory string using the
  default nesting limit.
- `parse_source_with_max_depth(file, source, max_depth)` is the same with an
  explicit limit.
- `parse_file(path)` loads a file through `source_file.load` and returns
  `Result<FrontendResult, int>`. A filesystem failure is `Result.Err(code)`
  (see `fs.error_message`); a successful load is `Result.Ok` even when the
  returned diagnostics list is non-empty.

`FrontendResult.diagnostics` contains the merged lexical and syntax
diagnostics sorted stably by `(line, column)`. On equal locations, lexical
diagnostics precede parser diagnostics. `parse_tokens` and
`parse_tokens_with_max_depth` in `parser.nrqba` expose token-level entry
points; `lex` in `lexer.nrqba` exposes lexical analysis alone.

## Fixtures

`tests/fixtures/altair/` contains three syntax fixtures:

- `valid-project.altair`: a project exercising strings, underscored integers,
  exponent floats, negative numbers, booleans, identifiers, string arrays,
  multiline nested arrays, and nested blocks; parses with zero diagnostics and
  one root with 11 children.
- `invalid-syntax.altair`: combined lexical and syntax errors. Its exact sorted
  diagnostics are `PARSE005` at 4:11, `LEX002` at 5:11, `LEX004` at 6:13,
  `LEX001` at 7:9, and `PARSE005` at 7:10.
- `recovery.altair`: an invalid declaration between two valid ones; produces one
  `PARSE004` at 4:3 and recovers both valid declarations.

## Explicit limitations

- No semantic validation, schema, type checking, duplicate detection, or
  project interpretation is implemented in Phase 2.
- No parser or AST support exists for build scripting, expressions, imports,
  includes, or template strings.
- `PARSE003` is defined but not emitted; the current grammar reaches the
  declaration-identifier path through `PARSE004` instead.
- The parser accepts top-level declarations other than `project`; semantic
  analysis in Phase 3 decides whether that is legal for a manifest.
- No recovery guarantee is made for malformed input beyond progress and
  best-effort isolation of the failing declaration or delimiter.
