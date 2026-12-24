# Altair Documentation

## Architecture

- [Overview](architecture/overview.md) — Layering, implemented components, and verified Nirqoba capabilities.
- [Subsystems](architecture/subsystems.md) — Responsibilities and boundaries of each subsystem.
- [Design decisions](architecture/design-decisions.md) — Durable architectural decisions and rationale.
- [CLI architecture](architecture/cli.md) — Command-line structure, modules, exit codes, and diagnostics.
- [DSL preparation](specifications/altair-dsl-preparation.md) — Phase 1 confirmed direction for the `.altair` language.

## Language

- [Specification](language/specification.md) — Authoritative `.altair` source model, lexical rules, grammar, AST, recovery, diagnostics, and frontend API.
- [Reference](language/reference.md) — Practical `.altair` syntax guide, examples, diagnostics, and usage.

## Development

- [Building](development/building.md) — Compiling and running the `altair` executable.
- [Testing](development/testing.md) — Static checks, in-process test programs, and executable smoke tests.
- [Version history](development/version-history.md) — Milestones and version increments.

## Deferred work

The missing Nirqoba capabilities that constrain Altair are recorded in
[`TODO.md`](TODO.md).
