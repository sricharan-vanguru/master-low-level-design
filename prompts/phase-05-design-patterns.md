# Phase 5 — Design Patterns

Read relevant curriculum entries and prerequisite material.
Build patterns in small batches, normally 2–3 patterns at a time.
Wait for approval before each batch.

## Scope
Cover all approved patterns, including all 23 GoF patterns:

Creational:
Factory Method, Abstract Factory, Builder, Prototype, Singleton.

Structural:
Adapter, Bridge, Composite, Decorator, Facade, Flyweight, Proxy.

Behavioral:
Chain of Responsibility, Command, Interpreter, Iterator, Mediator,
Memento, Observer, State, Strategy, Template Method, Visitor.

Cover approved supporting idioms separately.
Do not misclassify architectural patterns or C++ idioms as GoF patterns.

## Every pattern page must show
- The problem before naming the pattern.
- A straightforward solution and its limitations.
- Pattern intent and participants.
- A diagram consistent with the code.
- A bounded modern C++ implementation.
- Ownership and lifetime decisions.
- Example behavior and tests.
- When to use and avoid it.
- Costs and alternatives.
- Common misuse.
- A requirement-change exercise.

## Comparison pages
Include:
- Factory Method versus Abstract Factory versus Builder.
- Adapter versus Bridge.
- Decorator versus Proxy.
- State versus Strategy.
- Template Method versus Strategy.
- Observer versus Mediator.
- Composition-based alternatives to inheritance-heavy implementations.
- Pattern versus a simple function, value type, or standard-library facility.

## Special review concerns
- Critique Singleton and global shared mutable state.
- Explain observer lifetimes and unsubscribe behavior.
- Explain ownership of composite trees.
- Discuss Visitor extensibility trade-offs.
- Do not implement concurrency casually in illustrative examples.

## Acceptance
- No pattern page is merely a definition plus code dump.
- All patterns have justified use and non-use cases.
- Comparisons help readers choose, not just memorize.
- Examples and exercises have recorded review/validation status.

Update progress and stop after each approved batch.