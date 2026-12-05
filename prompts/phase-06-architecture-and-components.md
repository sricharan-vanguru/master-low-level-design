# Phase 6 — Architecture, APIs, and Component Boundaries

Read relevant curriculum entries and approved prior content.
Present a bounded batch plan and wait for approval.

## Scope
Cover:
- Layered architecture.
- Modular monolith.
- Hexagonal / ports-and-adapters architecture.
- Clean architecture concepts.
- MVC/MVP/MVVM in appropriate application contexts.
- Event-driven components.
- Plugin architecture.
- Practical DDD building blocks.
- Repository and Unit of Work.
- Domain objects versus DTOs and persistence records.
- API contracts and validation placement.
- Dependency injection and composition roots.
- Transaction and persistence boundaries.
- Architecture-selection trade-offs.

Use one bounded running application to compare selected approaches.
Do not rebuild it in every architecture without educational justification.

Show:
- Module boundaries.
- Dependency direction.
- Data flow and control flow.
- Ownership of transactions.
- Testing seams.
- Failure paths.
- How requirements justify additional layers or abstractions.

Explain why distributed microservices are not the default solution
to an LLD problem.

## Acceptance
- Architectural choices are linked to concrete requirements.
- Domain logic does not depend unnecessarily on infrastructure.
- Diagrams distinguish dependencies from runtime interactions.
- Examples demonstrate useful boundaries without excessive boilerplate.
- Alternatives and limitations are explained.

Update progress and stop.