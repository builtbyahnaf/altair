\# Altair — Eight-Phase Foundation \& MVP Roadmap



\*\*Project:\*\* Altair  

\*\*CLI:\*\* `altair`  

\*\*DSL extension:\*\* `.altair`  

\*\*Default entry file:\*\* `build.altair`  

\*\*Implementation language:\*\* Nirqoba  

\*\*Initial platform:\*\* Windows x64  

\*\*Architecture:\*\* Nirqoba-first, extensible to external language toolchains



\---



\# 1. Core Product Direction



Altair is an independent build system with its own domain-specific language. It should have the natural relationship with Nirqoba that Cargo has with Rust, while remaining architecturally capable of building projects involving other languages and toolchains.



Altair is not simply a compiler wrapper or a collection of configuration files. Its DSL must combine project configuration, build descriptions, and eventually controlled build scripting.



\## Fundamental principles



\- Nirqoba is the primary implementation language for Altair.

\- The DSL is a first-class language with its own lexer, parser, AST, semantic analysis, diagnostics, and execution model.

\- Declarative syntax is the default.

\- Syntax must be human-readable, predictable, and explicit.

\- Use braces for structured blocks.

\- Semicolons must not be required.

\- Preserve precise control without making ordinary projects unnecessarily verbose.

\- Build execution must be deterministic where possible.

\- Build planning and execution must be separated.

\- External compilers, linkers, archivers, and other tools must be invoked through proper process abstractions.

\- Support Nirqoba projects first, but design backend interfaces for other languages.

\- Do not reinvent compilers or linkers unnecessarily.

\- Do not introduce hidden dependencies on Python, Node.js, C++, or another implementation language.

\- Do not sacrifice correctness or architecture merely to ship an early MVP.



\## DSL direction



The following is illustrative syntax, not permission to implement an inconsistent grammar without a formal specification.



```altair

project "MyApplication" {

&#x20;   package: "com.example.application"

&#x20;   version: "1.0.0"

&#x20;   author: "Developer"



&#x20;   sources {

&#x20;       include: \[

&#x20;           "src/\*\*/\*.nrqba"

&#x20;       ]

&#x20;   }



&#x20;   assets {

&#x20;       include: \[

&#x20;           "assets/\*\*"

&#x20;       ]

&#x20;   }



&#x20;   external {

&#x20;       C {

&#x20;           sources: \["native/\*\*/\*.c"]

&#x20;       }



&#x20;       Cpp {

&#x20;           sources: \["native/\*\*/\*.cpp"]

&#x20;       }

&#x20;   }



&#x20;   executable {

&#x20;       windows {

&#x20;           architecture: "x64"

&#x20;       }

&#x20;   }



&#x20;   build {

&#x20;       debug: true

&#x20;   }

}

```



The actual grammar must be formally documented and consistently implemented. Avoid silently treating illustrative constructs as finalized language features.



\## Initial repository structure



Adapt this structure to the repository's actual conventions, but preserve separation of responsibilities.



```text

Altair/

├── src/

│   ├── cli/

│   ├── language/

│   │   ├── lexer/

│   │   ├── parser/

│   │   ├── ast/

│   │   ├── semantic/

│   │   └── diagnostics/

│   ├── project/

│   ├── graph/

│   ├── planner/

│   ├── executor/

│   ├── cache/

│   ├── dependencies/

│   ├── toolchains/

│   │   ├── interfaces/

│   │   └── nirqoba/

│   ├── platform/

│   └── core/

├── tests/

│   ├── lexer/

│   ├── parser/

│   ├── semantic/

│   ├── project/

│   ├── graph/

│   ├── executor/

│   ├── cache/

│   └── integration/

├── examples/

├── docs/

│   ├── architecture/

│   ├── language/

│   ├── guides/

│   └── TODO.md

├── build.altair

├── README.md

├── LICENSE

└── .gitignore

```



\---



\# 2. Mandatory Engineering Rules



These rules apply to every phase.



\## Nirqoba capability policy



\- \[ ] Before implementing a subsystem, inspect the existing Nirqoba standard library, runtime, compiler, and documented APIs.

\- \[ ] Reuse supported Nirqoba functionality rather than duplicating it.

\- \[ ] If a required capability is missing, document it in `docs/TODO.md`.

\- \[ ] Record the missing API or language feature, why Altair needs it, the affected subsystem, and the acceptance criteria for Nirqoba.

\- \[ ] Do not create a workaround in another language.

\- \[ ] Do not emulate a missing Nirqoba capability through fragile or unsafe mechanisms.

\- \[ ] Do not silently weaken the feature's intended behavior.

\- \[ ] Do not terminate the entire Altair phase because one capability is missing.

\- \[ ] Continue implementing independent components and tests that do not depend on the missing capability.

\- \[ ] Keep blocked work isolated behind a clear interface.

\- \[ ] Once the required Nirqoba feature is available, integrate it properly and complete the blocked functionality.

\- \[ ] Remove temporary scaffolding that is no longer necessary.



\*\*Important:\*\* Nirqoba must eventually provide everything necessary to build a proper system-grade build system. Altair must not become an excuse to permanently accept missing language or runtime capabilities.



