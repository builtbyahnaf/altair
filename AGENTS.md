\# Altair — Agent Engineering Instructions



\## 1. Project Identity



Altair is a unified build system and development infrastructure platform.



\- Product name: Altair

\- CLI executable: `altair`

\- Primary implementation language: Nirqoba

\- Project manifest: `altair.toml`

\- Primary ecosystem: Nirqoba

\- Broader scope: Multi-language build orchestration and package management.



Altair is an independent product and a first-class member of the Nirqoba ecosystem.



\## 2. Fundamental Implementation Rule



\*\*Altair MUST be implemented in Nirqoba.\*\*



Do not silently switch the primary implementation to C++, Rust, Python, Java, or another language.



This requirement applies to:



\- Core build engine.

\- CLI implementation.

\- Workspace management.

\- Dependency resolution.

\- Build graph management.

\- Configuration processing.

\- Caching infrastructure.

\- Package management.

\- Internal orchestration systems.

\- Other core application logic.



Native operating-system integrations and external toolchain invocations are permitted when technically necessary.



For example, invoking a native linker or using an operating-system API does not mean Altair's implementation has to be written in that toolchain's language.



If Nirqoba lacks a required capability:



1\. Investigate existing native Nirqoba functionality first.

2\. Identify the actual missing language, standard-library, compiler, or runtime capability.

3\. Implement the necessary Nirqoba foundation or establish an explicit prerequisite phase.

4\. Verify the capability independently.

5\. Integrate it into Altair.

6\. Document unavoidable platform-specific integrations.



Never hide missing Nirqoba functionality behind an undocumented external workaround.


## Missing Nirqoba Capability Protocol

A fundamental development rule for Altair is that **missing Nirqoba capabilities must be identified, reported, and addressed honestly rather than bypassed through alternative implementation languages or undocumented workarounds.**

If any feature, language construct, standard-library API, compiler capability, runtime facility, or platform integration necessary for an Altair component is found to be missing or insufficient in Nirqoba, the following procedure is mandatory.

### 1. Identify and Report the Missing Capability

Immediately investigate and establish whether the required capability genuinely exists in Nirqoba.

Do not assume that an API or feature exists merely because it is documented, partially implemented, or available through the underlying C++ compiler infrastructure.

If the capability is missing, incomplete, unreliable, or insufficient for the intended use, report it explicitly.

The report must contain:

- **Capability name:** The exact missing functionality.
- **Purpose:** Why Altair requires it.
- **Technical requirements:** Detailed functional and technical specifications describing what Nirqoba must provide.
- **Expected API:** Proposed interfaces, signatures, inputs, outputs, types, and error-handling behavior where applicable.
- **Required semantics:** Ownership, lifetime, concurrency, determinism, platform behavior, and other relevant guarantees.
- **Integration requirements:** How Altair will consume the capability.
- **Validation requirements:** Tests and acceptance criteria necessary to establish that the capability is complete.
- **Dependencies:** Any underlying language, compiler, runtime, or standard-library prerequisites.

Requirements must be precise enough for the Nirqoba development process to implement the capability without having to rediscover the original technical problem.

Do not exaggerate requirements or request unnecessary functionality. Specify the smallest complete foundation that genuinely satisfies the intended architectural need.

### 2. Record It in TODO.md

Every confirmed missing Nirqoba capability that blocks an Altair feature MUST be documented in the repository's root `TODO.md`.

Each entry must include:

- Feature or capability name.
- Reason it is required.
- Detailed Nirqoba implementation requirements.
- Affected Altair subsystem.
- Dependencies and prerequisites.
- Expected acceptance criteria.
- Current status.

Use an explicit status such as:

`BLOCKED: Awaiting Nirqoba implementation`

Do not mark an item completed, remove it, or silently work around it until the required Nirqoba capability has actually been implemented and verified.

Keep the TODO entry synchronized with the actual development state.

### 3. Continue Independent Altair Development

A missing Nirqoba capability must NOT unnecessarily halt the entire Altair project.

Continue working on other subsystems that can be developed independently.

For a subsystem that partially depends on the missing capability, you may:

- Develop its independent internal components.
- Define interfaces and integration contracts.
- Implement unrelated functionality.
- Prepare tests and fixtures.
- Establish data structures and architectural boundaries.
- Develop detached components that can later be connected to the missing functionality.

However, any temporary separation must preserve the intended final architecture.

Do not introduce a permanent alternative implementation language, duplicate infrastructure, or an unnecessary compatibility layer simply to avoid waiting for Nirqoba.

### 4. Keep Blocked Components Detached

If an Altair component cannot be completed without a missing Nirqoba capability, isolate the dependency behind a clearly defined interface.

The surrounding Altair architecture may be developed, but the blocked functionality must remain explicitly unimplemented or detached.

