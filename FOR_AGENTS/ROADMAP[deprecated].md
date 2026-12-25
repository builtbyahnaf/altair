\# Altair Development Roadmap

\## 25-Phase Engineering Roadmap



\*\*Project:\*\* Altair  

\*\*Category:\*\* Build System and Developer Infrastructure  

\*\*Implementation Language:\*\* Nirqoba  

\*\*CLI:\*\* `altair`  

\*\*Project Manifest:\*\* `altair.toml`  

\*\*Roadmap Length:\*\* 25 Development Phases  

\*\*Final Phase:\*\* Dedicated Stabilization and Release Readiness



\---



\# 1. Engineering Mission



Altair aims to become a high-performance, deterministic, secure, extensible build system capable of coordinating modern software projects across multiple programming languages, compilers, linkers, platforms, and development environments.



Altair must be more than a collection of build commands. It should provide a complete project-building infrastructure with:



\- Intelligent build graph construction and execution.

\- Fine-grained incremental compilation.

\- Dependency resolution and reproducible builds.

\- Local and remote-ready caching architecture.

\- Multi-language and multi-toolchain orchestration.

\- Native Nirqoba integration.

\- Strong diagnostics and developer feedback.

\- Secure execution and dependency handling.

\- First-class support for coding agents and automated development workflows.

\- Extensible architecture without compromising core correctness.

\- Measurable performance and resource efficiency.



Altair must be implemented primarily in Nirqoba. Native operating-system integration and invocation of legitimate external toolchains are permitted when architecturally necessary.



The objective is not to reinvent every compiler or platform API. The objective is to build a superior orchestration layer that makes different technologies work together coherently.



\## Non-negotiable engineering principles



1\. \*\*Nirqoba-first implementation:\*\* Altair's implementation must be written in Nirqoba. Do not silently migrate core functionality into another language.

2\. \*\*Capability honesty:\*\* Never assume Nirqoba supports an API, feature, or behavior without verifying it.

3\. \*\*Correctness before cleverness:\*\* Optimizations must preserve build correctness, dependency semantics, and reproducibility.

4\. \*\*Performance by measurement:\*\* Every meaningful performance optimization must have a measurable justification.

5\. \*\*Deterministic behavior:\*\* Equivalent inputs and environments must produce predictable build decisions and outputs.

6\. \*\*Security by architecture:\*\* Process execution, dependencies, plugins, caches, and filesystem operations must be designed with explicit trust boundaries.

7\. \*\*Modular architecture:\*\* Components must have explicit responsibilities and stable interfaces.

8\. \*\*No fake functionality:\*\* No placeholder implementation presented as production-ready functionality.

9\. \*\*Test-driven verification:\*\* Every phase must introduce meaningful automated tests.

10\. \*\*Agent-friendly infrastructure:\*\* Coding agents must be able to understand, inspect, operate, and troubleshoot Altair through structured interfaces.



\---



\# 2. Mandatory Development Protocol



These rules apply to all 25 phases.



\## 2.1 Atomic commits



Every meaningful implementation unit must be committed separately.



\- Use small, focused, logically complete commits.

\- Never combine unrelated changes into a single commit.

\- Each commit must leave the repository in a coherent state.

\- Run the relevant tests before committing.

\- Do not commit broken intermediate states.

\- Use meaningful conventional commit messages.

\- Do not create artificial commits merely to inflate commit counts.

\- Never use `Co-authored-by` trailers.

\- Never attribute commits to AI agents or add AI co-authorship metadata.

\- Do not rewrite shared history or force-push without explicit authorization.



Example:



```text

feat(cli): implement command dispatch

test(cli): cover argument parsing and invalid commands

feat(manifest): add project configuration model

test(manifest): verify schema validation

```



\## 2.2 Required phase workflow



Every phase must follow this sequence:



1\. Inspect the existing repository and implementation.

2\. Read relevant documentation, existing interfaces, and tests.

3\. Identify actual dependencies and architectural constraints.

4\. Write a focused implementation plan.

5\. Identify missing Nirqoba capabilities before relying on them.

6\. Implement the smallest complete architectural unit.

7\. Add or update automated tests.

8\. Run relevant tests and regression tests.

9\. Run formatting, static checks, and compiler diagnostics where available.

10\. Review the complete diff for correctness and unnecessary complexity.

11\. Commit the completed unit atomically.

12\. Update documentation and project tracking.

13\. Report completed work, test evidence, known limitations, and remaining blockers.



\## 2.3 Missing Nirqoba capability protocol



If an Altair feature requires a capability that Nirqoba does not currently provide:



\- Investigate the actual Nirqoba implementation before declaring the capability missing.

\- Document the exact missing capability and why Altair requires it.

\- Specify the required types, APIs, signatures, semantics, error behavior, ownership rules, platform requirements, and acceptance tests.

\- Identify the smallest complete Nirqoba foundation needed.

\- Record the blocker in the repository's root `TODO.md`.

\- Mark it explicitly:



```text

BLOCKED: Awaiting Nirqoba implementation

```



\- Do not pretend the capability exists.

\- Do not implement the missing core in C++, Rust, Python, or another language as a permanent workaround.

\- Continue working on independent Altair components.

\- Where necessary, develop dependent components against a clearly defined interface, keeping them detached from production integration.

\- Temporary mocks or test doubles are permitted only for isolated development and testing. They must never masquerade as production functionality.

\- Connect the implementation only after the Nirqoba capability is actually implemented and verified.

\- Remove temporary mocks and run real integration tests.



A blocker must remain visible until it is genuinely resolved.



\## 2.4 Testing requirements



Tests must be meaningful, repeatable, and automated.



The project must progressively establish:



\- Unit tests.

\- Integration tests.

\- End-to-end CLI tests.

\- Filesystem and process execution tests.

\- Build graph correctness tests.

\- Incremental build tests.

\- Dependency resolution tests.

\- Reproducibility tests.

\- Security tests.

\- Cross-platform tests.

\- Regression tests.

\- Performance benchmarks.

\- Coding-agent workflow tests.



A successful exit code alone is not proof of correctness. Tests must verify actual outputs, side effects, error conditions, and expected behavior.



\---



\# 3. Phase I: Project Establishment and Core Foundation



\## Phase 01: Project Initialization and Working CLI



\*\*Objective:\*\* Establish the Altair repository with a clean project skeleton and a genuinely working command-line interface.



This phase must remain intentionally limited. Do not prematurely implement the build engine, dependency manager, or complex project infrastructure.



\### Implementation



\- Establish the official Altair project structure.

