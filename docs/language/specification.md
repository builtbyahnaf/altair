# Altair Language Specification

This document is the authoritative description of the `.altair` language as
implemented through Phase 3. It covers the source model, lexical structure,
grammar, AST, parser recovery behavior, frontend diagnostics and API, semantic
manifest rules, the structured project model, manifest-relative path semantics,
and the project loader. Phase 4 build planning consumes this model in a separate
layer documented in [`../architecture/build-graph.md`](../architecture/build-graph.md);
Phase 5 executes plans for Nirqoba sources as documented in
[`../architecture/cli.md`](../architecture/cli.md).

The language is purely declarative. The Phase 2 frontend performs lexical and
syntactic analysis only; semantic validation is a separate Phase 3 pass over
the AST. Semantic analysis never executes build behavior. Phases 4-5 add a
build model, graph, deterministic planner, sequential executor, and Nirqoba
compiler backend over a valid project model; incremental caching, dependency
resolution, and external-language compilation are not implemented yet.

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

## Semantic analysis and the project model

Phase 3 adds project semantic validation on top of the AST. The analyzer lives
in `src/project/semantic.nrqba`; it consumes AST handles through `AstDocument`
accessors and never inspects parser internals. It produces located `SEM*`
diagnostics and a `ProjectModel`. It does not touch the filesystem or execute
project behavior.

### Entry points and result

```text
struct SemanticResult {
    ProjectModel project;
    List<Diagnostic> diagnostics;
    bool has_project;
    bool valid;
}
```

- `analyze(file, root, doc)` validates the declarations of an already-parsed
  `AstDocument` for project root `root` and manifest path `file`.
- `analyze_source(root, file, source)` runs `frontend.parse_source` first. If
  the frontend reports any diagnostic, semantic analysis is skipped and the
  frontend diagnostics are returned unchanged with `has_project = false`,
  `valid = false`, and an empty model whose identity records `root` and `file`.
  This avoids deriving misleading semantic errors from an incomplete AST.
- A clean parse flows into `analyze`. `has_project` is true when a `project`
  block is present, even if it has errors. `valid` is true only when the
  semantic diagnostics list is empty.

Diagnostics are collected in source order as the analyzer walks declarations
and array items. Invalid manifests still produce a partial model so callers can
inspect independent valid fields, but callers must check `valid` (or the
diagnostics list) before using a model for planning.

### Common validation rules

- Exactly one top-level `project { ... }` block is allowed. Other top-level
  declarations report `SEM003`; a second `project` reports `SEM002`; a manifest
  with none reports `SEM001` at line 1, column 1 with an empty model.
- Each known block or property is allowed at most once per containing block.
  The first occurrence is analyzed; later occurrences report `SEM006` for a
  property or `SEM007` for a block, with a hint naming the first location, and
  are otherwise skipped.
- Unknown properties report `SEM004`; unknown blocks report `SEM005`.
- Declaring a known property as a block, or a known block as a property,
  reports `SEM013` instead of "unknown".
- Nested `project` declarations inside any block report `SEM013`.
- Required properties missing from a block report `SEM008` at the containing
  block's location.
- Wrong value kinds (or a missing value) report `SEM009`; invalid values report
  `SEM010`; invalid identifiers report `SEM011`; invalid paths or patterns
  report `SEM012`.
- An invalid value leaves the affected model field at its default/empty state,
  while other independent declarations are still analyzed. `BuildProfile`
  presence flags record whether `optimization` or `debug_info` was declared even
  if its value was invalid.

### Project block schema

The `project` block accepts these properties and blocks. Every block is
optional and may appear at most once.