Temporary interfaces, mocks, and test doubles are permitted strictly for development and testing.

They must:

- Be clearly identified as temporary.
- Never pretend to provide production functionality.
- Never silently replace the required Nirqoba capability.
- Preserve the final integration contract.
- Be removable or replaceable without architectural disruption.

Do not connect an incomplete implementation to the production build pipeline.

### 5. Resume Integration Only After Verification

When the required Nirqoba capability becomes available:

1. Inspect its actual implementation.
2. Verify that it satisfies every recorded requirement.
3. Check its documented semantics and platform behavior.
4. Add or update integration tests.
5. Connect the previously detached Altair components.
6. Remove temporary mocks, placeholders, and obsolete interfaces.
7. Run relevant regression and integration tests.
8. Update `TODO.md` to reflect the verified completion.
9. Update relevant Altair documentation.

A capability must not be considered complete merely because its API has been declared or an initial implementation compiles.

Its actual behavior must be verified against the original acceptance criteria.

### 6. No Silent Workarounds or False Completion

The following practices are strictly prohibited:

- Silently implementing missing core functionality in C++, Rust, Python, or another language.
- Pretending a missing Nirqoba API exists.
- Using undocumented compiler internals as a substitute for a missing public capability without explicit architectural justification.
- Marking blocked features as implemented.
- Hiding incomplete functionality behind successful command output.
- Replacing required functionality with mocks in production.
- Ignoring a missing capability because implementing it would require additional Nirqoba development.

Native operating-system integrations and external toolchain invocations remain permitted when they are legitimate parts of Altair's architecture. This protocol does not prohibit interoperability; it prohibits using interoperability to conceal missing Nirqoba foundations that should belong to Nirqoba.

### 7. Mandatory Reporting

Whenever a missing capability is discovered, explicitly report:

1. What is missing.
2. Why it matters.
3. Exactly what Nirqoba needs to implement.
4. Which Altair components are blocked.
5. Which Altair components can continue independently.
6. What has been recorded in `TODO.md`.

Never leave the user guessing whether a feature is implemented, blocked, partially implemented, or awaiting Nirqoba development.

**Governing principle: Build everything Altair can build with the capabilities Nirqoba genuinely provides today. When Nirqoba needs to grow, specify exactly what it must gain, record the dependency, continue independent work, and integrate the missing functionality only after its implementation has been verified.**

\## 3. Architectural Principles



All implementation decisions must respect the following principles.



\### 3.1 Separation of Concerns



Maintain clear boundaries between:



\- CLI and command dispatch.

\- Project and workspace management.

\- Manifest parsing and validation.

\- Dependency resolution.

\- Build graph construction.

\- Build scheduling.

\- Compiler and toolchain integration.

\- Artifact management.

\- Caching.

\- Diagnostics and reporting.

\- Platform integration.



Avoid monolithic implementations and unnecessary coupling.



\### 3.2 Language and Toolchain Independence



Altair's internal implementation is Nirqoba.



Its build capabilities must not be unnecessarily coupled to Nirqoba-specific assumptions.



Design dedicated interfaces for language and toolchain integrations.



Nirqoba should receive first-class integration without preventing projects from using external compilers, libraries, and other programming languages.



\### 3.3 Correctness and Reproducibility



Build correctness is mandatory.



\- Avoid stale or incorrectly reused artifacts.

\- Track relevant build inputs.

\- Handle dependency changes correctly.

\- Validate toolchain configurations.

\- Preserve deterministic dependency resolution.

\- Avoid relying on machine-specific implicit configuration.

\- Make build failures understandable and actionable.



Never sacrifice correctness for an apparently faster build.



\### 3.4 Performance



Performance must be considered from the architectural foundation.



Prioritize:



\- Efficient dependency graph algorithms.

\- Minimal unnecessary filesystem operations.

\- Incremental build decisions.

\- Parallel task scheduling.

\- Efficient process management.

\- Memory-conscious data structures.

\- Low-overhead diagnostics.

\- Correct artifact caching.



Do not introduce complexity or unsafe optimizations without evidence.



Benchmark significant performance-sensitive changes where practical.



\### 3.5 Security



Treat build inputs and external components as potentially untrusted.



Pay particular attention to:



\- Dependency integrity.

\- Path traversal.

\- Malicious or malformed manifests.

\- Build-script execution.

\- Environment-variable handling.

\- Process invocation.

\- Temporary-file security.

\- Archive extraction.

\- Cache poisoning.

\- Registry communication.

\- Resource exhaustion.



Avoid shell-string construction when safer argument-based process invocation is available.



Do not claim security guarantees without corresponding implementation and tests.



\## 4. Nirqoba Development Rules



\- Use the `.nrqba` source extension.

\- Follow the current Nirqoba language specification and compiler behavior.