\## Architecture and quality



\- \[ ] Keep parsing, semantic analysis, planning, and execution separate.

\- \[ ] Use explicit data models and well-defined subsystem interfaces.

\- \[ ] Prefer deterministic behavior.

\- \[ ] Handle malformed input and OS failures without crashing.

\- \[ ] Avoid unnecessary allocations and repeated filesystem operations.

\- \[ ] Prefer the best practical algorithm and data structure for runtime performance.

\- \[ ] Accept compile-time processing and precomputation when it improves runtime performance without harming maintainability.

\- \[ ] Avoid premature abstractions that add complexity without serving a real requirement.

\- \[ ] No fake implementations, placeholder success responses, or silently ignored errors.

\- \[ ] No known correctness gaps at phase completion.



\## Git and commit requirements



\*\*Every phase must target 40 meaningful atomic commits. Thirty is the absolute minimum.\*\*



\- \[ ] Target: 40 meaningful commits per phase.

\- \[ ] Minimum: 30 meaningful commits per phase.

\- \[ ] Every commit must represent a logically complete, reviewable change.

\- \[ ] Use GitHub-conventional commit messages.

\- \[ ] Keep commits atomic. Do not combine unrelated subsystems.

\- \[ ] Do not manufacture commits by splitting trivial changes artificially.

\- \[ ] Do not use empty commits.

\- \[ ] Do not add `Co-authored-by` trailers or AI attribution.

\- \[ ] Preserve existing user work and repository history.

\- \[ ] Never reset, overwrite, or discard unrelated changes.

\- \[ ] Do not push unless explicitly authorized.



Suggested commit message styles:



```text

feat(lexer): implement token classification

feat(parser): add nested block parsing

feat(project): validate project metadata

feat(graph): detect dependency cycles

feat(executor): implement process-backed execution

feat(cache): add artifact fingerprinting

fix(parser): reject malformed string escapes

fix(executor): propagate child process failures

test(semantic): cover duplicate declarations

docs(language): specify array and block syntax

refactor(core): isolate diagnostic reporting

perf(graph): optimize dependency traversal

```



At the end of each phase, provide:

1\. Starting and ending commit hashes.

2\. Total meaningful commits.

3\. Implemented functionality.

4\. Tests and their actual results.

5\. Known limitations.

6\. Nirqoba dependencies or blockers recorded in `docs/TODO.md`.

7\. Confirmation that no unauthorized files or unrelated work were modified.



\## Testing policy



\- \[ ] Build the relevant implementation before testing.

\- \[ ] Avoid repeatedly running complete test suites during implementation.

\- \[ ] Run focused checks when necessary to diagnose a specific issue.

\- \[ ] After implementation, run the relevant complete test suites once.

\- \[ ] Fix failures and rerun only affected tests or suites.

\- \[ ] Include positive, negative, boundary, malformed-input, and regression tests.

\- \[ ] Never report an unexecuted test as passing.

\- \[ ] Do not claim cross-platform support without actual platform validation.



\---



\# Phase 1 — Project Foundation and Architecture



\*\*Objective:\*\* Establish Altair's architecture, repository foundations, development infrastructure, and formal technical direction.



\## 1.1 Repository and implementation foundation



\- \[ ] Establish the Altair repository structure.

\- \[ ] Configure Nirqoba as the primary implementation language.

\- \[ ] Establish the compiler invocation and local development workflow.

\- \[ ] Create a minimal executable entry point.

\- \[ ] Establish consistent module and naming conventions.

\- \[ ] Configure `.gitignore`.

\- \[ ] Create an initial test infrastructure.

\- \[ ] Establish a consistent diagnostic and error-reporting foundation.

\- \[ ] Define the boundary between CLI, language frontend, build engine, and toolchains.

\- \[ ] Establish a clear platform abstraction boundary.



\## 1.2 Architecture specification



Document:



\- \[ ] Overall system architecture.

\- \[ ] DSL frontend architecture.

\- \[ ] Project representation.

\- \[ ] Build planning architecture.

\- \[ ] Build graph representation.

\- \[ ] Execution architecture.

\- \[ ] Toolchain abstraction.

\- \[ ] Cache architecture.

\- \[ ] Error propagation.

\- \[ ] Platform-specific responsibilities.

\- \[ ] Future extensibility for additional languages.



\## 1.3 Nirqoba capability audit



Inspect existing capabilities needed for:



\- \[ ] File and directory operations.

\- \[ ] Path normalization and manipulation.

\- \[ ] Glob matching.

\- \[ ] Process execution.

\- \[ ] Child process output handling.

\- \[ ] Environment variables.

\- \[ ] Hashing.

\- \[ ] Collections and data structures.

\- \[ ] Concurrency and synchronization.

\- \[ ] Binary file operations.

\- \[ ] Atomic file operations.

\- \[ ] Required serialization and parsing functionality.



Document missing capabilities in `docs/TODO.md`. Do not implement alternative-language workarounds.



\## Acceptance criteria



\- \[ ] Altair compiles into a native executable using Nirqoba.

\- \[ ] Repository architecture is documented.

\- \[ ] Subsystem boundaries are established.

