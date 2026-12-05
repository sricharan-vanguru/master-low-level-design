# Phase 7 — Advanced Design, Testing, and Evolution

Read only the relevant curriculum entries and prerequisite pages.
Propose small batches. Wait for approval.

Use stronger technical review for subtle ownership, concurrency,
exception-safety, and generic-programming material when available.
Do not claim model switching unless it occurred.

## Scope
Complete the approved advanced-design and testing/evolution sections:

- Ownership graphs and lifetime.
- Exception guarantees and failure atomicity.
- Strong types and API contracts.
- State machines and invalid-state prevention.
- Thread safety, synchronization, deadlocks, lock ordering.
- Async execution, cancellation, shutdown, backpressure.
- Idempotency, retries, and duplicate handling.
- Caching and invalidation.
- Allocation, locality, profiling, data-oriented trade-offs.
- Templates, concepts, policies, type erasure.
- PImpl, ABI, compatibility, versioning.
- Observability and security-sensitive boundaries.
- Unit, integration, contract, property, and concurrency testing
  at an appropriate educational depth.
- Test doubles and dependency seams.
- Refactoring and incremental design evolution.
- Anti-patterns and design debt.

## Safety and honesty
- State concurrency assumptions explicitly.
- Do not present data races or unsafe lifetimes as correct code.
- Use sanitizers or other checks when available.
- Explain that passing tests does not prove concurrency correctness.
- Do not fabricate performance measurements.
- Label unavailable checks and unverified claims.

## Teaching approach
Begin with an accessible explanation.
Put advanced details after the motivating example.
Link prerequisites instead of repeating entire earlier articles.
Use concrete failure scenarios and requirement changes.

## Acceptance
- Advanced material remains understandable with prerequisites.
- Code has recorded compile/test/review status.
- Failure and lifecycle behavior are addressed.
- Testing topics connect back to requirements and invariants.
- Known limitations are documented.

Update progress and stop after each approved batch.