\- Prefer existing Nirqoba standard-library capabilities where appropriate.

\- Do not invent unsupported syntax or APIs.

\- Verify compiler and standard-library compatibility before relying on a feature.

\- Prefer explicit ownership and predictable resource lifetimes.

\- Use error handling consistently.

\- Avoid unnecessary unsafe operations.

\- Keep platform-specific functionality behind clearly defined interfaces.



When a required capability is absent, establish and implement the prerequisite rather than pretending it exists.



\## 5. Repository Structure



Keep the repository organized around clear responsibilities.



An illustrative structure:



```text

Altair/

├── README.md

├── LICENSE

├── AGENTS.md

├── context.md

├── altair.toml

├── docs/

│   ├── architecture/

│   ├── specifications/

│   ├── development/

│   └── security/

├── src/

│   ├── cli/

│   ├── core/

│   ├── manifest/

│   ├── workspace/

│   ├── dependency/

│   ├── build/

│   ├── toolchain/

│   ├── cache/

│   ├── package/

│   └── platform/

├── tests/

│   ├── unit/

│   ├── integration/

│   └── fixtures/

├── examples/

└── scripts/

```



This is a proposed organizational model, not permission to create empty directories or unnecessary abstractions. Adapt it to the actual implementation.



\## 6. Engineering Workflow



Every meaningful change must follow a disciplined development process.



1\. Inspect the existing implementation and relevant documentation.

2\. Understand the current architecture and dependencies.

3\. Identify the exact problem or requirement.

4\. Form an implementation plan.

5\. Implement the smallest coherent architectural change.

6\. Add or update appropriate tests.

7\. Run relevant tests and validation.

8\. Inspect the final diff.

9\. Update documentation when behavior or architecture changes.

10\. Commit the completed work atomically.



Never assume that an implementation is correct merely because it compiles.



\## 7. Git and Commit Rules



\- Use atomic commits.

\- Make each commit represent one coherent change.

\- Follow conventional GitHub commit practices.

\- Use meaningful commit messages.

\- Do not combine unrelated changes into one commit.

\- Do not include `Co-authored-by` trailers.

\- Do not attribute commits to AI agents.

\- Never rewrite or discard user-authored work without explicit authorization.

\- Never force-push unless explicitly authorized.



Keep the repository in a clean, understandable state.



\## 8. Testing Requirements



Tests must validate actual behavior.



Prioritize:



\- Unit tests for independent components.

\- Integration tests for subsystem interactions.

\- End-to-end tests for user-facing workflows.

\- Regression tests for previously discovered defects.

\- Malformed-input tests.

\- Failure-path tests.

\- Platform-specific tests where applicable.

\- Performance tests for critical build paths.



Do not remove failing tests simply to obtain a green test suite.



Do not weaken assertions to conceal defects.



Clearly distinguish verified functionality from untested assumptions.



\## 9. Documentation Rules



Documentation is part of the implementation.



\- Keep README claims aligned with actual capabilities.

\- Separate implemented features from planned features.

\- Document architectural decisions and their reasoning.

\- Record important limitations.

\- Document public APIs and configuration formats.

\- Keep examples executable and accurate.

\- Never invent test results, benchmarks, or compatibility claims.



Do not overwrite substantial existing documentation without inspecting its purpose and preserving relevant information.



\## 10. Architectural Change Management



Before introducing a major subsystem:



1\. Identify its responsibilities.

2\. Define its public interfaces.

3\. Establish ownership boundaries.

4\. Identify dependencies.

5\. Consider failure modes.

6\. Consider platform differences.

7\. Evaluate performance implications.

8\. Define verification requirements.



Avoid speculative abstractions that have no current or reasonably established architectural purpose.



\## 11. Prohibited Practices



Do not:



\- Implement the core product in another language.

\- Claim incomplete functionality is production-ready.

\- Introduce fake implementations or placeholder success responses.

\- Silently swallow errors.

\- Ignore resource cleanup.

\- Hardcode platform assumptions into portable subsystems.

\- Introduce dependencies without justification.

\- Duplicate existing functionality unnecessarily.

\- Add unverified compiler or runtime APIs.

\- Make broad unrelated refactors during focused tasks.

\- Bypass tests or suppress meaningful diagnostics.

\- Modify user-owned files outside the task's scope.



\## 12. Definition of Done



A task is complete only when:



\- The requested behavior is implemented.

\- The implementation follows Altair's architectural principles.

\- Required tests pass.

\- Relevant regression coverage exists.

\- Errors and edge cases are handled.

\- Documentation is updated where necessary.

\- No unrelated changes are introduced.

\- The final diff has been inspected.

\- Any remaining limitations are explicitly reported.



\*\*Build Altair as a dependable infrastructure platform, not a collection of commands that happen to compile projects.\*\*