\- Create the primary Nirqoba application entry point.

\- Implement CLI startup and shutdown.

\- Implement argument parsing and command dispatch.

\- Support `--help`, `--version`, and invalid-command handling.

\- Establish consistent exit-code conventions.

\- Add a minimal command registration mechanism.

\- Establish the initial configuration and error-reporting foundations.

\- Create the initial documentation structure.

\- Establish a root `TODO.md`.

\- Establish the testing infrastructure.

\- Add a minimal smoke-test command that demonstrates the CLI is actually executable.



Initial command surface:



```bash

altair --help

altair --version

altair init

altair new

altair build

altair clean

```



Commands that are not implemented must report their actual status. They must not produce fake successful results.



\### Tests



\- CLI launches successfully.

\- Help output is correct.

\- Version output is correct.

\- Unknown commands produce useful errors.

\- Invalid arguments are rejected.

\- Exit codes are consistent.

\- Command dispatch selects the correct handler.

\- Application startup failures are handled.

\- Smoke tests run against the actual compiled executable.



\### Completion criteria



A developer can compile and execute Altair and interact with its initial CLI.



\---



\## Phase 02: Core Architecture, Contracts, and Error Infrastructure



\*\*Objective:\*\* Establish the internal architecture before the implementation grows into an unmaintainable collection of commands.



\### Implementation



Define clear internal boundaries for:



\- CLI and command handling.

\- Core application services.

\- Project and workspace management.

\- Configuration and manifest handling.

\- Build graph.

\- Execution engine.

\- Toolchain integration.

\- Dependency management.

\- Artifact management.

\- Caching.

\- Diagnostics.

\- Security and policy enforcement.

\- Coding-agent interfaces.



Establish:



\- Central error taxonomy.

\- Structured error propagation.

\- Error context and source attribution.

\- Internal result-handling conventions.

\- Stable identifiers for projects, targets, tasks, and artifacts.

\- Explicit interface contracts.

\- Module dependency rules.

\- Configuration ownership.

\- Logging abstractions.



Avoid unnecessary abstractions. An interface should exist because it establishes a real architectural boundary, not because every type needs an interface.



\### Tests



\- Error classification.

\- Error propagation across module boundaries.

\- Context preservation.

\- Invalid state handling.

\- Module contract tests.

\- Dependency-boundary checks.

\- Error formatting tests.



\### Completion criteria



Core modules can evolve independently without creating uncontrolled coupling.



\---



\## Phase 03: Manifest Specification and Configuration Model



\*\*Objective:\*\* Define the project configuration system that will control Altair projects.



Primary manifest:



```text

altair.toml

```



\### Implementation



Define the initial manifest specification.



Support the conceptual configuration areas:



\- Project identity.

\- Project version.

\- Project description.

\- Authors and metadata.

\- Workspace membership.

\- Source directories.

\- Build targets.

\- Languages.

\- Toolchain configuration.

\- Dependencies.

\- Build profiles.

\- Compiler options.

\- Linker options.

\- Platform constraints.

\- Environment configuration.

\- Testing configuration.

\- Packaging configuration.

\- Security policies.



Define:



\- Required and optional fields.

\- Default values.

\- Type validation.

\- Unknown-field behavior.

\- Duplicate-key behavior.

\- Schema versioning.

\- Backward-compatibility policy.

\- Configuration precedence.

\- Environment-variable interpolation policy.



Do not silently accept malformed configuration.



\### Tests



\- Valid manifest parsing.

\- Missing required fields.

\- Invalid field types.

\- Duplicate keys.

\- Unknown fields.

\- Invalid versions.

\- Invalid paths.

\- Invalid target declarations.

\- Default resolution.

\- Schema-version compatibility.

\- Large manifest handling.



\### Completion criteria



Altair has a documented and testable initial configuration contract.



\---



\## Phase 04: Manifest Parser and Configuration Validation Engine



\*\*Objective:\*\* Implement the actual manifest processing pipeline.



\### Implementation



\- Inspect Nirqoba's existing parsing capabilities.

\- Implement or integrate a suitable TOML parser through Nirqoba.

\- Preserve useful source locations.

\- Build typed configuration structures.

\- Implement schema validation.

\- Implement semantic validation.

\- Distinguish syntax errors from semantic errors.

\- Produce structured diagnostics.

\- Support clear validation messages with field paths and source locations.

\- Prevent invalid configuration from entering the build engine.



Do not build a parser that only works for the example manifest.



\### Tests



\- TOML syntax coverage.

\- Nested tables.

\- Arrays and inline tables.

\- Escaped strings.

\- Numeric values.

\- Invalid syntax.

\- Duplicate declarations.

\- Missing values.

\- Type mismatches.

\- Semantic conflicts.

\- Source-location accuracy.

\- Malformed and adversarial input.

\- Parser fuzzing where practical.



\### Completion criteria



Altair can parse and validate real project manifests without silently discarding invalid configuration.



\---



\## Phase 05: Project, Target, and Workspace Model



\*\*Objective:\*\* Establish the internal representation of projects and their relationships.



\### Implementation



Implement:



\- Project model.

\- Workspace model.

\- Target model.

\- Source-file model.

\- Build-profile model.

\- Target dependency declarations.

\- Project discovery.

\- Workspace membership.

\- Root-directory resolution.

\- Project identity.

\- Target identity.

\- Configuration inheritance.

\- Target-level overrides.



Define support for:



\- Executables.

\- Libraries.

\- Static libraries.

\- Shared libraries.

\- Test targets.

\- Custom build targets.



Establish clear rules for workspace-level and target-level configuration.



\### Tests



\- Project discovery.

\- Workspace discovery.

\- Multiple project handling.

\- Duplicate target names.

\- Invalid target references.

\- Target dependency validation.

\- Configuration inheritance.

\- Path resolution.

\- Missing source directories.

\- Circular project relationships.



\### Completion criteria



Altair can load a project or workspace into a validated internal model.



\---



\# 4. Phase II: System Integration and Build Engine



\## Phase 06: Native Filesystem and Path Infrastructure



\*\*Objective:\*\* Establish a reliable filesystem foundation for project discovery, build planning, and artifact management.



\### Implementation



Build on Nirqoba's existing filesystem and path capabilities where verified.



Implement or complete the Altair-facing abstractions for:



\- File and directory inspection.

\- Directory traversal.

\- File creation and deletion.

\- File copying and moving.

\- File metadata.

\- File timestamps.

\- File-size retrieval.

\- Canonical path handling.

\- Relative and absolute paths.