| Member | Form | Required | Rules and model representation |
|---|---|---|---|
| `name` | property | yes | Non-empty string matching project-name rules: starts with a lowercase ASCII letter, continues with lowercase letters, digits, `-`, or `_`, at most 64 characters. Stored in `identity.name`. |
| `package` | property | no | String matching package-name rules: one or more dot-separated segments, each satisfying project-name rules, at most 128 characters. Defaults to `name` when omitted. Stored in `identity.package`. |
| `version` | property | yes | String parsed by `src/core/version.nrqba`: non-negative numeric `major.minor` or `major.minor.patch` components with an optional `-label` of ASCII letters, digits, `-`, or `_`. Stored in `identity.version`. |
| `description` | property | no | String, including an empty string. Stored in `description`. |
| `author` | block | no | Author metadata, described below. |
| `sources` | block | no | Source path set. |
| `assets` | block | no | Asset path set. |
| `external` | block | no | External language configuration. |
| `dependencies` | block | no | Dependency declarations. |
| `profiles` | block | no | Named build profiles. |
| `output` | block | no | Output kind, directory, and target selections. |
| `compiler` | block | no | Global compiler tool options. |
| `linker` | block | no | Global linker tool options. |

`identity.root` and `identity.manifest_path` are copied from the `root` and
`file` arguments supplied to the analyzer.

### Path set blocks: `sources` and `assets`

Both blocks share the same schema:

- `include` (required): a non-empty array of non-empty string path patterns.
  Wildcards `*` and `?` are accepted and each entry is resolved with
  `resolve_pattern` against the project root.
- `exclude` (optional): an array of non-empty string path patterns. It may be
  empty; entries use the same pattern rules.

Entries that are not strings report `SEM009`; empty strings report `SEM010`;
invalid patterns report `SEM012`. `PathSet.present` records whether the block
was declared, and valid entries are kept in declaration order.

### Tool option blocks: `compiler` and `linker`

`compiler` accepts one required property and one optional property:

- `options`: an array of non-empty strings. An empty array is valid; each item
  must be a string (`SEM009`) and non-empty (`SEM010`). Every entry is
  validated against the verified self-contained Nirqoba 1.1 flag set: `-O0`,
  `-O1`, `-O2`, `-O3`, `-Os`, `-Oz`, `--fast-math`, `--inspect-cdmm`,
  `--debug`, `--debug-enabled`, `--pgo-generate`, `--native`, `--verbose`,
  `--no-warnings`, `--remarks`, and the validated `=` families
  (`--opt-level=0|1|2|3|s|z`, `--ipo=standard|aggressive|minimal`,
  `--pgo-cold=default|optsize|minsize|optnone`,
  `--target-profile=portable|native|explicit`,
  `--warning-level=low|medium|high`,
  `--warning-confirm=auto|always|never`, and non-empty `--pgo-use=`,
  `--pgo-sample=`, `--remarks=`, `--warnings=`). Unsupported flags,
  separated-value flags (`--target`, `--target-cpu`, `--target-features`), and
  Altair-controlled flags (`-o`, `--out-dir`, `--emit`, `--module-path`,
  `--link-lib`, `--link-arg`) report `SEM014`; empty entries report `SEM010`.
  Invalid `=` values report `SEM014` with the expected value set.
- `module_paths` (optional): an array of non-empty string paths (`SEM009` for
  non-strings, `SEM010` for empty strings, `SEM012` for invalid paths).
  Entries are resolved lexically with `resolve_path` against the project root
  (absolute paths retain their root) and stored as `ResolvedPath` values.

`linker` accepts one required property and one optional property:

- `options`: an array of non-empty strings (`SEM009` for non-strings, `SEM010`
  for empty items); each entry is forwarded as `--link-arg <entry>`.
