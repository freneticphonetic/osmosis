# Engineering contracts

These rules translate the manifesto into engineering practice, not restrictions on the size of a change.

- Keep user/kernel and subsystem contracts explicit, documented and testable. Errors and recovery paths must be observable.
- Select implementations by requirements, reliability, dependency cost and maintainability. Original implementation, reuse, adaptation and replacement are all permitted.
- Define allocation ownership, lifetime, teardown, synchronization and privilege boundaries. Validate untrusted input and arithmetic before accessing memory.
- Establish the boot state and init ordering; require a known verification outcome rather than interpreting a hang as success.
- Keep drivers, architecture details and userspace interfaces decoupled where useful, without adding abstraction merely for symmetry.
- Use reproducible builds, pin external source inputs, preserve licenses and record provenance. Test imported functionality as part of the running system, not just as compile-only scaffolding.
- Measure regressions and failure modes; use complete, coherent releases with an integration baseline, not forced micro-steps.
- Report implemented features and verification limits accurately. User agency is the objective; a historical compromise is not an immutable requirement.