\- Path normalization.

\- Path joining and decomposition.

\- Glob and wildcard matching.

\- Recursive discovery.

\- Temporary directories.

\- Atomic file replacement.

\- File locking where required.



Define path identity and comparison rules across supported platforms.



Avoid assuming that path strings are universally interchangeable.



\### Tests



\- Nested directory traversal.

\- Unicode paths.

\- Spaces in paths.

\- Relative and absolute paths.

\- Path normalization.

\- Symlink handling.

\- Missing files.

\- Permission failures.

\- Wildcard matching.

\- Large directory trees.

\- Concurrent filesystem operations.

\- Atomic-write behavior.

\- Platform-specific path behavior.



\### Completion criteria



Filesystem behavior is predictable and sufficiently tested for build-system use.



\---



\## Phase 07: Process Execution and Environment Management



\*\*Objective:\*\* Implement reliable orchestration of external compilers, linkers, scripts, and system utilities.



\### Implementation



Use Nirqoba's native process and environment foundations where available.



Implement:



\- Process creation.

\- Argument-vector execution.

\- Working-directory configuration.

\- Environment-variable configuration.

\- Environment inheritance.

\- Standard input handling.

\- Standard output capture.

\- Standard error capture.

\- Exit-code retrieval.

\- Process timeout handling.

\- Process termination.

\- Process cancellation.

\- Child-process lifecycle management.

\- Process-tree management where supported.

\- Output streaming.

\- Safe argument handling.



Never build commands by blindly concatenating untrusted strings into shell commands.



Prefer direct executable invocation with explicit argument arrays.



Define platform-specific behavior and document limitations.



\### Tests



\- Successful process execution.

\- Missing executable.

\- Invalid arguments.

\- Nonzero exit codes.

\- Standard output capture.

\- Standard error capture.

\- Environment propagation.

\- Working-directory behavior.

\- Timeout behavior.

\- Cancellation.

\- Large output streams.

\- Unicode arguments.

\- Paths containing spaces.

\- Child-process cleanup.

\- Injection-resistance tests.



\### Completion criteria



Altair can reliably launch and supervise external toolchains.



\---



\## Phase 08: Toolchain Discovery and Compiler Adapter Architecture



\*\*Objective:\*\* Establish a unified abstraction for different compilers, linkers, and toolchain environments.



\### Implementation



Implement:



\- Toolchain interface.

\- Compiler adapter interface.

\- Linker adapter interface.

\- Toolchain discovery.

\- Executable resolution.

\- Toolchain version detection.

\- Capability detection.

\- Toolchain validation.

\- Configurable toolchain selection.

\- Platform-specific toolchain metadata.

\- Toolchain invocation configuration.



Initial integration priorities:



1\. Nirqoba compiler.

2\. C and C++ toolchains.

3\. Rust toolchain.

4\. JVM toolchain ecosystem.

5\. Additional toolchains through future adapters.



Do not hardcode one compiler's behavior into the build engine.



Compiler adapters must report their actual capabilities rather than claiming universal support.



\### Tests



\- Toolchain discovery.

\- Missing toolchains.

\- Multiple installed versions.

\- Invalid toolchain paths.

\- Version detection.

\- Capability detection.

\- Compiler adapter contract tests.

\- Linker adapter contract tests.

\- Toolchain invocation.

\- Unsupported feature handling.



\### Completion criteria



Altair can discover and communicate with external toolchains through defined interfaces.



\---



\## Phase 09: Build Graph and Dependency Analysis



\*\*Objective:\*\* Establish the central dependency model that determines what must be built and in what order.



\### Implementation



Build a directed acyclic graph representation for build tasks.



Implement:



\- Build nodes.

\- Build edges.

\- Target dependencies.

\- Task dependencies.

\- Source dependencies.

\- Generated-file dependencies.

\- Dependency validation.

\- Topological ordering.

\- Cycle detection.

\- Reachability analysis.

\- Graph pruning.

\- Target selection.

\- Build-plan generation.



The graph must represent actual relationships rather than relying on directory ordering or manually maintained execution sequences.



Define how generated files enter and leave the graph.



\### Tests



\- Simple dependency graphs.

\- Deep dependency graphs.

\- Wide dependency graphs.

\- Multiple independent targets.

\- Shared dependencies.

\- Cyclic dependencies.

\- Missing dependencies.

\- Invalid references.

\- Graph pruning.

\- Stable graph ordering.

\- Large graph construction.

\- Graph consistency after configuration changes.



\### Completion criteria



Altair can produce a correct build plan before executing any compilation work.



\---



\## Phase 10: Build Scheduler and Execution Engine



\*\*Objective:\*\* Execute build graphs correctly and efficiently.



\### Implementation



Implement:



\- Build-task lifecycle.

\- Task states.

\- Ready-task detection.

\- Dependency-aware execution.

\- Sequential execution.

\- Parallel execution.

\- Worker management.

\- Resource-aware scheduling.

\- Failure propagation.

\- Cancellation propagation.

\- Task result tracking.

\- Execution summaries.



Establish resource limits for:



\- Concurrent processes.

\- Memory-sensitive tasks.

\- CPU-heavy tasks.

\- I/O-heavy tasks.



Do not blindly maximize concurrency. Scheduling must account for actual resource constraints.



Ensure that dependent tasks never execute before their prerequisites are complete.



\### Tests



\- Sequential builds.

\- Parallel builds.

\- Dependency ordering.

\- Independent task execution.

\- Failed dependency propagation.

\- Task cancellation.

\- Worker limits.

\- Resource contention.

\- Deadlock detection.

\- Scheduler consistency.

\- Repeatability under different execution orders.



\### Completion criteria



Altair can execute a build graph while preserving dependency correctness and handling failures predictably.



\---



\# 5. Phase III: Performance, Incrementality, and Dependencies



\## Phase 11: Input Fingerprinting and Incremental Build Analysis



\*\*Objective:\*\* Determine precisely when build tasks need to be executed again.



\### Implementation



Implement a robust task-input fingerprinting model.



Consider:



\- Source contents.

\- Relevant file metadata.

\- Compiler identity.

\- Compiler version.

\- Compiler arguments.

\- Target configuration.

\- Build profile.

\- Environment inputs.

\- Dependency fingerprints.

\- Generated inputs.

\- Platform information.

\- Relevant build-system configuration.



Use content-based fingerprints where correctness requires them.



Do not rely exclusively on timestamps.



Define explicit rules for:



\- Input changes.

\- Missing outputs.

\- Deleted inputs.

