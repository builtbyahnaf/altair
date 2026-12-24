# Altair DSL — Phase 1 Architectural Preparation

This document records the confirmed design direction for Altair's first-class
`.altair` DSL as established in Phase 1. It is historical preparation now:
Phase 2 delivered the formal grammar, lexer, AST, parser, and diagnostics, and
Phase 3 delivered semantic validation, manifest-relative path semantics, the
structured project model, and manifest loading/analysis.
[`../language/specification.md`](../language/specification.md) is the
authoritative description of implemented language behavior. A practical guide
is in [`../language/reference.md`](../language/reference.md).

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

Illustrative syntax in this Phase 1 document is a design reference. The
[`specification.md`](../language/specification.md) is authoritative for the
implemented language, including the Phase 3 semantic rules and project model.