\- \[ ] Test infrastructure works.

\- \[ ] Nirqoba capability gaps are documented.

\- \[ ] No artificial dependency on another implementation language exists.



\## Suggested commit sequence



```text

feat(core): establish Altair project foundation

build(nirqoba): configure native development workflow

feat(cli): add executable entry point

feat(core): establish subsystem boundaries

feat(diagnostics): add foundational diagnostic model

feat(platform): establish platform abstraction

test(core): initialize test infrastructure

docs(architecture): document system architecture

docs(core): define development conventions

docs: document Nirqoba capability requirements

```



\---



\# Phase 2 — Altair DSL Specification, Lexer and Parser



\*\*Objective:\*\* Build the actual language frontend. `.altair` must become a properly parsed language, not a collection of string searches or configuration hacks.



\## 2.1 Formal language specification



Create `docs/language/specification.md`.



Define:



\- \[ ] Source encoding.

\- \[ ] Identifiers.

\- \[ ] Keywords.

\- \[ ] Strings and escape sequences.

\- \[ ] Numeric literals.

\- \[ ] Boolean literals.

\- \[ ] Comments.

\- \[ ] Arrays and collection literals.

\- \[ ] Key-value declarations.

\- \[ ] Nested blocks.

\- \[ ] Newline handling.

\- \[ ] Whitespace handling.

\- \[ ] Block termination.

\- \[ ] Duplicate declaration behavior.

\- \[ ] Reserved words.

\- \[ ] Invalid syntax behavior.

\- \[ ] Source location tracking.



Preserve the brace-based, semicolon-free design.



\## 2.2 Lexer



Implement:



\- \[ ] Token definitions.

\- \[ ] Identifier recognition.

\- \[ ] Keyword recognition.

\- \[ ] String tokenization.

\- \[ ] Escape processing.

\- \[ ] Numeric tokenization.

\- \[ ] Boolean tokenization.

\- \[ ] Punctuation recognition.

\- \[ ] Array delimiters.

\- \[ ] Block delimiters.

\- \[ ] Comment handling.

\- \[ ] Whitespace and newline handling.

\- \[ ] Source offsets and line/column tracking.

\- \[ ] Invalid character diagnostics.

\- \[ ] Unterminated string diagnostics.

\- \[ ] Malformed escape diagnostics.



\## 2.3 Parser



Implement:



\- \[ ] Project declaration parsing.

\- \[ ] Nested block parsing.

\- \[ ] Key-value parsing.

\- \[ ] Array parsing.

\- \[ ] String and numeric expressions supported by the initial grammar.

\- \[ ] Boolean values.

\- \[ ] Declaration ordering rules.

\- \[ ] Parser recovery where safe.

\- \[ ] Unexpected token diagnostics.

\- \[ ] Missing block terminator diagnostics.

\- \[ ] Invalid declaration diagnostics.

\- \[ ] Source location preservation in AST nodes.



\## 2.4 AST



Create explicit AST representations for:



\- \[ ] Project declarations.

\- \[ ] Metadata declarations.

\- \[ ] Generic configuration declarations.

\- \[ ] Arrays.

\- \[ ] Scalar values.

\- \[ ] Nested blocks.

\- \[ ] Source locations.

\- \[ ] Comments if required for future formatting or tooling.



Avoid coupling AST nodes directly to execution.



\## Acceptance criteria



\- \[ ] Altair can tokenize and parse a complete `.altair` file.

\- \[ ] Nested structures work.

\- \[ ] Semicolons are not required.

\- \[ ] Invalid syntax produces useful diagnostics.

\- \[ ] Parser tests cover valid and invalid inputs.

\- \[ ] AST output is stable and inspectable.

\- \[ ] No ad-hoc string parsing is used as a substitute for the grammar.



\## Suggested commit sequence



```text

feat(language): define initial DSL grammar

feat(lexer): add token representation

feat(lexer): implement identifier scanning

feat(lexer): implement keyword recognition

feat(lexer): implement string scanning

feat(lexer): validate string escapes

feat(lexer): add numeric literals

feat(lexer): add boolean literals

feat(lexer): implement comment handling

feat(lexer): track source locations

feat(ast): add project declaration nodes

feat(ast): add nested block nodes

feat(ast): add scalar and array nodes

feat(parser): implement project parsing

feat(parser): implement nested block parsing

feat(parser): implement property parsing

feat(parser): implement array parsing

feat(parser): add parser diagnostics

test(lexer): add tokenization fixtures

test(parser): add grammar fixtures

docs(language): document lexical rules

docs(language): document initial grammar

```



\---



\# Phase 3 — Semantic Analysis and Project Model



\*\*Objective:\*\* Turn syntactically valid DSL files into validated, strongly structured project definitions.



Parsing successfully must not mean that a project is valid.



\## 3.1 Semantic analysis



Implement:



\- \[ ] Project declaration validation.

\- \[ ] Required field validation.

\- \[ ] Allowed field validation.

\- \[ ] Duplicate property detection.

\- \[ ] Duplicate block detection where prohibited.

\- \[ ] Type validation.

\- \[ ] Value validation.

\- \[ ] Empty and invalid identifier checks.