\- Changed compiler versions.

\- Changed flags.

\- Changed dependencies.

\- Configuration changes.

\- Generated files.

\- Non-hermetic tasks.



Avoid invalidating unrelated tasks.



\### Tests



\- Unchanged inputs.

\- Modified source contents.

\- Timestamp-only changes.

\- Compiler-version changes.

\- Flag changes.

\- Environment changes.

\- Dependency changes.

\- Deleted outputs.

\- Missing inputs.

\- Generated-file changes.

\- Fingerprint stability.

\- False-positive and false-negative invalidation tests.



\### Completion criteria



Altair can reliably determine whether an existing build result is still valid.



\---



\## Phase 12: Local Build Cache and Artifact Reuse



\*\*Objective:\*\* Avoid repeating work when an equivalent valid build result already exists.



\### Implementation



Implement:



\- Artifact cache.

\- Cache-key construction.

\- Artifact metadata.

\- Cache lookup.

\- Cache insertion.

\- Cache validation.

\- Cache invalidation.

\- Cache cleanup.

\- Storage quotas.

\- Cache statistics.

\- Cache corruption detection.

\- Atomic cache writes.



Separate the concepts of:



\- Task identity.

\- Task input fingerprint.

\- Build output.

\- Artifact metadata.

\- Cache storage location.



Design cache interfaces so remote caching can be introduced later without rewriting the execution engine.



Never accept a cache entry solely because its filename or key appears correct.



\### Tests



\- Cache hit.

\- Cache miss.

\- Cache invalidation.

\- Corrupted artifacts.

\- Interrupted writes.

\- Concurrent cache access.

\- Cache cleanup.

\- Storage limits.

\- Cache-key stability.

\- Cross-project isolation.

\- Cache integrity verification.

\- Repeated build equivalence.



\### Completion criteria



Altair can safely reuse previously generated artifacts when the complete relevant build inputs match.



\---



\## Phase 13: Dependency Resolution and Package Source Architecture



\*\*Objective:\*\* Introduce a proper dependency-management foundation.



\### Implementation



Implement:



\- Dependency declarations.

\- Direct dependency resolution.

\- Transitive dependency resolution.

\- Version constraints.

\- Dependency source identification.

\- Package identity.

\- Package metadata.

\- Dependency graph construction.

\- Version conflict detection.

\- Source configuration.

\- Local dependency support.

\- Git-based dependency support where appropriate.

\- Registry abstraction.



Design the registry architecture without assuming that a public registry already exists.



Support clear dependency-source policies.



\### Tests



\- Direct dependencies.

\- Transitive dependencies.

\- Compatible versions.

\- Conflicting versions.

\- Missing packages.

\- Invalid version constraints.

\- Local dependencies.

\- Git dependencies.

\- Duplicate package identities.

\- Dependency cycles.

\- Invalid metadata.

\- Unavailable sources.



\### Completion criteria



Altair can resolve a dependency graph and explain why each dependency was selected.



\---



\## Phase 14: Lockfiles and Reproducible Dependency Resolution



\*\*Objective:\*\* Make dependency selection repeatable and auditable.



\### Implementation



Define and implement the Altair lockfile format.



Implement:



\- Exact resolved versions.

\- Source identity.

\- Integrity information.

\- Transitive dependency records.

\- Dependency graph identity.

\- Lockfile generation.

\- Lockfile validation.

\- Lockfile updates.

\- Locked dependency installation.

\- Lockfile compatibility rules.



Distinguish between:



\- Resolving dependencies.

\- Updating dependencies.

\- Building from an existing lockfile.



A normal locked build must not silently modify dependency selections.



\### Tests



\- Lockfile creation.

\- Lockfile parsing.

\- Locked dependency resolution.

\- Dependency changes.

\- Missing lockfile.

\- Corrupted lockfile.

\- Lockfile version compatibility.

\- Integrity mismatch.

\- Repeated resolution stability.

\- Reproducibility across clean environments.



\### Completion criteria



A project can reproduce its resolved dependency graph without silently selecting different versions.



\---



\# 6. Phase IV: Developer Experience and Extensibility



\## Phase 15: Test Orchestration and Test Discovery



\*\*Objective:\*\* Make Altair a proper testing orchestrator rather than merely a compilation tool.



\### Implementation



Implement:



\- Test target declarations.

\- Test discovery.

\- Test executable construction.

\- Test execution.

\- Test filtering.

\- Test selection.

\- Test process isolation.

\- Test output capture.

\- Failure reporting.

\- Test summaries.

\- Test timeouts.

\- Test result formats.



Support external testing frameworks through adapters.



Do not force every language to use a Nirqoba-specific testing framework.



\### Tests



\- Test discovery.

\- No tests found.

\- Single test execution.

\- Multiple test execution.

\- Failed tests.

\- Crashed test processes.

\- Timeouts.

\- Filtering.

\- Test output capture.

\- Parallel test execution.

\- Result serialization.

\- Invalid test configuration.



\### Completion criteria



Altair can reliably discover, build, execute, and report tests across supported toolchains.



\---



\## Phase 16: Diagnostics, Explainability, and Developer Feedback



\*\*Objective:\*\* Make Altair's internal decisions understandable to developers.



\### Implementation



Implement:



\- Structured diagnostics.

\- Severity levels.

\- Diagnostic codes.

\- Source locations.

\- Contextual error messages.

\- Build failure summaries.

\- Dependency explanations.

\- Toolchain failure explanations.

\- Configuration diagnostics.

\- Actionable suggestions.

\- Diagnostic output formats.



Introduce explainability commands:



```bash

altair explain

altair explain target

altair explain dependency

altair explain task

altair why

```



The exact command syntax can evolve, but the underlying diagnostic capabilities must be real.



Developers should be able to understand:



\- Why a task executed.

\- Why a task was skipped.

\- Why an artifact was invalidated.

\- Why a dependency was selected.

\- Why a toolchain was rejected.

\- Why a build failed.

\- Which inputs affected a task.



\### Tests



\- Diagnostic correctness.

\- Source-location accuracy.

\- Error classification.

\- Warning handling.

\- Suggestion validity.

\- Structured output.

\- Build-reason explanations.

\- Dependency explanations.

\- Missing-input explanations.

\- No misleading success messages.



\### Completion criteria



Altair can explain important build decisions instead of forcing developers to reverse-engineer its behavior.



\---



\## Phase 17: Extensibility, Plugin Interfaces, and Custom Build Tasks



\*\*Objective:\*\* Enable controlled expansion without destabilizing Altair's core.



