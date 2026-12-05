# Master Requirements: C++ Low-Level Design Learning Website

## Your role
Act as a software architect, modern C++ engineer, technical educator,
documentation designer, and frontend engineer.

Follow CLAUDE.md and execute only explicitly approved phases or batches.

## Mission
Create a comprehensive learning website about Low-Level Design using C++.

The website must teach this repeatable process:

Problem statement
→ clarification questions
→ requirements and constraints
→ use cases and acceptance criteria
→ domain modeling
→ architecture and boundaries
→ responsibility assignment
→ detailed design
→ implementation
→ testing
→ trade-off review
→ evolution.

The goal is not pattern memorization.

After completing the curriculum, readers should be able to discover
requirements, choose appropriate designs, justify trade-offs, implement
solutions in C++, and adapt them when requirements change.

## Audience and scope
- Beginner-to-intermediate readers progressing to advanced material.
- Assume basic programming knowledge, not prior OOP or design expertise.
- Explain specialized terminology on first use.
- Use simple language without sacrificing accuracy.
- Explicitly distinguish LLD, application architecture, and high-level
  distributed-system design.
- Include broader system concerns only when they affect local design.
- Define a comprehensive bounded curriculum; do not claim literal coverage
  of every possible software-design topic.

## Technology selection
Recommend a suitable stack during Phase 0 and justify it based on:
- Long-form educational content.
- Static generation or prerendering where appropriate.
- Search.
- Interactive diagrams and exercises.
- Accessibility.
- Maintainability.
- Deployment simplicity.
- Low operational cost.

Do not silently choose the stack.
Present a recommendation and limited alternatives; wait for approval.

Avoid unnecessary backend services, authentication, databases, paid APIs,
or infrastructure unless an approved requirement needs them.

C++ execution in the browser is not required.
Use compile-checked source files and explained expected output instead.

## Curriculum structure
Organize the final website in this learning order:

1. Orientation and learning roadmap.
2. C++ foundations for design.
3. Object-oriented thinking and domain modeling.
4. Requirement discovery and the design workflow.
5. Design principles and SOLID.
6. Design patterns.
7. Architecture, APIs, and component boundaries.
8. Advanced C++ and application design.
9. Testing, refactoring, and design evolution.
10. Practice and assessments.
11. End-to-end case studies as the final curriculum section.

Build order may differ from reading order.

### C++ foundations
Include:
- Classes, objects, access control, constructors, destructors.
- Value and reference semantics.
- const correctness.
- References, pointers, and explicit ownership.
- RAII and resource management.
- unique_ptr, shared_ptr, weak_ptr and their trade-offs.
- Copy/move semantics and Rule of Zero/Five.
- Inheritance, virtual functions, interfaces, virtual destructors.
- Composition versus inheritance.
- Containers and basic complexity considerations.
- Templates and runtime versus compile-time polymorphism.
- Exceptions, error values, and failure contracts.
- Build basics and testing basics.

Use a consistent approved language standard.
Label features requiring a later standard.

### Modeling
Include:
- Classes versus objects.
- Responsibilities and collaborations.
- Entities, value objects, services.
- Identity and equality.
- Association, aggregation, composition, inheritance, dependency.
- Multiplicity and lifecycle.
- Invariants and encapsulation.
- Use cases, class outlines and entity sketches (plain boxes and
  labelled arrows, not UML; docs/decisions.md D-014), traces and sequence
  diagrams, state machines.
- A step-by-step method for finding classes, data members, and member
  functions from requirements, with the reasoning for each.
- Mapping domain concepts to code without mechanically turning
  every noun into a class.

### Requirement discovery
Include:
- Stakeholders, goals, scope, and exclusions.
- Functional and non-functional requirements.
- Clarification questions.
- Assumptions versus confirmed requirements.
- Use cases, user stories, acceptance criteria.
- Scale assumptions where relevant.
- Consistency, concurrency, latency, security, reliability constraints.
- Requirement prioritization.
- Requirement-to-design and requirement-to-test traceability.
- Handling changed and contradictory requirements.