\- \[ ] Unsupported configuration detection.

\- \[ ] Context-sensitive validation.

\- \[ ] Useful error locations.

\- \[ ] Multiple diagnostics where safe.



\## 3.2 Project model



Create structured models for:



\- \[ ] Project identity.

\- \[ ] Package name.

\- \[ ] Version.

\- \[ ] Author metadata.

\- \[ ] Project root.

\- \[ ] Source configuration.

\- \[ ] Asset configuration.

\- \[ ] External language configuration.

\- \[ ] Dependencies.

\- \[ ] Build profiles.

\- \[ ] Target platforms.

\- \[ ] Target architectures.

\- \[ ] Output configuration.

\- \[ ] Compiler and linker options.



Avoid allowing arbitrary AST traversal throughout the build engine. Convert validated AST data into a stable project model.



\## 3.3 Path semantics



\- \[ ] Resolve paths relative to the manifest location.

\- \[ ] Normalize path representations.

\- \[ ] Handle relative and absolute paths deliberately.

\- \[ ] Reject invalid path configurations.

\- \[ ] Prevent accidental dependence on the process working directory.

\- \[ ] Preserve platform-specific path behavior.

\- \[ ] Distinguish lexical normalization from filesystem existence checks.

\- \[ ] Validate file existence when the corresponding feature requires it.



\## 3.4 Diagnostics



Diagnostics should identify:



\- \[ ] File.

\- \[ ] Line and column.

\- \[ ] Relevant property or block.

\- \[ ] Actual problem.

\- \[ ] Expected value or type when useful.

\- \[ ] Suggested correction where reliable.



Do not invent misleading suggestions.



\## Acceptance criteria



\- \[ ] Valid manifests produce a structured project model.

\- \[ ] Invalid manifests are rejected before planning or execution.

\- \[ ] Manifest-relative path resolution works.

\- \[ ] Duplicate and type errors are detected.

\- \[ ] Semantic validation is independent of the parser.

\- \[ ] Tests cover malformed and semantically invalid projects.



\## Suggested commit sequence



```text

feat(semantic): establish validation pipeline

feat(semantic): validate project declarations

feat(semantic): validate required properties

feat(semantic): detect duplicate declarations

feat(semantic): validate property types

feat(semantic): validate configuration values

feat(project): introduce project model

feat(project): model source configuration

feat(project): model asset configuration

feat(project): model external toolchains

feat(project): model build profiles

feat(project): model target platforms

feat(project): model output configuration

feat(path): implement manifest-relative resolution

feat(path): normalize project paths

feat(diagnostics): improve semantic error reporting

test(semantic): add invalid project fixtures

test(project): add project model tests

test(path): cover path resolution

docs(language): document semantic rules

```



\---



\# Phase 4 — Build Graph and Build Planning



\*\*Objective:\*\* Build the engine that understands what needs to be built, in what order, and why.



The planner must not execute compiler processes directly.



\## 4.1 Build graph



Implement:



\- \[ ] Build node representation.

\- \[ ] Build edge representation.

\- \[ ] Dependency relationships.

\- \[ ] Target relationships.

\- \[ ] Source-to-artifact relationships.

\- \[ ] Build task identity.

\- \[ ] Graph construction.

\- \[ ] Graph validation.

\- \[ ] Cycle detection.

\- \[ ] Topological ordering.

\- \[ ] Dependency traversal.

\- \[ ] Duplicate task elimination.

\- \[ ] Graph diagnostics.



\## 4.2 Initial build tasks



Support planning for:



\- \[ ] Source discovery.

\- \[ ] Source validation.

\- \[ ] Compilation.

\- \[ ] Linking.

\- \[ ] Asset collection.

\- \[ ] Output generation.

\- \[ ] Final artifact registration.



Keep task definitions independent of a particular compiler.



\## 4.3 Build planner



\- \[ ] Convert validated project models into build graphs.

\- \[ ] Determine required tasks.

\- \[ ] Resolve task dependencies.

\- \[ ] Determine execution order.

\- \[ ] Identify invalid configurations.

\- \[ ] Identify unsupported target combinations.

\- \[ ] Track task inputs and outputs.

\- \[ ] Generate inspectable build plans.

\- \[ ] Ensure repeated planning produces equivalent results for equivalent inputs.



\## 4.4 Build plan inspection



Provide an internal representation that can eventually support:



```text

altair plan

```



The initial planner should be testable without executing any compiler.



\## Acceptance criteria



\- \[ ] A valid project produces a build graph.

\- \[ ] Dependency ordering is correct.

\- \[ ] Cycles are detected and reported.

\- \[ ] Duplicate work is not unnecessarily represented.

\- \[ ] Planning does not invoke external tools.

\- \[ ] Build plans are deterministic.

\- \[ ] Graph and planner tests cover complex dependency structures.



\## Suggested commit sequence