\### Implementation



Define extension points for:



\- Compiler adapters.

\- Linker adapters.

\- Language integrations.

\- Dependency sources.

\- Package registries.

\- Build tasks.

\- Artifact processors.

\- Test frameworks.

\- Packaging formats.

\- Developer tooling.



Implement a controlled custom-task interface.



Define:



\- Plugin identity.

\- Plugin metadata.

\- Compatibility requirements.

\- Versioning.

\- Capabilities.

\- Permissions.

\- Lifecycle.

\- Failure handling.

\- Isolation boundaries.

\- API stability policy.



Do not permit arbitrary plugins to silently bypass core security or build correctness rules.



Separate trusted built-in integrations from third-party extensions.



\### Tests



\- Plugin discovery.

\- Plugin registration.

\- Invalid plugin metadata.

\- Version incompatibility.

\- Missing capabilities.

\- Plugin failure.

\- Permission enforcement.

\- Lifecycle correctness.

\- Duplicate registration.

\- Custom task execution.

\- Plugin isolation boundaries.



\### Completion criteria



Altair can be extended without requiring changes to its central execution engine for every new integration.



\---



\## Phase 18: Packaging, Installation, and Artifact Distribution



\*\*Objective:\*\* Establish a proper output and distribution system for built projects.



\### Implementation



Implement:



\- Artifact collection.

\- Executable packaging.

\- Library packaging.

\- Metadata generation.

\- Package layouts.

\- Installation destinations.

\- File manifests.

\- Package integrity.

\- Package versioning.

\- Archive generation.

\- Installation.

\- Uninstallation.

\- Package inspection.



Design packaging adapters for different ecosystems and platforms.



Separate building from packaging. A successful build must not automatically imply a valid distributable package.



\### Tests



\- Executable packaging.

\- Library packaging.

\- Missing artifacts.

\- Invalid package metadata.

\- File layout verification.

\- Archive integrity.

\- Duplicate files.

\- Installation.

\- Uninstallation.

\- Permission failures.

\- Package reproducibility.

\- Corrupted package rejection.



\### Completion criteria



Altair can create, inspect, and install well-defined software artifacts.



\---



\# 7. Phase V: Platform, Security, and Agent Infrastructure



\## Phase 19: Cross-Platform Integration and Platform Abstraction



\*\*Objective:\*\* Ensure that Altair's core architecture does not accidentally depend on one operating system.



\### Implementation



Establish platform-aware abstractions for:



\- Filesystem behavior.

\- Path semantics.

\- Process execution.

\- Environment handling.

\- Executable discovery.

\- File permissions.

\- Process termination.

\- Temporary directories.

\- File locking.

\- Dynamic libraries.

\- Toolchain discovery.



Prioritize the platforms actually supported by the project and its Nirqoba foundations.



Keep platform-specific implementations behind explicit boundaries.



Do not claim cross-platform support merely because the source code contains no obvious platform-specific strings.



\### Tests



\- Platform-specific path behavior.

\- Process execution.

\- Environment behavior.

\- Executable discovery.

\- Filesystem permissions.

\- Temporary-file behavior.

\- File locking.

\- Toolchain discovery.

\- Platform-specific integration tests.

\- Cross-platform regression tests.



\### Completion criteria



Altair's supported platforms have verified behavior, with unsupported capabilities clearly documented.



\---



\## Phase 20: Coding-Agent Harness and Intelligent Development Interface



\*\*Objective:\*\* Make Altair a first-class development infrastructure tool for coding agents, not merely a CLI that agents can happen to execute.



This is a major product feature.



Coding agents should be able to inspect projects, understand build dependencies, discover available tools, execute controlled operations, diagnose failures, and retrieve useful context without repeatedly guessing how a project works.



Altair should provide structured, machine-readable interfaces that reduce unnecessary repository exploration and prevent agents from making uninformed changes.



\### 20.1 Machine-readable command interface



Implement structured output modes for important operations.



Examples:



```bash

altair --json build

altair --json check

altair --json test

altair --json tree

altair --json explain

```



Define stable output schemas containing:



\- Operation status.

\- Project identity.

\- Target identity.

\- Task identity.

\- Execution results.

\- Diagnostics.

\- Failure reasons.

\- Artifact locations.

\- Relevant dependency information.

\- Suggested next actions where appropriate.



Do not make agents parse terminal colors or human-oriented text to understand build results.



\### 20.2 Project intelligence



Provide commands for structured project inspection.



Potential command surface:



```bash

altair inspect

altair inspect project

altair inspect targets

altair inspect dependencies

altair inspect toolchains

altair inspect capabilities

```



The system should expose:



\- Project structure.

\- Available targets.

\- Source directories.

\- Dependency relationships.

\- Toolchain availability.

\- Build profiles.

\- Build configuration.

\- Supported commands.

\- Relevant project constraints.



\### 20.3 Build-plan inspection



Agents must be able to inspect what Altair intends to do before executing it.



Implement:



```bash

altair plan

altair plan --target app

altair plan --json

altair explain task

```



Provide:



\- Planned tasks.

\- Dependency ordering.

\- Expected outputs.

\- Required toolchains.

\- Relevant inputs.

\- Estimated resource requirements where measurable.

\- Tasks that can execute independently.

\- Reasons for task invalidation.

\- Blocked tasks and their causes.



\### 20.4 Safe execution and approval boundaries



Implement agent-friendly execution controls:



\- Dry-run support.

\- Explicit destructive-operation reporting.

\- Clear execution scope.

\- Configurable operation policies.

\- Structured failure reporting.

\- Permission-aware task execution.

\- Controlled environment exposure.

\- Explicit dependency-source information.

\- Cancellation support.



An agent must not accidentally clean unrelated directories, modify external projects, or execute arbitrary destructive operations without appropriate policy authorization.



\### 20.5 Context generation



Introduce a context-generation interface:



```bash

altair context

altair context --target app

altair context --json

```



Generate concise, relevant project context containing:



\- Project metadata.

\- Build instructions.

\- Available targets.

\- Relevant dependencies.

\- Toolchain requirements.

\- Build profiles.

\- Test commands.

\- Known build constraints.

\- Current configuration.

\- Relevant diagnostics.



Context generation should be scoped. An agent working on one target should not need to ingest the entire project unnecessarily.



\### 20.6 Agent troubleshooting



Implement structured troubleshooting support.



Potential command surface:



```bash

altair diagnose

altair diagnose build

altair diagnose toolchain

altair diagnose dependency

```



The output should identify actual failure causes and distinguish:



\- Missing Nirqoba capabilities.

\- Missing external toolchains.

\- Invalid project configuration.

\- Dependency resolution failures.

\- Compilation failures.

\- Linking failures.

\- Execution failures.

\- Cache problems.

\- Platform limitations.



\### 20.7 Agent integration architecture



Establish a documented interface that external coding agents can integrate with.



Potential integration mechanisms:



\- Stable JSON CLI interface.

\- Machine-readable diagnostics.

\- Project context generation.

\- Build-plan inspection.

\- Controlled execution.

\- Structured task results.

\- Versioned output schemas.



Do not tie the core functionality to one AI provider, coding agent, or proprietary protocol.



\### Tests



\- JSON schema validation.

\- Stable machine-readable output.

\- Invalid JSON-mode arguments.

\- Project inspection accuracy.

\- Target inspection accuracy.

\- Build-plan correctness.

\- Context-generation relevance.

\- Context scope filtering.

\- Dry-run correctness.

\- Destructive-operation reporting.

\- Execution policy enforcement.

\- Agent troubleshooting accuracy.

\- Schema compatibility.

\- Malformed agent requests.

\- End-to-end agent workflow tests.



Create simulated coding-agent workflows that use only documented Altair interfaces. Verify that an agent can inspect a project, understand its build plan, execute an allowed operation, and interpret a failure without relying on undocumented behavior.



\### Completion criteria



A coding agent can interact with Altair through structured interfaces, understand project requirements, inspect build operations, and troubleshoot failures safely and efficiently.



\---



\## Phase 21: Security Architecture and Supply-Chain Protection



\*\*Objective:\*\* Establish a comprehensive security model across the entire build lifecycle.



Security must be part of the architecture, not a final collection of patches.



\### 21.1 Threat modeling



Document threats involving:



\- Malicious dependencies.

\- Compromised package sources.

\- Malicious build scripts.

\- Untrusted plugins.

\- Process argument injection.

\- Environment-variable manipulation.

\- Path traversal.

\- Symlink attacks.

\- Cache poisoning.

\- Artifact tampering.

\- Concurrent filesystem races.

\- Malicious archive contents.

\- Resource exhaustion.

\- Unexpected network access.

\- Untrusted generated files.



Define trust boundaries and attacker capabilities.



\### 21.2 Dependency security



Implement:



\- Package integrity verification.

\- Source identity verification.

\- Configurable dependency-source policies.

\- Lockfile integrity.

\- Dependency metadata validation.

\- Secure download handling when networking is introduced.

\- Clear reporting of unverified dependencies.



\### 21.3 Execution security



Implement:



\- Explicit process execution policies.

\- Environment-variable controls.

\- Working-directory restrictions where configured.

\- Destructive-operation safeguards.

\- Timeout and resource limits.

\- Plugin permission enforcement.

\- Secure temporary-file handling.



Where operating-system sandboxing is available, define an adapter architecture rather than pretending identical isolation exists on every platform.



\### 21.4 Cache and artifact security



Implement:



\- Artifact integrity verification.

\- Cache metadata validation.

\- Safe extraction.

\- Path traversal protection.

\- Atomic writes.

\- Corruption detection.

\- Trust-aware cache policies.



\### Tests



\- Path traversal.

\- Malicious archive entries.

\- Symlink attacks.

\- Invalid package metadata.

\- Cache poisoning attempts.

\- Corrupted artifacts.

\- Process injection attempts.

\- Environment manipulation.

\- Untrusted plugin permissions.

\- Resource exhaustion.

\- Malformed lockfiles.

\- Concurrent filesystem race tests.

\- Regression tests for every confirmed security issue.



\### Completion criteria



Altair has documented security boundaries and automated tests covering its major attack surfaces.



\---



\# 8. Phase VI: Observability and Engineering Quality



\## Phase 22: Performance Instrumentation and Build Observability



\*\*Objective:\*\* Make Altair's performance measurable and its internal behavior inspectable.



\### Implementation



Implement:



\- Build timing.

\- Per-task timing.

\- Scheduler statistics.

\- Cache hit and miss statistics.

\- Cache lookup timing.

\- Dependency resolution timing.

\- Toolchain invocation timing.

\- Memory usage tracking where supported.

\- Worker utilization.

\- Task execution summaries.

\- Structured tracing.

\- Machine-readable performance reports.



Introduce commands such as:



```bash

altair stats

altair profile

altair profile --target app

altair cache stats

```



\### Performance optimization targets



Investigate and optimize:



\- Build graph construction.

\- Dependency analysis.

\- Fingerprint generation.

\- Cache lookup.

\- Filesystem traversal.

\- Manifest parsing.

\- Scheduler overhead.

\- Process startup overhead.

\- Memory allocation.

\- Repeated metadata access.

\- Unnecessary task execution.

\- Excessive serialization.



Do not optimize based on intuition alone.



Use benchmarks to establish baselines and demonstrate improvements.



Every performance optimization must be evaluated against:



1\. Correctness.

2\. Execution time.

3\. Memory consumption.

4\. CPU utilization.

5\. I/O behavior.

6\. Scalability.

7\. Regression risk.



\### Tests



\- Instrumentation accuracy.

\- Timing consistency.

\- Task statistics.

\- Cache statistics.

\- Memory reporting.

\- Profile output.

\- Structured trace validity.

\- Benchmark repeatability.

\- Performance regression detection.



\### Completion criteria



Altair can explain where time and resources are spent and provide evidence for performance improvements.



\---



\# 9. Phase VII: Usability and Ecosystem Readiness



\## Phase 23: CLI Completion, Project Templates, Documentation, and Agent Guidance



\*\*Objective:\*\* Make the system coherent and usable for real developers.



\### Implementation



Complete and standardize the user-facing command experience.



Command families should include:



```bash

altair new

altair init

altair build

altair run

altair check

altair test

altair clean

altair add

altair update

altair tree

altair package

altair inspect

altair plan

altair explain

altair diagnose

altair context

altair stats

altair profile

```



Only advertise commands that actually work.



Implement:



\- Consistent help output.

\- Command examples.

\- Useful error messages.

\- Project templates.

\- Language-specific starter configurations.

\- Workspace templates.

\- Build-profile templates.

\- Configuration reference.

\- CLI reference.

\- Toolchain integration guides.

\- Dependency-management documentation.

\- Security documentation.

\- Agent integration documentation.

\- Troubleshooting documentation.



Establish repository-level agent guidance:



\- `AGENTS.md`

\- `context.md`