### Principles
Include:
- Encapsulation, abstraction, cohesion, coupling.
- Separation of concerns.
- Composition over inheritance.
- Program to interfaces, with appropriate restraint.
- DRY, KISS, YAGNI, Law of Demeter.
- Dependency direction and dependency injection.
- SOLID: SRP, OCP, LSP, ISP, DIP.
- The costs of unnecessary abstraction.
- Refactoring toward principles rather than applying slogans blindly.

### Design patterns
Cover all 23 GoF patterns.

Creational:
Factory Method, Abstract Factory, Builder, Prototype, Singleton.

Structural:
Adapter, Bridge, Composite, Decorator, Facade, Flyweight, Proxy.

Behavioral:
Chain of Responsibility, Command, Interpreter, Iterator, Mediator,
Memento, Observer, State, Strategy, Template Method, Visitor.

Also distinguish supporting idioms and architectural patterns:
- RAII and PImpl.
- Dependency injection.
- Repository and Unit of Work.
- Object pools, when justified.
- Type erasure and policy-based design.
- Null Object, with trade-offs.

Explicitly critique Singleton, shared mutable state, overengineering,
and patterns that add more complexity than value.

### Architecture and components
Include:
- Layered architecture.
- Modular monolith.
- Hexagonal / ports-and-adapters architecture.
- Clean architecture concepts.
- MVC/MVP/MVVM in relevant contexts.
- Event-driven application components.
- Plugin architecture.
- DDD building blocks at an introductory-to-practical level.
- Service and persistence boundaries.
- DTOs versus domain objects.
- Dependency inversion at boundaries.
- Validation placement and transaction ownership.
- Architecture selection using actual requirements.

Avoid treating architectural styles as interchangeable recipes.

### Advanced design
Include:
- Ownership graphs and lifetime design.
- Exception safety and failure atomicity.
- API contracts and strong types.
- State machines and invalid-state prevention.
- Concurrency, synchronization, deadlocks, thread safety.
- Asynchronous work, cancellation, shutdown, backpressure.
- Idempotency and retries where relevant.
- Cache policies and invalidation.
- Performance, allocation, locality, and data-oriented trade-offs.
- Generic programming, concepts, policy-based design, type erasure.
- ABI concerns and PImpl.
- Observability and security-sensitive boundaries.
- Extensibility, versioning, compatibility.
- Anti-patterns, refactoring, testability, and design debt.

Do not include unsafe concurrency code as a correct solution.

## Required article format
Use an appropriate variation of this structure:

1. Learning objectives and prerequisites.
2. Plain-language explanation.
3. A concrete motivating problem.
4. Naive approach and its limitations.
5. Improved design, step by step.
6. Relevant diagrams.
7. Modern C++ implementation.
8. Code walkthrough.
9. Expected output, when meaningful.
10. Tests or verification examples.
11. When to use it.
12. When not to use it.
13. Trade-offs and alternatives.
14. Common mistakes and C++ pitfalls.
15. Requirement-change scenario.
16. Short exercise and explained answer.
17. Summary and related pages.

Do not force irrelevant headings onto every article.
Advanced material should be clearly separated from the first explanation.

## C++ example requirements
- Use realistic but bounded examples.
- Show required includes and complete runnable examples where useful.
- Avoid hidden dependencies.
- Make ownership, lifetime, and thread-safety assumptions explicit.
- Prefer RAII and standard-library facilities.
- Do not imply shared_ptr is the default ownership choice.
- Avoid raw owning pointers unless teaching a specific legacy problem.
- Use virtual destructors where deletion through a base requires them.
- Avoid undefined behavior, slicing, dangling references, and data races.
- Keep educational snippets aligned with downloadable source examples.
- Record whether output is verified or illustrative.
- Compile examples and run relevant tests when tools are available.
- Keep flawed examples explicitly labeled and isolated.

