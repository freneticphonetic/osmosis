# OS/mosis contributor guidance

## Purpose and scope

Maintain an independent, coherent operating system where user agency, correctness and clarity take precedence. Consult `manifesto.md`, `docs/ROADMAP.md`, `docs/SUBSYSTEM_AUDIT.md`, and `docs/PLATFORM.md`. Those documents describe objectives and evidence, not permission boundaries that freeze the design. Explicit authorized project-owner direction supersedes obsolete repository assumptions.

## Engineering authority

- Undertake substantial architectural changes and integrated implementations when justified and verifiable. Do not artificially fragment work into tiny updates.
- Retain, revise, replace or remove existing code on its merits. Remove obsolete duplicates from the working tree; Git preserves history. Do not rewrite published history without explicit authorization.
- Directly incorporate, adapt or functionally reimplement compatible open-source components; whole-framework adoption is permitted. Evaluate actual dependency closure, integration cost and maintainability, not just availability. Preserve all applicable copyright and license notices; pin upstream revisions and record modifications and tests in `THIRD_PARTY_NOTICES.md` or its linked records.
- FreeBSD is a principal research and reuse candidate, not an exclusive source. Do not claim derived lineage before actual incorporation. The separate FreeBSD-derived OS is not this repository's implementation target.
- x86-64 is the primary next platform. Keep the current i386 boot path as a regression baseline until a tested replacement is available; do not entrench i386 interfaces. Use architecture-appropriate types and isolate hardware assumptions.
- Define ABI, memory ownership, concurrency, failure and recovery behavior explicitly. Do not preserve an inadequate implementation for sentimental reasons.

## Verification and documentation

- Establish the baseline and scope before changing code. Test integration and failure cases, not just compilation. Use `make check`, `make`, and `make qemu` as applicable, and distinguish their results.
- Do not silently install packages, execute unreviewed downloaded scripts, or hide failed tests. Provide reproducible setup information. Report missing tools and unverified capabilities explicitly.
- Keep build products outside tracked source, including generated boot previews. Update docs when behavior changes; make present-versus-planned status clear.
- Preserve project license and upstream notices; no unsupported compatibility, platform or lineage claims.
- Do not commit credentials, generated secrets, or unrelated files. Keep remotes and release actions within authorized scope.

## Current baseline

Native x86-64 and the i386 regression target coexist. Native builds include independently mapped ELF64 tasks, timer round-robin scheduling, read-only archive descriptors, a page-backed heap, spawn/wait and an interactive serial shell. Four pinned libkern imports support the implementation. This is not a daily-driver workstation. Consult `docs/NATIVE64.md` and the verification record. The Pages workflow runs native and WASM guest verification before deployment. Continue explicit local verification and capture status and output. Do not equate code compilation or a successful serial message alone with boot success.