- `libraries` (optional): an array of non-empty strings (`SEM009` for
  non-strings, `SEM010` for empty items). A plain library name (no whitespace,
  control characters, `<>:"|?*/`, and not starting with `-`) is kept verbatim;
  a string containing `/` or `\` is resolved with `resolve_path` against the
  project root and stored as its normalized value. Invalid names report
  `SEM010`.

Each block may contain only `options` plus its extra property (`SEM004` for
other properties, `SEM005` for blocks, `SEM013` for wrong declaration kind).
`ToolOptions.present` / `module_paths` / `libraries` hold the accepted values
in declaration order.

### Output block

| Member | Form | Required | Default | Rules |
|---|---|---|---|---|
| `kind` | property | no | `executable` | Bare identifier: `executable`, `static-library`, or `shared-library`. |
| `directory` | property | no | `<root>/build` | Non-empty literal path string resolved with `resolve_path` against the root; wildcards are rejected. |
| `filename` | property | no | empty (default artifact naming) | Safe single filename: non-empty; not `.` or `..`; no control characters or `/` or `\`; no `< > : " | ? *`; must not start with a space or end with a dot/space; not a reserved Windows device name. Stored verbatim. |
| `platforms` | property | no | `[windows]` | Non-empty array of unique bare identifiers from `windows`, `linux`, `macos`. |
| `architectures` | property | no | `[x64]` | Non-empty array of unique bare identifiers from `x64`, `x86`, `arm64`. |

Omitted properties retain their defaults whether the whole `output` block is
absent or present. A wrong value kind reports `SEM009`. An invalid kind, empty
directory, invalid filename, empty required array, unsupported choice, or
duplicate choice reports `SEM010`; an invalid directory path reports `SEM012`.
Stored directory paths are already resolved lexically. Planning rejects
non-executable `kind` (`PLAN004`) and lists lacking the running host token
(`PLAN005`).

### Build profiles block

The `profiles` block contains one child block per profile. Child properties
report `SEM013`; nested `project` declarations report `SEM013`. Profile names
must satisfy project-name rules (`SEM011` if invalid; the body is still
analyzed but the profile is not added to the model) and be unique within the
block (`SEM007`; later duplicates are skipped). Accepted profiles are stored in
declaration order.

Each profile body accepts these optional properties:

| Member | Form | Rules | Model fields |
|---|---|---|---|
| `optimization` | property | Bare identifier: `none`, `speed`, or `size`. | `has_optimization`, `optimization` (default `None`). |
| `debug_info` | property | Boolean `true` or `false`. | `has_debug_info`, `debug_info` (default `false`). |
| `compiler_options` | property | Array of non-empty strings; an empty array is valid. Each entry is validated with the same verified self-contained flag rules as `compiler.options` (`SEM014` for unsupported flags, `SEM010` for empty items). | `compiler_options`. |
| `linker_options` | property | Array of non-empty strings; an empty array is valid. Forwarded as `--link-arg <entry>`. | `linker_options`. |

Wrong value kinds report `SEM009`; unsupported optimization levels and empty
string items report `SEM010`. The `has_*` flags record declaration presence
even when the supplied value is invalid. Named profiles are applied exactly as
declared. Built-in `debug` and `release` profiles (used only when a matching
profile is not declared) are planner definitions, not manifest profiles:
`debug` sets optimization `none`, `debug_info = true`, and no extra compiler
options; `release` sets optimization `speed`, `debug_info = false`, and the
compiler option `--ipo=aggressive`.

### Dependencies block

Each child must be a property of the form:

```altair
dependencies {
  nirqoba-core = "1.0"
  helper_lib = "^2.1.0"
}
```

The property name is the dependency name and the value is a non-empty string
version requirement. Dependency names use package-name rules (`SEM011` if
invalid; the requirement is still validated, but the entry is not added to the
model). Requirement type errors report `SEM009` and an empty requirement
reports `SEM010`. Duplicate dependency names report `SEM006`; the first entry
is kept and later duplicates are skipped. Child blocks and nested `project`
declarations report `SEM013`. An absent or empty block produces an empty list;
accepted dependencies appear in declaration order.

### External language block