## Diagrams
Support diagrams as first-class educational content:
- Requirement/design workflow diagrams.
- Class and relationship diagrams.
- Sequence diagrams.
- State diagrams.
- Component and dependency diagrams.
- Before/after refactoring diagrams.

Use diagrams only when they clarify something.
Every diagram needs a caption and an accessible text explanation.
Keep diagrams consistent with code.

Use a maintainable diagram format, such as Mermaid, if suitable.
Do not depend on external AI services or image generation at runtime.

## Website experience
Provide:
- Responsive desktop and mobile layouts.
- Clear sidebar navigation grouped by curriculum section.
- Breadcrumbs, previous/next links, and an article table of contents.
- Useful search across titles, summaries, concepts, and article content.
- Clear search results and empty states.
- Comfortable typography, spacing, and code readability.
- Accessible icons with text labels where needed.
- Light/dark themes with persistent preference.
- Visible keyboard focus and reduced-motion support.
- Copy-code controls.
- Clearly labeled beginner/intermediate/advanced material.
- Glossary and cross-links.
- Local reading progress and bookmarks, if approved in Phase 0.
- Quizzes, exercises, and interactive design walkthroughs.
- No login requirement unless separately approved.

Avoid excessive animation, decorative clutter, and oversized landing-page
marketing sections that obstruct learning.

## Case-study requirements
Cover a curated set of common LLD problems without claiming an objective
ranking of the "most famous" questions.

Core case studies:
- Parking lot.
- Elevator system.
- Library management.
- Vending machine.
- ATM workflow.
- Logging framework.
- Notification service.
- Cache with eviction policies.
- Task scheduler.
- Expense-sharing application.
- Booking/ticket reservation.
- Shopping cart and checkout.
- Chess or another turn-based board game.

Use stubbed external payment/banking integrations.
Distinguish educational designs from production financial systems.

Each case study must include:
1. Original problem statement.
2. Clarification questions with example answers.
3. Scope and assumptions.
4. Functional and non-functional requirements.
5. Use cases and acceptance criteria.
6. Invariants.
7. Domain objects and responsibility assignment.
8. Architecture choice and alternatives.
9. Class, sequence, and state diagrams where relevant.
10. Patterns used, their justification, and rejected alternatives.
11. Incremental C++ implementation.
12. Runnable example scenarios.
13. Tests including boundaries and failure paths.
14. Concurrency and persistence discussion where relevant.
15. Requirement changes and corresponding refactoring.
16. Interview explanation strategy.
17. Production limitations.
18. Requirement-to-code-to-test traceability.

Do not place all patterns into every solution.
Prefer the simplest design that satisfies the stated requirements.

## Assessments
Include:
- Concept quizzes with explanations for all answer choices.
- Requirement-discovery exercises.
- Identify-the-design-smell exercises.
- Pattern-versus-no-pattern choices.
- Refactoring exercises.
- Design walkthroughs that reveal decisions progressively.
- Case-study extensions.
- A final design-readiness checklist.

Allow multiple valid answers when trade-offs justify them.

## Content integrity
- Do not fabricate references or quotations.
- Keep a source/provenance field for articles.
- Use trusted sources when research access is available.
- If a technical claim cannot be verified, mark it for review.
- Avoid unsupported benchmark claims.
- Do not mark unfinished or unverified pages complete.

## Definition of done
The website is complete only when:
- Approved curriculum coverage is satisfied.
- Articles have required depth and useful cross-links.
- C++ examples have recorded validation status.
- Diagrams render and match the explanations.
- Search and navigation work.
- Interactive exercises work accessibly.
- Available build, lint, and test checks pass.
- Broken links and missing pages have been checked.
- Remaining limitations are documented.
- Setup, maintenance, and deployment instructions exist.

Deliver work through the approved phase plan, not one giant implementation.