```text

feat(graph): introduce build graph model

feat(graph): add build node representation

feat(graph): add dependency edges

feat(graph): implement graph construction

feat(graph): implement cycle detection

feat(graph): add topological ordering

feat(graph): detect duplicate tasks

feat(graph): add graph validation

feat(planner): introduce build planner

feat(planner): plan source discovery

feat(planner): plan compilation tasks

feat(planner): plan linking tasks

feat(planner): plan asset collection

feat(planner): track task inputs and outputs

feat(planner): add deterministic planning

feat(planner): expose plan inspection

test(graph): cover dependency cycles

test(graph): cover ordering and traversal

test(planner): add build plan fixtures

docs(architecture): document build graph

```



\---



\# Phase 5 — Execution Engine and Nirqoba Toolchain



\*\*Objective:\*\* Make Altair execute real build plans and successfully build Nirqoba applications.



This is the first major end-to-end milestone.



\## 5.1 Execution engine



Implement:



\- \[ ] Task execution interface.

\- \[ ] Task lifecycle states.

\- \[ ] Pending, running, succeeded, and failed states.

\- \[ ] Dependency-aware execution.

\- \[ ] Execution result representation.

\- \[ ] Exit code propagation.

\- \[ ] Failure reporting.

\- \[ ] Cancellation and termination behavior where supported.

\- \[ ] Execution logging.

\- \[ ] Output tracking.

\- \[ ] Temporary artifact management.



\## 5.2 Process integration



Use Nirqoba's native process APIs.



\- \[ ] Invoke external tools using argument vectors.

\- \[ ] Avoid shell-string concatenation for normal process invocation.

\- \[ ] Configure working directories.

\- \[ ] Configure environment inheritance and overrides.

\- \[ ] Capture standard output and standard error.

\- \[ ] Preserve binary-safe process output where needed.

\- \[ ] Handle nonzero exit codes.

\- \[ ] Handle missing executables.

\- \[ ] Handle process startup failures.

\- \[ ] Handle interrupted or terminated processes.

\- \[ ] Prevent deadlocks caused by process I/O handling.

\- \[ ] Avoid unbounded output accumulation where practical.



If a required process capability is missing or not validated on a target platform, record it in `docs/TODO.md`. Do not replace Nirqoba process functionality with a different implementation language.



\## 5.3 Nirqoba backend



Implement the first concrete compiler backend.



\- \[ ] Detect or configure the Nirqoba compiler.

\- \[ ] Validate compiler availability.

\- \[ ] Resolve compiler paths.

\- \[ ] Construct compiler arguments safely.

\- \[ ] Pass source files.

\- \[ ] Pass output paths.

\- \[ ] Pass target configuration.

\- \[ ] Pass build profile options.

\- \[ ] Support debug builds.

\- \[ ] Support release builds.

\- \[ ] Support linking.

\- \[ ] Capture compiler diagnostics.

\- \[ ] Propagate compiler failures.

\- \[ ] Register produced artifacts.

\- \[ ] Avoid hardcoding assumptions that prevent future backends.



Use the installed Nirqoba compiler as a child process initially. Do not embed the compiler into Altair.



\## 5.4 First usable commands



Implement:



```text

altair build

altair run

altair clean

```



\- \[ ] `build` parses, validates, plans, and executes a build.

\- \[ ] `run` builds when required and launches the resulting executable.

\- \[ ] `clean` removes only Altair-managed generated artifacts.

\- \[ ] Commands provide useful errors.

\- \[ ] Commands return appropriate exit codes.

\- \[ ] Commands support an explicit project directory or manifest path where appropriate.



\## Acceptance criteria



\- \[ ] Altair builds a real Nirqoba project.

\- \[ ] Compiler arguments are correctly constructed.

\- \[ ] Compiler failures are visible to the user.

\- \[ ] Successful artifacts are tracked.

\- \[ ] `altair run` launches a successfully built application.

\- \[ ] `altair clean` does not delete user source files.

\- \[ ] No compiler or linker implementation is unnecessarily duplicated.



\## Suggested commit sequence



```text

feat(executor): introduce task execution interface

feat(executor): implement task lifecycle

feat(executor): add dependency-aware execution

feat(executor): propagate execution failures

feat(process): integrate Nirqoba process API

feat(process): configure child environments

feat(process): capture compiler output

fix(process): handle child process failures

feat(toolchains): introduce backend interface

feat(nirqoba): implement compiler backend

feat(nirqoba): construct compiler arguments

feat(nirqoba): support debug configuration

feat(nirqoba): support release configuration

feat(nirqoba): register generated artifacts

feat(cli): implement build command

feat(cli): implement run command

feat(cli): implement clean command

test(executor): cover task lifecycle

test(nirqoba): add compiler integration fixtures

docs(toolchains): document Nirqoba backend

```



\---



\# Phase 6 — Incremental Builds, Artifact Tracking and Cache



\*\*Objective:\*\* Make Altair practical for repeated development builds instead of recompiling everything unnecessarily.



\## 6.1 Artifact management



\- \[ ] Establish a dedicated Altair build-output directory.

\- \[ ] Track generated artifacts.

\- \[ ] Track intermediate artifacts.

\- \[ ] Track artifact ownership.

\- \[ ] Separate outputs by target and build profile.

\- \[ ] Prevent collisions between projects.

\- \[ ] Implement safe cleanup.

\- \[ ] Avoid modifying source files.



\## 6.2 Input fingerprinting