The `external` block accepts child blocks named `C` and `Cpp`, each at most
once (`SEM007` for a duplicate). Other child blocks report `SEM005`. A property
form of `C` or `Cpp` reports `SEM013`; another property reports `SEM004`; a
nested `project` reports `SEM013`.

Each language block supports:

- `sources` (required): a non-empty array of non-empty string path patterns
  (`*` and `?` allowed), resolved against the project root.
- `include` (optional): an array of non-empty string literal paths. Wildcards
  are rejected here; an empty array is valid. Paths are resolved against the
  project root.

Array item type errors report `SEM009`; empty strings and empty required arrays
report `SEM010`; invalid paths or forbidden wildcards in literal paths report
`SEM012`. Accepted language configurations are stored in declaration order.

### Manifest-relative path semantics

`src/project/paths.nrqba` defines pure lexical path resolution against an
explicit project root; it never uses the process working directory or checks
existence.

```text
enum PathOrigin { Relative, Absolute }
struct ResolvedPath {
    string_owned raw;
    string_owned value;
    PathOrigin origin;
}
```

- `resolve_path(root, raw)` resolves a literal path; `*` and `?` are rejected.
- `resolve_pattern(root, raw)` applies the same rules but allows `*` and `?`.
- An empty root reports `EmptyRoot`; an empty path reports `EmptyPath`.
- Relative paths are normalized and joined to the normalized `root`. A
  relative path may not escape the root: normalized `..` or a `../` prefix
  reports `EscapesRoot`. They receive `PathOrigin.Relative`.
- Absolute drive paths (`C:/...`, `C:\...`) are accepted deliberately, retain
  their own root rather than joining `root`, are normalized, and receive
  `PathOrigin.Absolute`. Drive-relative forms such as `C:foo` report
  `DriveRelative`.
- Root-relative paths such as `/foo` or `\foo` report `RootRelative`.
- UNC paths (`\\server\share\...`) are accepted when normalization leaves both a
  server and a share name; incomplete UNC roots report `InvalidUncRoot`.
- Characters below byte 32, byte 127, and `<`, `>`, `"`, and `|` are forbidden
  (`InvalidCharacter`). A colon is accepted only as an absolute drive prefix.
- Filesystem existence is deliberately separate: `resolved_exists`,
  `resolved_is_file`, and `resolved_is_dir` inspect the normalized `value` of
  an already-resolved path. Lexical resolution and semantic validation never
  call these helpers, so paths need not exist to be valid configuration.
- Spaces are ordinary path characters and are preserved. Forward and backward
  separators are accepted in any mix and normalized to `/`; redundant
  separators and `.`/`..` segments are removed. Equivalent spellings therefore
  produce identical normalized values while `raw` retains the original
  manifest text.

All path/list values in `ProjectModel` are `ResolvedPath` values produced by
these rules; `output.directory` is always resolved with `resolve_path`, while
path-set and external `sources` entries use `resolve_pattern` and external
`include` entries use `resolve_path`.

### Structured project model

`src/project/model.nrqba` defines the typed representation consumed by later
phases:

| Type | Fields |
|---|---|
| `SourceLocation` | `present`, `line`, `column` (one-based manifest position) |
| `ProjectModel` | `location`, `identity`, `description`, `description_location`, `sources`, `assets`, `external`, `dependencies`, `profiles`, `output`, `compiler`, `linker` |
| `ProjectIdentity` | `name`, `name_location`, `package`, `package_location`, `version`, `version_location`, `author`, `root`, `manifest_path` |
| `AuthorMetadata` | `present`, `location`, `name`, `email` |
| `PathSet` | `present`, `location`, `include: List<ResolvedPath>`, `exclude: List<ResolvedPath>` |
| `ExternalLanguageConfig` | `location`, `language`, `sources: List<ResolvedPath>`, `include: List<ResolvedPath>` |
| `Dependency` | `location`, `name`, `requirement` |
| `BuildProfile` | `location`, `name`, `has_optimization`, `optimization`, `has_debug_info`, `debug_info`, `compiler_options`, `linker_options` |
| `OutputConfig` | `location`, `kind`, `directory`, `filename`, `platforms`, `architectures` |
| `ToolOptions` | `present`, `location`, `options`, `module_paths: List<ResolvedPath>`, `libraries: List<string_owned>` (module paths used by `compiler`, libraries used by `linker`) |

