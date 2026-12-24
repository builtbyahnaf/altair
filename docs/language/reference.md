# Altair Language Reference

This is a practical guide to writing `.altair` files. The formal rules and
exact recovery behavior live in
[`specification.md`](specification.md).

## A complete example

```altair
// build.altair
project {
  name = "fixture-project"
  version = "0.1.0"
  description = "Exercises scalar and array values."
  count = 1_000
  ratio = 2.5e1
  offset = -4
  enabled = true
  mode = release
  tags = ["core", "fixture"]
  matrix = [
    [1, 2],
    [true, false],
  ];
  dependencies {
    nirqoba-core = "1.0"
  }
}
```

Declarations are separated by newlines. Semicolons are allowed but optional;
the snippet shows one on `matrix` only to illustrate the alternative.

## Declarations

There are three declaration forms:

| Form | Purpose | Example |
|---|---|---|
| Project | Top-level project block | `project { ... }` |
| Block | Named nested grouping | `dependencies { ... }` |
| Property | Named value | `name = "altair"` |

Property names and block names are identifiers: they start with a letter or
underscore, continue with letters, digits, underscores, or hyphens, and are
case-sensitive. `dependencies`, `nirqoba-core`, and `_internal` are valid
names. `project`, `true`, and `false` are keywords and cannot be names.

Blocks may contain properties, other blocks, and (syntactically) nested
`project` declarations. A nested `project` is reported as `PARSE009`; keep
`project` at the top level. Properties hold a value and cannot contain child
declarations.

## Values

| Value | Examples | Notes |
|---|---|---|
| String | `"hello"`, `"line\nbreak"`, `""` | Double-quoted, single line |
| Integer | `42`, `-4`, `1_000` | Signed 64-bit; underscores between digits |
| Float | `2.5`, `2.5e1`, `-1.5e-3`, `1_0.2_5` | Decimal, optional exponent |
| Boolean | `true`, `false` | Case-sensitive keywords |
| Identifier | `release`, `x86_64-pc-windows-msvc` | Bare name, not quoted |
| Array | `["core", "fixture"]`, `[1, 2]`, `[]` | Any values; newlines and trailing comma allowed |

String escapes: `\"`, `\\`, `\n`, `\r`, `\t`. Other backslash sequences report
`LEX003`. A string cannot span lines; a raw newline before the closing quote
reports `LEX002`.

Number rules:

- Underscores may appear only singly between digits: `1_000` is valid;
  `1_` and `1__0` are malformed. A leading underscore like `_1` starts an
  identifier, not a number.
- A fraction needs digits after `.`: `1.` reports `LEX004`.
- An exponent needs digits after `e`/`E`: `1e` reports `LEX004`.
- Digits followed by letters, such as `12abc`, report `LEX004`.
- A leading `-` is part of the number only when a digit follows immediately.

## Comments and whitespace

```altair
// Line comment to the end of the line.
/* Block comment, which can /* nest */ and span
   multiple lines. */
```

Spaces, tabs, and carriage returns are ignored. Newlines separate
declarations. Inside arrays, newlines are ignored around items and commas.

## Arrays

Arrays may be empty or contain any mix of values, including other arrays:

```altair
empty = []
tags = ["core", "fixture"]
matrix = [
  [1, 2],
  [true, false],
]
```

Items are separated by commas. A trailing comma before `]` is allowed.
Semicolons are not valid inside arrays. Newlines may appear before items, after
commas, and before `]`.

## Canonical form

The AST renderer produces a stable canonical form used by tests:

- two-space indentation;
- one declaration per line, newline-separated;
- blocks always multi-line, even when empty;
- arrays on a single line, with `, ` between items and no trailing comma;
- strings escaped with `\"`, `\\`, `\n`, `\r`, `\t`;
- a property with no parsed value renders as `name = <missing>`.

Comments and original spacing are not preserved by rendering.

## Diagnostics at a glance

Lexical diagnostics:

| Code | Meaning | Typical fix |
|---|---|---|
| `LEX001` | Invalid character | Remove or replace the byte; a lone `/` is not an operator |
| `LEX002` | Unterminated string | Close the string on the same line |
| `LEX003` | Invalid escape | Use `\"`, `\\`, `\n`, `\r`, or `\t` |
| `LEX004` | Invalid number | Fix underscores, fraction/exponent digits, or range |
| `LEX005` | Unterminated block comment | Close with `*/` |

Syntax diagnostics:

| Code | Meaning | Typical fix |
|---|---|---|
| `PARSE001` | Unexpected token | Add the missing token or remove the extra one |
| `PARSE002` | Unexpected end of file | Complete the declaration, value, or block |
| `PARSE003` | Expected identifier | Reserved; not currently emitted |
| `PARSE004` | Expected declaration | Start the line with `name =` or `name {` |
| `PARSE005` | Expected value | Put a value after `=` |
| `PARSE006` | Unclosed array | Add `]` |
| `PARSE007` | Unclosed block | Add `}` for the reported `{` |
| `PARSE008` | Nesting too deep | Reduce block/array nesting below the limit (default 64) |
| `PARSE009` | Nested `project` | Move `project` to the top level |

## Using the frontend from Nirqoba

```nirqoba
import "../src/language/frontend";

let Result<FrontendResult, int> loaded = parse_file("build.altair");
match (loaded) {
    Result.Err(code) => {
        // Filesystem failure; see fs.error_message(code).
    }
    Result.Ok(parsed) => {
        // parsed.document is an AstDocument.
        // parsed.diagnostics is sorted by line and column.
    }
}
```

For in-memory text use `parse_source(file, source)` or
`parse_source_with_max_depth(file, source, max_depth)`. The frontend runs the
lexer and parser only; it does not perform semantic checks or execute project
behavior.

## Inspecting the AST

```nirqoba
import "../src/language/ast";
import "../src/language/ast_render";

var AstDocument doc = parsed.document;
var int32 root = doc.first_root();
while (root != AST_NONE) {
    // declaration_kind, declaration_name, declaration_location, ...
    root = doc.declaration_next(root);
}
```

Arrays expose `array_count`, `array_first`, `array_next`, and `array_at`.
Invalid handles return safe defaults instead of failing. See
[`specification.md`](specification.md) for the complete API and location rules.

## Syntax fixtures

The fixtures under `tests/fixtures/altair/` double as small examples:

- [`valid-project.altair`](../../tests/fixtures/altair/valid-project.altair)
- [`invalid-syntax.altair`](../../tests/fixtures/altair/invalid-syntax.altair)
- [`recovery.altair`](../../tests/fixtures/altair/recovery.altair)