Use Nirqoba's hashing foundation.



\- \[ ] Fingerprint source files.

\- \[ ] Fingerprint relevant build configuration.

\- \[ ] Fingerprint compiler identity and relevant version information.

\- \[ ] Include relevant compiler arguments.

\- \[ ] Include dependency information.

\- \[ ] Include target platform and architecture.

\- \[ ] Include build profile.

\- \[ ] Define stable fingerprint serialization.

\- \[ ] Avoid relying solely on timestamps for correctness.

\- \[ ] Detect changed and unchanged inputs.



\## 6.3 Incremental build decisions



\- \[ ] Determine whether a task needs rebuilding.

\- \[ ] Reuse valid existing artifacts.

\- \[ ] Invalidate dependent tasks when inputs change.

\- \[ ] Invalidate outputs when relevant configuration changes.

\- \[ ] Rebuild missing or corrupted artifacts.

\- \[ ] Avoid false cache hits.

\- \[ ] Keep build results reproducible where possible.



\## 6.4 Cache management



\- \[ ] Implement local cache storage.

\- \[ ] Define cache metadata.

\- \[ ] Validate cached artifact metadata.

\- \[ ] Handle interrupted writes.

\- \[ ] Prevent partially written artifacts from being treated as valid.

\- \[ ] Implement cache cleanup.

\- \[ ] Provide a cache invalidation mechanism.

\- \[ ] Document cache behavior.



\## Acceptance criteria



\- \[ ] Unchanged projects avoid unnecessary compilation.

\- \[ ] Modified source files trigger appropriate rebuilds.

\- \[ ] Configuration changes invalidate affected tasks.

\- \[ ] Missing artifacts are rebuilt.

\- \[ ] Corrupted cache entries are rejected.

\- \[ ] Cache behavior is deterministic and testable.

\- \[ ] Cache operations do not compromise source files.



\## Suggested commit sequence



```text

feat(artifacts): establish artifact registry

feat(artifacts): track generated outputs

feat(artifacts): separate target outputs

feat(artifacts): implement safe cleanup

feat(cache): introduce cache metadata

feat(cache): implement input fingerprinting

feat(cache): fingerprint compiler configuration

feat(cache): fingerprint target configuration

feat(cache): fingerprint dependency inputs

feat(cache): validate cached artifacts

feat(cache): implement cache lookup

feat(cache): implement cache storage

feat(cache): handle interrupted writes

feat(cache): invalidate dependent tasks

feat(cache): detect missing artifacts

feat(cache): add cache cleanup

feat(planner): integrate incremental decisions

test(cache): cover unchanged inputs

test(cache): cover changed inputs

test(cache): cover invalid cache entries

docs(cache): document incremental build behavior

```



\---



\# Phase 7 — Dependencies, External Toolchains and Multi-Language Foundations



\*\*Objective:\*\* Establish the foundations that allow Altair to grow beyond a single-language compiler wrapper.



Nirqoba remains the primary supported language, but the architecture must not assume that every project consists exclusively of `.nrqba` files.



\## 7.1 Dependency model



\- \[ ] Define dependency declarations in the DSL.

\- \[ ] Represent direct dependencies.

\- \[ ] Represent dependency versions or constraints.

\- \[ ] Validate dependency declarations.

\- \[ ] Detect duplicate and conflicting declarations.

\- \[ ] Define dependency resolution boundaries.

\- \[ ] Support local path dependencies.

\- \[ ] Establish a registry-provider abstraction.

\- \[ ] Define dependency metadata.

\- \[ ] Define dependency identity and integrity information.



Do not pretend that a remote package registry exists if it has not been implemented.



\## 7.2 Resolution foundations



\- \[ ] Resolve local dependencies.

\- \[ ] Normalize dependency paths.

\- \[ ] Validate dependency manifests where applicable.

\- \[ ] Detect dependency cycles.

\- \[ ] Construct dependency relationships.

\- \[ ] Integrate resolved dependencies into the build graph.

\- \[ ] Define deterministic resolution behavior.

\- \[ ] Provide clear resolution diagnostics.



Remote registry support, secure downloads, package signing, and publishing may be added when their foundations are ready. Do not implement insecure substitutes.



\## 7.3 External toolchain abstraction



Create a stable interface for external toolchains.



It should eventually support:



\- \[ ] C compiler.

\- \[ ] C++ compiler.

\- \[ ] Linker.

\- \[ ] Archiver.

\- \[ ] Resource compiler where applicable.

\- \[ ] Other language compilers.

\- \[ ] Custom build tools.



The interface should cover:



\- \[ ] Toolchain identity.

\- \[ ] Toolchain discovery.

\- \[ ] Availability checks.

\- \[ ] Target compatibility.

\- \[ ] Argument generation.

\- \[ ] Environment configuration.

\- \[ ] Input and output declarations.

\- \[ ] Diagnostics.

\- \[ ] Exit status.

\- \[ ] Artifact registration.



\## 7.4 Initial external language integration



\- \[ ] Implement a basic C toolchain adapter if the required Nirqoba process and filesystem capabilities are available.

\- \[ ] Implement a basic C++ toolchain adapter if supported.