`OutputKind` has `Executable`, `StaticLibrary`, and `SharedLibrary`;
`OptimizationLevel` has `None`, `Speed`, and `Size`. `output_kind_name` and
`optimization_name` return their source-level spellings. `empty_model(root,
file)` builds the default empty model; `default_output(root)` supplies the
default executable/Windows/x64 configuration with `default_output_directory(root)`
resolving `build` against the root.

`SourceLocation` is a model-owned type so the model stays independent of AST
internals. `empty_location()` produces `present = false, line = 0, column = 0`;
`location_at(line, column)` produces a present location. The analyzer records
the project block on `ProjectModel.location`, each declared scalar identity or
description property on its `*_location` field, and each declared component on
its component `location`. Package defaults and synthetic output defaults leave
their location absent; invalid or missing values also leave `present = false`.
Later phases can therefore attach diagnostics to the original declaration
without traversing AST handles.

### Semantic diagnostics

Semantic diagnostics have `Severity.Error`, an owned message and hint, and the
manifest file with a one-based line and column. Declaration-level errors point
at the declaration name/keyword; value-level errors (empty strings/arrays,
unsupported choices or versions, invalid paths) point at the offending value
or array item where available.

| Code | Constant | Condition | Typical location |
|---|---|---|---|
| `SEM001` | `CODE_MISSING_PROJECT` | No top-level `project` block | 1:1 |
| `SEM002` | `CODE_MULTIPLE_PROJECTS` | More than one top-level `project` block | Extra `project` keyword |
| `SEM003` | `CODE_UNEXPECTED_TOP_LEVEL` | Non-`project` declaration at top level | Declaration |
| `SEM004` | `CODE_UNKNOWN_PROPERTY` | Property name not allowed in this block | Declaration |
| `SEM005` | `CODE_UNKNOWN_BLOCK` | Block name not allowed in this block | Declaration |
| `SEM006` | `CODE_DUPLICATE_PROPERTY` | Property repeated in one block | Repeated declaration |
| `SEM007` | `CODE_DUPLICATE_BLOCK` | Block repeated in one block, or duplicate profile/language block | Repeated declaration |
| `SEM008` | `CODE_MISSING_REQUIRED` | Required property absent | Containing block |
| `SEM009` | `CODE_TYPE_MISMATCH` | Wrong value kind, missing value, or wrong array item kind | Value/item, or declaration if missing |
| `SEM010` | `CODE_INVALID_VALUE` | Empty value where disallowed, empty required array, invalid/duplicate choice, invalid version/email | Value, item, or array |
| `SEM011` | `CODE_INVALID_IDENTIFIER` | Invalid project, package, dependency, or profile name | Value for project/package; declaration for names |
| `SEM012` | `CODE_INVALID_PATH` | Path or pattern violates lexical path rules | Path item or `output.directory` value |
| `SEM013` | `CODE_WRONG_DECLARATION_KIND` | Known property declared as block, known block as property, or nested `project` | Declaration |
| `SEM014` | `CODE_UNSUPPORTED_OPTION` | Compiler option is not a verified self-contained Nirqoba 1.1 flag, is Altair-controlled, or uses a separated/unaccepted value form | Option string item |

### Project loader

`src/project/loader.nrqba` composes manifest reading with the analyzer:

```text
struct LoadedProject {
    string_owned root;
    string_owned manifest_path;
    SemanticResult analysis;
}
```