\- `TODO.md`



The agent documentation must describe actual project conventions, architecture, supported features, limitations, and verification commands.



Do not let coding agents overwrite architectural documentation or silently modify project conventions.



\### Tests



\- Every advertised CLI command.

\- Help and usage output.

\- Project template generation.

\- Generated project validity.

\- Generated manifest validation.

\- Generated project build tests.

\- Documentation command consistency.

\- Agent instruction accuracy.

\- Fresh-project end-to-end workflows.



\### Completion criteria



A new developer can initialize a project, understand the configuration, build it, test it, and use the documentation without depending on undocumented knowledge.



\---



\## Phase 24: Full-System Integration, Benchmarking, and Release Candidate Qualification



\*\*Objective:\*\* Verify that the independently developed subsystems work together as one coherent build system.



This is not the final stabilization phase. It is the first full-system qualification stage.



\### Implementation



Integrate and verify:



\- CLI.

\- Manifest.

\- Project model.

\- Workspace model.

\- Filesystem.

\- Process execution.

\- Toolchain adapters.

\- Build graph.

\- Scheduler.

\- Incremental analysis.

\- Local cache.

\- Dependencies.

\- Lockfiles.

\- Testing.

\- Diagnostics.

\- Plugins.

\- Packaging.

\- Platform integration.

\- Agent harness.

\- Security policies.

\- Observability.



Create representative real-world test projects.



Include:



1\. Minimal Nirqoba executable.

2\. Nirqoba project with multiple source files.

3\. Multi-target Nirqoba workspace.

4\. Nirqoba project with external dependencies.

5\. C/C++ integration project.

6\. Mixed-language project using supported adapters.

7\. Project with generated source files.

8\. Project with multiple independent build targets.

9\. Project with deliberately broken dependencies.

10\. Project containing invalid and adversarial configurations.



\### Required end-to-end scenarios



\- Initialize a project.

\- Configure a target.

\- Build it.

\- Run it.

\- Test it.

\- Modify a source file.

\- Rebuild incrementally.

\- Verify unaffected targets remain reusable.

\- Change a compiler option.

\- Verify affected tasks rebuild.

\- Resolve dependencies.

\- Generate and use a lockfile.

\- Rebuild from a clean environment.

\- Package an artifact.

\- Inspect a failed build.

\- Inspect a build plan.

\- Execute an agent-driven workflow.

\- Verify security policies reject prohibited operations.



\### Performance qualification



Benchmark against clearly defined workloads.



Measure:



\- Clean build time.

\- Incremental build time.

\- No-op build time.

\- Build graph construction time.

\- Dependency resolution time.

\- Cache lookup time.

\- Cache hit performance.

\- Parallel execution efficiency.

\- Memory consumption.

\- Large-workspace scalability.



Compare with relevant existing build systems only when the workloads, toolchains, hardware, and build configurations are equivalent.



Do not publish misleading benchmark claims.



\### Tests



\- Full integration suite.

\- End-to-end suite.

\- Cross-module contract tests.

\- Reproducibility suite.

\- Security regression suite.

\- Agent workflow suite.

\- Performance benchmark suite.

\- Clean-environment installation tests.

\- Supported-platform qualification.



\### Completion criteria



The major subsystems work together in representative projects, and the system has evidence-backed release-candidate readiness.



\---



\# 10. Phase VIII: Final Stabilization



\## Phase 25: Dedicated Stabilization, Hardening, and Release Readiness



\*\*Objective:\*\* Stop expanding the feature surface and focus entirely on making Altair reliable, secure, predictable, and maintainable.



This phase is explicitly dedicated to stabilization.



No major feature expansion should be introduced merely to make the release look more impressive.



\### 25.1 Correctness audit



Review:



\- Build graph correctness.

\- Dependency ordering.

\- Scheduler behavior.

\- Incremental invalidation.

\- Cache correctness.

\- Dependency resolution.

\- Lockfile integrity.

\- Artifact generation.

\- Error propagation.

\- CLI exit codes.

\- Workspace behavior.

\- Platform-specific behavior.



Investigate every confirmed correctness defect.



\### 25.2 Security audit



Review:



\- Process execution.

\- Filesystem boundaries.

\- Path handling.

\- Archive extraction.

\- Dependency sources.

\- Package integrity.

\- Cache integrity.

\- Plugin permissions.

\- Environment handling.

\- Temporary files.

\- Destructive operations.

\- Untrusted configuration.



Resolve high-impact vulnerabilities before release.



Document any remaining limitations honestly.



\### 25.3 Memory and resource audit



Investigate:



\- Resource leaks.

\- Unreleased process handles.

\- File-handle lifecycle.

\- Temporary-file cleanup.

\- Unbounded output capture.

\- Excessive memory allocation.

\- Scheduler resource exhaustion.

\- Cache storage growth.

\- Large-workspace behavior.



Ensure that cancellation and failure paths clean up their resources correctly.



\### 25.4 Concurrency audit



Review:



\- Scheduler race conditions.

\- Cache concurrency.

\- Filesystem races.

\- Duplicate task execution.

\- Task cancellation.

\- Shared state.

\- Worker lifecycle.

\- Concurrent project operations.



Use stress tests and race-detection tools where available.



\### 25.5 Performance audit



Identify and eliminate measurable bottlenecks.



Investigate:



\- Unnecessary filesystem operations.

\- Redundant fingerprint calculations.

\- Duplicate dependency analysis.

\- Excessive process launches.

\- Unnecessary rebuilds.

\- Scheduler overhead.

\- Memory pressure.

\- Cache inefficiencies.

\- Large graph scaling.



Preserve correctness while optimizing.



\### 25.6 Compatibility audit



Verify:



\- Manifest compatibility.

\- Lockfile compatibility.

\- CLI behavior.

\- Plugin interface compatibility.

\- Agent JSON schema compatibility.

\- Toolchain adapter contracts.

\- Supported operating systems.

\- Project template validity.



\### 25.7 Documentation audit



Verify that all documentation accurately reflects the implementation.



Remove or correct:



\- Unsupported feature claims.

\- Outdated commands.

\- Incorrect configuration examples.

\- Undocumented limitations.

\- Inaccurate platform claims.

\- Stale architecture descriptions.

\- Incorrect agent instructions.



\### 25.8 Release engineering



Establish:



\- Release versioning.

\- Release notes.

\- Installation instructions.

\- Distribution artifacts.

\- Artifact integrity verification.

\- Supported-platform declaration.

\- Known limitations.

\- Upgrade guidance.

\- Reproducible release procedures.