\- \[ ] Support explicit source selection.

\- \[ ] Support compiler and linker options.

\- \[ ] Support mixed-language linking where technically valid.

\- \[ ] Keep language-specific logic inside the corresponding adapter.

\- \[ ] Do not contaminate the core build graph with compiler-specific assumptions.



If required Nirqoba capabilities are missing, record them in `docs/TODO.md` and continue independent work on the interfaces, project model, tests, and documentation.



\## Acceptance criteria



\- \[ ] Local dependencies can be represented and resolved.

\- \[ ] Dependencies enter the build graph correctly.

\- \[ ] Toolchains are abstracted from the core engine.

\- \[ ] Nirqoba remains the primary working backend.

\- \[ ] External compiler integration does not require changing the core architecture.

\- \[ ] Unsupported features are reported honestly.



\## Suggested commit sequence



```text

feat(dependencies): introduce dependency model

feat(dependencies): parse dependency declarations

feat(dependencies): validate dependency metadata

feat(dependencies): support local path dependencies

feat(dependencies): implement local resolution

feat(dependencies): detect dependency cycles

feat(dependencies): integrate resolved dependencies

feat(toolchains): define external toolchain interface

feat(toolchains): add toolchain discovery

feat(toolchains): add toolchain validation

feat(toolchains): model compiler arguments

feat(toolchains): model linker arguments

feat(toolchains): add artifact output contracts

feat(toolchains): add diagnostic propagation

feat(c): introduce C toolchain adapter

feat(cpp): introduce C++ toolchain adapter

test(dependencies): cover local resolution

test(dependencies): cover dependency cycles

test(toolchains): cover adapter contracts

docs(toolchains): document external backend architecture

```



\---



\# Phase 8 — CLI Completion, Reliability, Documentation and MVP Release



\*\*Objective:\*\* Turn the implemented foundations into a coherent, usable Altair MVP.



This phase focuses on integration, usability, reliability, and release readiness rather than introducing unnecessary experimental language features.



\## 8.1 CLI completion



Implement and validate:



```text

altair new

altair build

altair run

altair clean

altair check

altair plan

altair test

altair add

```



Only expose commands whose functionality is actually implemented.



\- \[ ] `new`: create a valid starter project.

\- \[ ] `build`: build the project.

\- \[ ] `run`: build and execute the application.

\- \[ ] `clean`: remove generated artifacts safely.

\- \[ ] `check`: validate the manifest and project configuration.

\- \[ ] `plan`: inspect the planned build graph.

\- \[ ] `test`: invoke the project's supported test workflow.

\- \[ ] `add`: add a supported dependency declaration.

\- \[ ] Add consistent help output.

\- \[ ] Add version output.

\- \[ ] Add useful usage errors.

\- \[ ] Add consistent exit codes.

\- \[ ] Support explicit manifest paths where appropriate.



\## 8.2 DSL usability



\- \[ ] Finalize the MVP grammar.

\- \[ ] Document every supported declaration.

\- \[ ] Document types and accepted values.

\- \[ ] Document defaults.

\- \[ ] Document platform configuration.

\- \[ ] Document source and asset patterns.

\- \[ ] Document external toolchain declarations.

\- \[ ] Document dependency declarations.

\- \[ ] Provide complete examples.

\- \[ ] Ensure diagnostics refer to actual DSL syntax.

\- \[ ] Keep future procedural features out of the initial grammar unless fully implemented.



\## 8.3 Reliability and security



\- \[ ] Validate all manifest-controlled paths.

\- \[ ] Avoid unsafe command construction.

\- \[ ] Handle malformed manifests.

\- \[ ] Handle missing compilers.

\- \[ ] Handle permission failures.

\- \[ ] Handle interrupted builds.

\- \[ ] Handle corrupted cache entries.

\- \[ ] Handle missing source files.

\- \[ ] Handle invalid target configurations.

\- \[ ] Avoid deleting files outside Altair-managed output directories.

\- \[ ] Prevent incomplete build artifacts from being marked successful.

\- \[ ] Ensure failures propagate to the CLI.



\## 8.4 Integration testing



Test complete workflows:



\- \[ ] Create a new project.

\- \[ ] Validate a project.

\- \[ ] Build a minimal Nirqoba project.

\- \[ ] Run the resulting executable.

\- \[ ] Rebuild an unchanged project.

\- \[ ] Modify a source file and rebuild.

\- \[ ] Change build configuration and rebuild.

\- \[ ] Clean generated artifacts.

\- \[ ] Handle missing compiler.

\- \[ ] Handle malformed manifest.

\- \[ ] Handle invalid source paths.

\- \[ ] Handle failed compiler invocation.

\- \[ ] Handle local dependencies.

\- \[ ] Handle external compiler invocation where supported.



\## 8.5 Documentation



Create or finalize:



\- \[ ] `README.md`

\- \[ ] `docs/architecture/overview.md`

\- \[ ] `docs/language/specification.md`

\- \[ ] `docs/language/reference.md`

\- \[ ] `docs/guides/getting-started.md`

\- \[ ] `docs/guides/project-configuration.md`

\- \[ ] `docs/guides/building-projects.md`