`load_project(root)` reads `<root>/build.altair` verbatim through
`manifest_text.load_text`. A missing or unreadable file returns
`Result.Err(ProjectLoadError)` with stage `"manifest"` and a human-readable
message. Once text is read, lexical, syntax, and semantic problems are returned
as diagnostics in `LoadedProject.analysis` rather than as filesystem errors.

`manifest_text` and `manifest` separate text loading from fingerprinting:
`manifest.load` adds a SHA-256 digest over the exact manifest bytes (retaining
the Phase 1 `LoadedManifest` API), while `loader` uses `manifest_text` and
currently does not compute a fingerprint on `LoadedProject`. This split is a
temporary workaround for the Nirqoba generic-instantiation limit (`NRQ3041`)
that occurs when the `hash` module and semantic analyzer graph are combined; it
is recorded with removal requirements in `docs/TODO.md`.

## Fixtures

`tests/fixtures/altair/` contains syntax fixtures for the Phase 2 frontend and
semantic fixtures for the Phase 3 analyzer:

- `valid-project.altair`: a project exercising strings, underscored integers,
  exponent floats, negative numbers, booleans, identifiers, string arrays,
  multiline nested arrays, and nested blocks; parses with zero diagnostics and
  one root with 11 children. It is a syntax fixture and is not intended as a
  complete semantic manifest.
- `invalid-syntax.altair`: combined lexical and syntax errors. Its exact sorted
  diagnostics are `PARSE005` at 4:11, `LEX002` at 5:11, `LEX004` at 6:13,
  `LEX001` at 7:9, and `PARSE005` at 7:10.
- `recovery.altair`: an invalid declaration between two valid ones; produces one
  `PARSE004` at 4:3 and recovers both valid declarations.
- `semantic-minimal.altair`: a minimal valid manifest with only required
  `name` and `version`; package, output, and other optional configuration use
  their defaults and remain location-absent.
- `semantic-valid.altair`: a complete valid manifest exercising identity and
  metadata, author, sources/assets, external `C`/`Cpp`, dependencies, profiles,
  output, and compiler/linker options; analyzes with zero diagnostics and a
  fully populated model with component source locations.
- `semantic-invalid.altair`: a syntax-valid manifest with multiple independent
  semantic errors. Its exact diagnostics are `SEM011` at 3:10, `SEM010` at 7:20,
  `SEM009` at 8:18, `SEM010` at 12:22, `SEM009` at 13:20, and `SEM010` at
  17:12; independent valid fields remain in the partial model.

## Explicit limitations

- Phase 3 validates manifests and builds the project model. Phase 4 adds a
  build model, graph, deterministic planner, and plan renderer that consume a
  valid project model. Phase 5 executes plans for Nirqoba sources on Windows
  x64 through the Nirqoba compiler backend, with sequential task execution and
  safe `clean`. Incremental caching, dependency resolution, workspace
  management, packaging, and external-language compilation are not
  implemented.
- Semantic analysis is skipped when lexical or syntax diagnostics exist, so a
  single manifest with syntax errors does not also report semantic errors.
- Models produced for invalid manifests are partial and must not be used for
  planning.
- Path validation is purely lexical; it does not verify that sources, assets,
  include directories, or output directories exist on disk.
- External language blocks are validated configuration only; no C or C++
  compilation is performed.
- Manifest loader fingerprinting is deferred: `LoadedProject` has no manifest
  SHA-256 field until the `NRQ3041` compiler limitation is fixed; callers that
  need a fingerprint currently use `manifest.load` separately.
- No parser or AST support exists for build scripting, expressions, imports,
  includes, or template strings.
- `PARSE003` is defined but not emitted; the current grammar reaches the
  declaration-identifier path through `PARSE004` instead.
- The parser accepts top-level declarations other than `project`; semantic
  analysis reports them as `SEM003` for a manifest.
- No recovery guarantee is made for malformed input beyond progress and
  best-effort isolation of the failing declaration or delimiter.