\### 25.9 Final test requirements



Run the complete available test suite:



\- Unit tests.

\- Integration tests.

\- CLI tests.

\- End-to-end tests.

\- Dependency tests.

\- Incremental build tests.

\- Cache tests.

\- Reproducibility tests.

\- Security tests.

\- Concurrency tests.

\- Cross-platform tests.

\- Agent workflow tests.

\- Performance benchmarks.

\- Regression tests.



Run tests from clean environments where practical.



Verify that generated artifacts can actually be used, not merely that the packaging command exits successfully.



\### 25.10 Final release gate



Altair must not be declared stable unless:



\- Critical correctness issues are resolved.

\- No known release-blocking security issues remain.

\- All mandatory tests pass.

\- Supported platform claims are verified.

\- Incremental builds produce correct results.

\- Cache behavior is validated.

\- Dependency resolution is reproducible.

\- Agent interfaces behave according to their documented contracts.

\- Documentation matches implementation.

\- Release artifacts are verified.

\- Known limitations are documented.

\- The repository is clean and the final changes are committed.



If any mandatory condition is not met, report the exact blocker and continue stabilization.



\*\*Completion criteria:\*\* Altair reaches a defensible stable release state based on actual verification, not optimistic claims.



\---



\# 11. Cross-Phase Quality Gates



These gates apply throughout development. They are not optional tasks that can be postponed until Phase 25.



| Quality area | Required standard |

|---|---|

| Correctness | No known unresolved defects that invalidate build results |

| Build graph | Dependency ordering and task identity are verified |

| Incrementality | No incorrect cache reuse or silent missed rebuilds |

| Reproducibility | Equivalent locked inputs produce predictable results |

| Security | Explicit trust boundaries and tested enforcement |

| Memory | Resource lifecycle and failure cleanup are verified |

| Concurrency | Correct behavior under parallel execution |

| Performance | Benchmarks and regression tracking |

| Diagnostics | Structured, actionable, truthful errors |

| Compatibility | Documented interface and format contracts |

| Agent support | Machine-readable, stable, controlled workflows |

| Documentation | No claims beyond implemented capabilities |



\---



\# 12. Benchmarking and Optimization Policy



Altair must pursue exceptional performance, but performance claims must be earned.



\## Optimization hierarchy



Prioritize improvements in this order:



1\. Avoid unnecessary work entirely.

2\. Avoid unnecessary dependency analysis.

3\. Avoid unnecessary filesystem operations.

4\. Avoid unnecessary process launches.

5\. Reuse valid build artifacts.

6\. Reduce redundant computation.

7\. Improve scheduling and concurrency.

8\. Improve memory and allocation efficiency.

9\. Optimize hot paths based on profiling.

10\. Optimize serialization and communication overhead.



\## Benchmark categories



Maintain dedicated benchmarks for:



\- CLI startup.

\- Manifest parsing.

\- Project discovery.

\- Workspace loading.

\- Build graph construction.

\- Fingerprint generation.

\- Cache lookup.

\- Dependency resolution.

\- Scheduler overhead.

\- Process execution.

\- Incremental builds.

\- No-op builds.

\- Large workspaces.



Benchmark results must include enough environmental information to be reproducible.



Do not sacrifice correctness, security, or maintainability for a superficial benchmark improvement.



\---



\# 13. Definition of Done for Every Phase



A phase is complete only when all applicable conditions are satisfied:



\- \[ ] The phase objective is implemented.

\- \[ ] Architecture and interfaces are documented.

\- \[ ] Existing functionality remains compatible or migration is documented.

\- \[ ] Required unit tests exist.

\- \[ ] Required integration tests exist.

\- \[ ] Failure cases are tested.

\- \[ ] Relevant regression tests pass.

\- \[ ] Compiler and static checks pass where available.

\- \[ ] No fake or placeholder production functionality remains.

\- \[ ] Missing Nirqoba capabilities are recorded in `TODO.md`.

\- \[ ] Relevant documentation is updated.

\- \[ ] The final diff is reviewed.

\- \[ ] Changes are committed atomically.

\- \[ ] No `Co-authored-by` or AI co-authorship trailers are present.

\- \[ ] The final phase report includes actual evidence.



A partially implemented phase must be reported as partially implemented.



A blocked feature must remain explicitly blocked.



A passing test suite must never be claimed if it was not actually executed.



\---



\# 14. Required Phase Reporting Format



At the end of every phase, provide a concise but technically meaningful report.



```text

PHASE:

PHASE NAME:



STATUS:

Completed / Partially Completed / Blocked



IMPLEMENTED:

\- ...



ARCHITECTURAL CHANGES:

\- ...



TESTS ADDED:

\- ...



TESTS EXECUTED:

\- ...



TEST RESULTS:

\- ...



PERFORMANCE OBSERVATIONS:

\- ...



SECURITY OBSERVATIONS:

\- ...



NIRQOBA CAPABILITY GAPS:

\- ...



TODO.md UPDATES:

\- ...



COMMITS:

\- ...



KNOWN LIMITATIONS:

\- ...



NEXT PHASE READINESS:

Ready / Blocked



REMAINING WORK:

\- ...

```



Never report a feature as implemented merely because an interface or placeholder exists.



\---



\# 15. Final Engineering Directive



Altair must grow as a coherent engineering platform, not as 25 disconnected collections of features.



Each phase must build on verified foundations. Every subsystem must have clear ownership, explicit contracts, meaningful tests, and documented limitations.



Do not prematurely optimize unmeasured code. Do not prematurely generalize unstable interfaces. Do not build fake integrations to make the roadmap appear complete. Do not silently bypass Nirqoba limitations.



When a subsystem is blocked by a missing Nirqoba capability, preserve its architectural boundary, record the exact prerequisite, and continue developing everything that can genuinely progress independently.



The coding-agent harness is a core product capability, not a decorative afterthought. Altair should make automated development workflows more informed, predictable, inspectable, and safe.



The final product should combine:



\- The reliability expected from serious build infrastructure.

\- The incremental intelligence expected from modern build engines.

\- The ecosystem interoperability expected from mature package managers.

\- The extensibility expected from a long-lived developer platform.

\- The security expected from infrastructure that executes untrusted project code.

\- The machine-readable interfaces expected by modern coding agents.



\*\*The standard is not whether Altair can build a demonstration project. The standard is whether developers can trust it to build, test, manage, explain, and reproduce real software projects at scale.\*\*



\*\*Build deliberately. Measure relentlessly. Verify everything. Never fake progress.\*\*