\- \[ ] `docs/guides/dependencies.md`

\- \[ ] `docs/guides/toolchains.md`

\- \[ ] `docs/TODO.md`



Documentation must distinguish implemented functionality from planned functionality.



\## 8.6 MVP release checklist



\- \[ ] Native Nirqoba implementation builds successfully.

\- \[ ] DSL lexer and parser are stable.

\- \[ ] Semantic validation is reliable.

\- \[ ] Build graph generation works.

\- \[ ] Nirqoba compilation works through Altair.

\- \[ ] Execution failures are reported correctly.

\- \[ ] Incremental builds work.

\- \[ ] Local dependency foundations work.

\- \[ ] Toolchain abstraction is established.

\- \[ ] CLI commands behave consistently.

\- \[ ] Examples work from a clean checkout.

\- \[ ] Documentation matches actual behavior.

\- \[ ] No known critical correctness issues remain.

\- \[ ] All required tests pass.

\- \[ ] Platform support claims match actual validation.

\- \[ ] Remaining limitations are documented.



\## Suggested commit sequence



```text

feat(cli): implement project creation

feat(cli): implement project validation

feat(cli): implement build plan command

feat(cli): add consistent help output

feat(cli): add version reporting

feat(cli): standardize command exit codes

feat(cli): implement dependency add command

feat(cli): integrate test command

fix(cli): improve invalid argument handling

fix(core): harden error propagation

fix(paths): prevent unsafe cleanup paths

fix(cache): reject incomplete artifacts

test(integration): cover project creation

test(integration): cover complete build workflow

test(integration): cover run workflow

test(integration): cover incremental builds

test(integration): cover clean behavior

test(integration): cover missing toolchains

test(integration): cover malformed manifests

docs: complete getting started guide

docs: complete DSL reference

docs: document toolchain integration

docs: document MVP limitations

```



\---



\# 3. Cross-Phase Development Rules



\## Independent progress despite Nirqoba blockers



This is a critical requirement.



When a feature depends on a missing Nirqoba capability:



1\. Identify the exact missing capability.

2\. Record it in `docs/TODO.md`.

3\. Explain why Altair needs it.

4\. Define the required Nirqoba behavior and acceptance criteria.

5\. Mark only the dependent implementation tasks as blocked.

6\. Continue all independent tasks.

7\. Implement interfaces and test fixtures where meaningful.

8\. Do not replace the missing capability with another language or unsafe workaround.

9\. Revisit the blocked tasks after Nirqoba provides the capability.

10\. Complete integration and validation before marking the feature done.



A blocker must be specific. "Nirqoba needs improvements" is not sufficient.



\## Build system integrity



\- Keep the DSL frontend independent from the execution engine.

\- Keep the planner independent from compiler-specific details.

\- Keep toolchains replaceable.

\- Keep build graph construction deterministic.

\- Keep cache correctness above cache hit rate.

\- Keep generated files separate from user source files.

\- Never report success when a subprocess or build task has failed.

\- Avoid hidden behavior based on the current working directory.

\- Preserve a clear distinction between configuration errors, planning errors, and execution errors.



\## Performance direction



Prioritize:



\- Efficient lexer and parser traversal.

\- Avoiding unnecessary AST copies.

\- Efficient graph traversal.

\- Avoiding repeated filesystem scans.

\- Stable and efficient artifact fingerprints.

\- Parallel execution only when dependency relationships permit it.

\- Controlled process I/O.

\- Minimal unnecessary allocations.

\- Correct incremental invalidation.



Do not introduce concurrency merely for marketing. Correct dependency ordering and deterministic outputs come first.



\## Platform direction



\- Windows x64 is the initial primary target.

\- Linux should be supported where the underlying Nirqoba capabilities are implemented and validated.

\- Do not claim Linux parity based solely on Windows testing.

\- macOS is not an immediate MVP prerequisite.

\- Platform-specific code must remain isolated behind appropriate abstractions.



\---



\# 4. Final MVP Definition



Altair's foundation/MVP is complete when a developer can:



1\. Create an Altair project.

2\. Describe the project using `build.altair`.

3\. Validate the project configuration.

4\. Discover and organize project sources.

5\. Generate a dependency-aware build graph.

6\. Build a Nirqoba application using the installed Nirqoba compiler.

7\. Execute the resulting application.

8\. Avoid unnecessary recompilation through incremental builds.

9\. Manage generated artifacts safely.

10\. Declare and resolve supported local dependencies.

11\. Use a stable toolchain abstraction that can support additional languages.

12\. Understand errors through useful diagnostics.

13\. Reproduce the workflow using documented commands.



\*\*The MVP does not need to pretend to be a complete replacement for every existing build ecosystem.\*\* It needs to be a genuinely usable, correctly architected build system with a strong DSL, a working Nirqoba backend, and foundations that can scale.



The DSL should be expressive enough to grow into controlled build scripting, but the first release should prioritize declarative clarity and reliable execution.



\*\*Final engineering principle: Build Altair properly in Nirqoba. When Nirqoba lacks something essential, improve Nirqoba rather than hiding the limitation. Keep Altair moving everywhere else.\*\*

