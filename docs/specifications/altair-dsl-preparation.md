# Altair DSL — Phase 1 Architectural Preparation

This document records the confirmed design direction for Altair's first-class
`.altair` DSL. It is **architectural preparation only**. The formal grammar,
lexer, AST, and parser are delivered in Phase 2 and documented in
[`../language/specification.md`](../language/specification.md) once implemented.

## Confirmed direction

- **Extension:** `.altair`
- **Default entry file:** `build.altair`
- **Syntax style:** human-readable, declarative, brace-based structured blocks.
- **Declarations:** newline-separated; semicolons are not required.
- **Semantics:** explicit and predictable; both project configuration and build
  descriptions live in one language.
- **Scripting:** controlled build scripting is a future extension, not part of
  the initial grammar.

## What Phase 1 implements

Only the surrounding foundation:

- `.altair` path classification (`src/language/source.nrqba`).
- Manifest filename and canonical layout (`src/project/layout.nrqba`).
- Manifest discovery and raw loading (`src/project/discovery.nrqba`,
  `src/project/manifest.nrqba`).
- SHA-256 fingerprinting of manifest bytes.
- Line/column and source-line helpers (`src/language/source.nrqba`).
- Diagnostic severity, file/line/column locations, and caret rendering.

## What Phase 1 does not implement

- The grammar itself.
- Tokenization, parsing, or AST construction.
- Semantic validation of declarations.
- Any interpretation of manifest contents.

Illustrative syntax appearing elsewhere in the repository is a design
reference, not finalized language behavior. The formal specification in Phase 2
is authoritative once it exists.
