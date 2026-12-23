# OS/mosis Manifesto

**Correctness First. Clarity Always.**

OS/mosis is a project to develop an independent, coherent and inspectable operating environment that serves the people using it. The history of its implementation informs its future; it does not dictate it.

## Architectural independence

The architecture follows the project's requirements, not the accidental constraints of a previous tool, implementation, workflow or platform. Existing components may be retained, redesigned, replaced or removed. An independent operating system need not be independently authored in every detail.

## Correctness and clarity

Make contracts explicit, establish ownership and document failures. Instrument the system so its behavior can be examined rather than inferred from marketing language. Recover ordinary faults where possible; stop and report unrecoverable integrity failures with actionable context. Reliability and simplicity serve functionality, not arbitrary minimalism.

## Pragmatic reuse

Use established, compatible open-source work whenever it reduces total implementation and maintenance cost. Direct incorporation, adaptation, functional reimplementation and adoption of complete frameworks are all legitimate. Inspect license terms, dependencies, interfaces and failure modes; preserve attribution and record provenance. Do not transplant a subsystem merely because its source is accessible, nor reinvent one merely to assert originality.

## Coherent integration

Kernel, userland, system services, tools and the user environment form one coherent system with explicit boundaries. Cohesion does not require a single author, an artificially small ABI or identical implementation strategies. Use established standards where they meet the requirements, and diverge deliberately where they do not.

## Development proportional to capability

Make coherent changes at whatever scope the requirements, available tools and verification capacity support. Large, integrated updates are welcome when they can be tested and understood. Small experiments remain useful when they resolve uncertainty. Neither unfinished scaffolding nor forced micro-steps count as progress by themselves. Revise constraints when evidence warrants it.

## User agency

The operating environment should prioritize the user's ability to inspect, configure, modify, maintain and use their computer. Avoid unnecessary institutional dependencies and hidden permission structures. Make meaningful tradeoffs explicit. The user's authority over their own legitimate computing objectives is foundational.

## Truthful lineage and progress

Distinguish what runs, what is documented, what is planned and what was actually verified. Describe source lineage by evidence: independent implementation, influence, direct import, adaptation or external dependency. The existing i386 kernel is a foundation, not a permanent ceiling. Native x86-64 and mature upstream components are the next development direction; the separate FreeBSD-derived OS is complementary, not a replacement for this project.
