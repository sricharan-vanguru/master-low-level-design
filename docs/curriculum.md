# Curriculum

Status: **Approved (D-012).**
Date: 2026-11-17.

Page-level curriculum for the C++ Low-Level Design site. Reading order is
the order of this document. Build order is defined by the batch IDs
(see docs/technical-plan.md §11).

## Conventions

- **ID**: stable, never reused. Section prefixes: ORI, CPP, MOD, REQ,
  PRN, PAT, ARC, ADV, TST, PRC, CS; supporting pages SUP.
- **Route**: final URL path (relative to the site `base`).
- **Difficulty**: B = beginner, I = intermediate, A = advanced.
- **Examples**: C++ example directories under `examples/`; "flawed"
  marks an intentionally flawed example (isolated under
  `examples/flawed/`).
- **Status** line: content · review · C++. Initial values for every
  page: `not-started · not-reviewed · not-validated` (or `n/a` when the
  page has no C++). Abbreviated as `NS · NR · NV` / `NS · NR · n/a`.
  These are the planning-time values and are not updated: the current
  status of each page is in its frontmatter (`contentStatus`,
  `reviewStatus`, `cppStatus`), checked by `npm run check`.
- Exercises listed here are minimums; pages may add more.
- Diagram notation (D-014): in the entries below, "class" or "class
  outline" means a class outline plus, where classes connect, an entity
  sketch; "sequence" means a numbered trace, or a sequence diagram when
  three or more objects exchange messages; "hierarchy" is an entity sketch
  with "is a" arrows. No page uses UML class-diagram notation except
  MOD-08's reference figure.

## Final reading order

| # | Section | Pages | Route prefix |
|---|---|---|---|
| 1 | Orientation and roadmap | ORI-01 – ORI-05 | `/orientation/` |
| 2 | C++ foundations for design | CPP-01 – CPP-16 | `/cpp/` |
| 3 | Object-oriented thinking and modeling | MOD-01 – MOD-12 | `/modeling/` |
| 4 | Requirement discovery and workflow | REQ-01 – REQ-11 | `/requirements/` |
| 5 | Design principles and SOLID | PRN-01 – PRN-14 | `/principles/` |
| 6 | Design patterns | PAT-00 – PAT-34 | `/patterns/` |
| 7 | Architecture, APIs, components | ARC-01 – ARC-15 | `/architecture/` |
| 8 | Advanced C++ and application design | ADV-01 – ADV-16 | `/advanced/` |
| 9 | Testing, refactoring, evolution | TST-01 – TST-07 | `/testing/` |
| 10 | Practice and assessments | PRC-01 – PRC-11 | `/practice/` |
| 11 | End-to-end case studies (final) | CS-00 – CS-18 | `/case-studies/` |
| — | Supporting pages | SUP-00 – SUP-03 | various |

Totals: 161 curriculum pages (155 + MOD-11, MOD-12, CS-15 – CS-18 from D-014) + 4 supporting pages (SUP-00 home;
SUP-03 is a reader-state utility page, not an article).

## Build order and dependencies

1. Phase 1–2 infrastructure and components (no public content).
2. Phase 3: ORI → CPP → MOD (CPP precedes MOD; MOD-08–10 diagram pages
   depend on the Diagram component from Phase 2).
3. Phase 4: REQ → PRN (PRN pages reuse CPP and MOD examples).
4. Phase 5: PAT, starting with Strategy/Template Method/State/Command/
   Observer because later patterns and comparisons reference them.
5. Phase 6: ARC (depends on PRN-07, PRN-12, PAT-33).
6. Phase 7: ADV then TST (TST-04 depends on ADV-05–08).
7. Phase 8: CS-00 then CS-01 … CS-13 in reading order.
8. Phase 9: PRC (quiz banks reference all earlier sections; CS-14
   depends on all case studies).
9. Phase 10: audit; ORI-04 roadmap revised.

---

## 1. Orientation

### ORI-01 — Welcome: what this site teaches

- Route `/orientation/` · B · Prereqs: none · Batch P3-B1
- Objectives: state the site's goal (design reasoning, not pattern
  memorization); name the 12-step workflow; know how pages are structured.
- Examples: none. Diagrams: workflow overview (flowchart).
- Exercises: self-assessment — pick a starting path.
- Related: ORI-02, ORI-03, ORI-04 · Status: NS · NR · n/a

### ORI-02 — What low-level design is (and is not)

- Route `/orientation/what-is-lld/` · B · Prereqs: ORI-01 · Batch P3-B1
- Objectives: distinguish LLD, application architecture, and high-level
  distributed design; recognise when system concerns affect local design.
- Examples: none (short pseudo-structure comparison).
- Diagrams: three-level scope diagram (component).
- Exercises: classify 8 design questions by level, with explanations.
- Related: ORI-03, ARC-01 · Status: NS · NR · n/a

### ORI-03 — The delivery framework: approaching a design problem

- Route `/orientation/design-workflow/` · B · Prereqs: ORI-02 · Batch P3-B1, reworked R-B2 (D-014)
- Objectives: the five steps (requirements → entities and relationships →
  class design → implementation → extensibility), what each produces, a
  time budget for a 35–45 minute interview, how the full workflow
  (REQ-01) expands each step for real projects; coding too early and
  over-long setup as the two main failure modes.
- Examples: tic-tac-toe worked through all five steps (class outlines,
  requirement → data-member and need → member-function tables, trace).
- Diagrams: five-step flowchart with outputs; entity sketch; class outline.
- Exercises: order shuffled artifacts; run step 1–2 for a parking garage.
- Related: REQ-01, CS-00 · Status: NS · NR · n/a

### ORI-04 — Learning roadmap and study paths

- Route `/orientation/roadmap/` · B · Prereqs: ORI-01 · Batch P3-B2 (revised P10)
- Objectives: choose a path (new to C++, new to design, interview
  preparation); understand difficulty labels and prerequisites.
- Examples: none. Diagrams: section dependency map (component).
- Exercises: none (checklist of path choices).
- Related: PRC-01, PRC-11 · Status: NS · NR · n/a

### ORI-05 — How to read the C++ examples

- Route `/orientation/reading-examples/` · B · Prereqs: ORI-01 · Batch P3-B2
- Objectives: know the C++20 baseline and later-standard labels; read
  validation labels; build and run examples locally with CMake.
- Examples: `examples/orientation/hello-design` (smoke example reused).
- Diagrams: none.
- Exercises: build an example and compare output with the page.
- Related: CPP-15, CPP-16 · Status: NS · NR · NV

## 2. C++ foundations for design

Shared running domain for CPP pages: a small "library book loan" model
(Book, Member, Loan) reused across pages where helpful.

### CPP-01 — Classes, objects, and access control

- Route `/cpp/classes-and-access/` · B · Prereqs: ORI-05 · Batch P3-B2
- Objectives: define a class with private state and a public interface;
  explain `public`/`private`/`protected`; struct vs class conventions.
- Examples: `cpp/classes/book` (verified).
- Diagrams: class box with public/private members.
- Exercises: hide state behind an interface; explain the invariant protected.
- Related: CPP-02, MOD-06, PRN-01 · Status: NS · NR · NV

### CPP-02 — Constructors, destructors, and object lifetime

- Route `/cpp/constructors-and-lifetime/` · B · Prereqs: CPP-01 · Batch P3-B3
- Objectives: establish invariants in constructors; member initializer
  lists; `explicit`; destructor timing; scope and lifetime.
- Examples: `cpp/lifetime/trace-lifetime` (verified output showing order).
- Diagrams: lifetime timeline (sequence).
- Exercises: predict construction/destruction order.
- Related: CPP-06, ADV-01 · Status: NS · NR · NV

### CPP-03 — Value and reference semantics

- Route `/cpp/value-and-reference-semantics/` · B · Prereqs: CPP-02 · Batch P3-B3
- Objectives: explain copies vs aliases; choose pass-by-value vs
  `const&`; recognise slicing risk with value semantics of base classes.
- Examples: `cpp/semantics/value-vs-reference` (verified).
- Diagrams: memory picture for value vs reference (component).
- Exercises: choose parameter types for 6 functions.
- Related: CPP-04, CPP-05, MOD-03 · Status: NS · NR · NV

### CPP-04 — const correctness

- Route `/cpp/const-correctness/` · B · Prereqs: CPP-03 · Batch P3-B3
- Objectives: use `const` members, parameters, and return types; explain
  how `const` documents and enforces contracts; logical vs bitwise const.
- Examples: `cpp/const/catalog` (verified); flawed: const-casting away.
- Diagrams: none.
- Exercises: make an interface const-correct.
- Related: ADV-03, PRN-01 · Status: NS · NR · NV

### CPP-05 — References, pointers, and explicit ownership

- Route `/cpp/references-pointers-ownership/` · B · Prereqs: CPP-03 · Batch P3-B4
- Objectives: separate owning from non-owning; read ownership from
  signatures; avoid dangling references; nullable vs non-null observers.
- Examples: `cpp/ownership/signatures` (verified); flawed: returning a
  reference to a local.
- Diagrams: ownership graph (owner → owned, observer dashed).
- Exercises: classify signatures by ownership intent.
- Related: CPP-06, CPP-07, ADV-01 · Status: NS · NR · NV

### CPP-06 — RAII and resource management

- Route `/cpp/raii/` · B · Prereqs: CPP-02, CPP-05 · Batch P3-B4
- Objectives: tie resource lifetime to object lifetime; write a small
  RAII guard; explain exception safety benefits.
- Examples: `cpp/raii/file-handle` (verified); flawed: manual
  open/close with early return leak.
- Diagrams: acquire/release on scope exit (sequence).
- Exercises: convert manual cleanup to RAII.
- Related: CPP-07, ADV-02, PAT-31 · Status: NS · NR · NV

### CPP-07 — Smart pointers: unique_ptr, shared_ptr, weak_ptr

- Route `/cpp/smart-pointers/` · I · Prereqs: CPP-06 · Batch P3-B4
- Objectives: default to values and `unique_ptr`; justify
  `shared_ptr` only for shared ownership; break cycles with `weak_ptr`;
  pass smart pointers correctly in signatures.
- Examples: `cpp/smart-pointers/loan-registry` (verified);
  `cpp/smart-pointers/cycle` (flawed leak, then fixed).
- Diagrams: ownership graphs for each pointer kind.
- Exercises: choose ownership for 5 scenarios.
- Related: ADV-01, PAT-19 · Status: NS · NR · NV

### CPP-08 — Copy and move semantics

- Route `/cpp/copy-and-move/` · I · Prereqs: CPP-03, CPP-06 · Batch P3-B5
- Objectives: explain copy vs move; moved-from state; when moves happen;
  `std::move` is a cast; `noexcept` move and containers.
- Examples: `cpp/copy-move/buffer` (verified with traced output).
- Diagrams: before/after move ownership transfer.
- Exercises: predict copies/moves in a short program.
- Related: CPP-09, ADV-02 · Status: NS · NR · NV

### CPP-09 — The Rule of Zero and the Rule of Five

- Route `/cpp/rule-of-zero-and-five/` · I · Prereqs: CPP-08 · Batch P3-B5
- Objectives: prefer Rule of Zero via members that manage themselves;
  recognise when all five special members are needed; `= default`/`= delete`.
- Examples: `cpp/rule-of-five/handle` (verified); flawed: Rule of Three
  violation causing double free (compile-only).
- Diagrams: none.
- Exercises: refactor a Rule-of-Five class to Rule of Zero.
- Related: CPP-06, ADV-14 · Status: NS · NR · NV

### CPP-10 — Inheritance, virtual functions, and interfaces

- Route `/cpp/inheritance-and-interfaces/` · I · Prereqs: CPP-07 · Batch P3-B6
- Objectives: declare abstract interfaces; `virtual`, `override`,
  `final`; virtual destructors; object slicing; non-virtual interface idea.
- Examples: `cpp/inheritance/notifier-interface` (verified); flawed:
  deleting through base without virtual destructor (compile-only), slicing.
- Diagrams: hierarchy (entity sketch with "is a" arrows) and class outlines.
- Exercises: find the slicing and destructor bugs.
- Related: CPP-11, PRN-10, PAT-22 · Status: NS · NR · NV

### CPP-11 — Composition versus inheritance

- Route `/cpp/composition-vs-inheritance/` · I · Prereqs: CPP-10 · Batch P3-B6
- Objectives: choose has-a vs is-a; recognise inheritance for code reuse
  as a smell; delegate through members.
- Examples: `cpp/composition/report-formatter` (verified, before/after).
- Diagrams: before/after class outlines.
- Exercises: redesign a fragile hierarchy.
- Related: PRN-04, PAT-29 · Status: NS · NR · NV

### CPP-12 — Containers and complexity basics

- Route `/cpp/containers-and-complexity/` · B · Prereqs: CPP-03 · Batch P3-B7
- Objectives: choose `vector`, `array`, `map`, `unordered_map`, `set`,
  `deque`; Big-O for common operations; iterator/reference invalidation.
- Examples: `cpp/containers/member-index` (verified); flawed: holding a
  reference across `vector` reallocation.
- Diagrams: decision table (text) rather than a drawing.
- Exercises: pick containers for 5 access patterns.
- Related: ADV-11, CS-05 · Status: NS · NR · NV

### CPP-13 — Templates: runtime vs compile-time polymorphism

- Route `/cpp/templates-and-polymorphism/` · I · Prereqs: CPP-10 · Batch P3-B7
- Objectives: write a function and class template; compare virtual
  dispatch with templates (flexibility, binary size, errors, ABI); light
  intro to concepts.
- Examples: `cpp/templates/pricing` (verified, both forms).
- Diagrams: comparison table.
- Exercises: decide runtime vs compile-time for 4 scenarios.
- Related: ADV-12, ADV-13, PAT-21 · Status: NS · NR · NV

### CPP-14 — Errors and failure contracts

- Route `/cpp/errors-and-contracts/` · I · Prereqs: CPP-06 · Batch P3-B8
- Objectives: choose exceptions vs error values (`optional`, `variant`,
  small result type); preconditions/postconditions; `noexcept`;
  `std::expected` as a labeled C++23 note.
- Examples: `cpp/errors/parse-member-id` (verified, both styles).
- Diagrams: failure-path flowchart.
- Exercises: define a failure contract for an API.
- Related: ADV-02, ADV-03, ARC-12 · Status: NS · NR · NV

### CPP-15 — Build basics: compilers, CMake, warnings, sanitizers

- Route `/cpp/build-basics/` · B · Prereqs: ORI-05 · Batch P3-B8
- Objectives: compile and link; headers vs sources; a minimal
  `CMakeLists.txt`; warnings as errors; ASan/UBSan/TSan purpose.
- Examples: `cpp/building/two-file-library` (verified; renamed from
  `cpp/build/…` because the download archive skips `build` directories).
- Diagrams: build pipeline (flowchart).
- Exercises: diagnose a link error.
- Related: CPP-16, ADV-14 · Status: NS · NR · NV

### CPP-16 — Testing basics

- Route `/cpp/testing-basics/` · B · Prereqs: CPP-15 · Batch P3-B8
- Objectives: write assertion-based tests with the site harness; arrange/
  act/assert; test boundaries and failure paths; CTest.
- Examples: `cpp/testing/loan-rules` (verified).
- Diagrams: none.
- Exercises: write missing boundary tests.
- Related: TST-01, TST-02 · Status: NS · NR · NV

## 3. Object-oriented thinking and domain modeling

### MOD-01 — Objects, responsibilities, and collaborations

- Route `/modeling/responsibilities/` · B · Prereqs: CPP-01 · Batch P3-B9
- Objectives: distinguish class from object; describe objects by
  responsibilities (knowing/doing); use CRC cards; identify collaborators.
- Examples: `modeling/responsibilities/library-loans` (verified).
- Diagrams: collaboration diagram (component).
- Exercises: write CRC cards for a short scenario.
- Related: MOD-07, PRN-08 · Status: NS · NR · NV

### MOD-02 — Entities, value objects, and services

- Route `/modeling/entities-values-services/` · B · Prereqs: MOD-01, CPP-03 · Batch P3-B9
- Objectives: classify concepts as entity, value object, or service;
  implement immutable value types; avoid "manager" god services.
- Examples: `modeling/kinds/money-and-member` (verified).
- Diagrams: class outlines marking entity, value, and service.
- Exercises: classify 10 concepts with reasons.
- Related: MOD-03, ARC-09 · Status: NS · NR · NV

### MOD-03 — Identity and equality

- Route `/modeling/identity-and-equality/` · I · Prereqs: MOD-02 · Batch P3-B9
- Objectives: identity vs value equality; implement `operator==` and
  defaulted comparisons (C++20); strong ID types; hashing for keys.
- Examples: `modeling/identity/member-id` (verified).
- Diagrams: none.
- Exercises: find the equality bug in an entity.
- Related: ADV-03, CPP-12 · Status: NS · NR · NV

### MOD-04 — Relationships between classes

- Route `/modeling/relationships/` · B · Prereqs: MOD-01, CPP-07 · Batch P3-B10
- Objectives: model association, aggregation, composition, inheritance,
  dependency; map each to C++ (member, reference, pointer, parameter).
- Examples: `modeling/relationships/course-catalog` (verified).
- Diagrams: entity sketch showing each relationship kind with word labels.
- Exercises: map 6 relationship statements to C++ members.
- Related: MOD-05, MOD-08 · Status: NS · NR · NV

### MOD-05 — Multiplicity and lifecycle

- Route `/modeling/multiplicity-and-lifecycle/` · I · Prereqs: MOD-04 · Batch P3-B10
- Objectives: express 0..1, 1, 0..*, 1..*; choose containers and
  pointer types from multiplicity; who creates and destroys whom.
- Examples: `modeling/lifecycle/order-lines` (verified).
- Diagrams: entity sketch with multiplicities on the arrow labels; lifecycle state diagram.
- Exercises: derive member types from multiplicities.
- Related: ADV-01, CPP-12 · Status: NS · NR · NV

### MOD-06 — Invariants and encapsulation

- Route `/modeling/invariants/` · B · Prereqs: MOD-02, CPP-14 · Batch P3-B10
- Objectives: state invariants; enforce them in constructors and
  mutators; avoid getters/setters that break invariants.
- Examples: `modeling/invariants/bank-free-account` (verified); flawed:
  public setters breaking invariants.
- Diagrams: none.
- Exercises: list invariants and protect them in code.
- Related: REQ-08, ADV-04 · Status: NS · NR · NV

### MOD-07 — From domain concepts to code

- Route `/modeling/concepts-to-code/` · I · Prereqs: MOD-01 – MOD-06 · Batch P3-B11
- Objectives: avoid noun-to-class conversion; start from behaviour; merge,
  drop, or demote candidate classes; when a function or value is enough.
- Examples: `modeling/concepts/event-tickets` (verified, two iterations).
- Diagrams: before/after class outlines.
- Exercises: prune a noun list into a model, with justification.
- Related: PRN-13, PAT-30 · Status: NS · NR · NV

### MOD-08 — Drawing class designs: outlines and entity sketches

- Route `/modeling/class-diagrams/` · B · Prereqs: MOD-04 · Batch P3-B11, reworked R-B3 (D-014)
- Objectives: the notation used site-wide: class outlines (data members
  and member functions as C++ declarations) and entity sketches (boxes and
  word-labelled arrows); choosing the level of detail; keeping them aligned
  with code; "if someone asks for UML": the standard arrows, mapped to the
  sketch labels.
- Examples: reuse `modeling/relationships/course-catalog`.
- Diagrams: class outlines; entity sketch; one UML reference figure.
- Exercises: draw an outline and a sketch from given C++ code.
- Related: MOD-09, MOD-10 · Status: NS · NR · NV

### MOD-09 — Traces and sequence diagrams

- Route `/modeling/sequence-diagrams/` · B · Prereqs: MOD-08 · Batch P3-B12
- Objectives: trace a use case through the design step by step (numbered
  trace with state changes); when a sequence diagram is clearer (three or
  more objects); show return values, alternatives, and failures.
- Examples: `modeling/sequence/checkout-book` (verified).
- Diagrams: traces; sequence diagrams (happy and failure path). Reworked R-B3.
- Exercises: draw the sequence for a given function.
- Related: REQ-06, MOD-10 · Status: NS · NR · NV

### MOD-10 — State machine diagrams

- Route `/modeling/state-diagrams/` · I · Prereqs: MOD-08 · Batch P3-B12
- Objectives: identify states, events, transitions, guards; detect
  impossible states; translate a state diagram into a simple `enum`+switch.
- Examples: `modeling/state/loan-status` (verified).
- Diagrams: state diagram.
- Exercises: complete missing transitions.
- Related: ADV-04, PAT-20 · Status: NS · NR · NV

### MOD-11 — Finding classes, data members, and member functions

- Route `/modeling/finding-classes/` · I · Prereqs: MOD-01 – MOD-07 · Batch R-B4 (D-014)
- Objectives: a repeatable procedure from requirements to classes: noun
  filtering (class, data member, interface to an outside system, or
  nothing); entities vs values vs orchestrator; requirement → data-member
  table (and choosing each member's C++ type); need → member-function
  table; where each rule lives (owner of the data vs orchestrator); tell,
  don't ask; too many micro-classes vs one god class.
- Examples: `modeling/class-design/gym-check-in` (verified, built step by
  step with tests).
- Diagrams: entity sketch; class outlines; bad/good/great comparisons.
- Exercises: run the procedure on a library-reservation statement.
- Related: MOD-12, ORI-03, CS-00 · Status: NS · NR · NV

### MOD-12 — Designing member functions in C++

- Route `/modeling/member-functions/` · I · Prereqs: MOD-11, CPP-03, CPP-04 · Batch R-B4 (D-014)
- Objectives: commands vs queries; parameter passing (value, `const&`,
  `std::string_view`, `std::span`, sink by value); return types (value,
  `bool`, outcome `enum`, `std::optional`, exceptions for broken
  preconditions); `const`, `[[nodiscard]]`, `noexcept`, `explicit`;
  static and free functions; keeping the interface small; naming.
- Examples: extends `modeling/class-design/gym-check-in` (verified).
- Diagrams: class outline before/after.
- Exercises: review and fix six member-function signatures.
- Related: CPP-05, ADV-03 · Status: NS · NR · NV

## 4. Requirement discovery and the design workflow

Running example (P-002): "Office print-release service" (users send jobs,
release them at a printer; quotas, priorities, printer failures).

### REQ-01 — The design workflow end to end

- Route `/requirements/workflow/` · B · Prereqs: ORI-03, MOD-07 · Batch P4-B1
- Objectives: apply all workflow steps to the running example at a high
  level; know the artifact each step produces and when to iterate.
- Examples: none (artifacts as tables). Diagrams: workflow with artifacts.
- Exercises: identify which step a given artifact belongs to.
- Related: REQ-11, CS-00 · Status: NS · NR · n/a

### REQ-02 — From vague statements to clarification questions

- Route `/requirements/clarification-questions/` · B · Prereqs: REQ-01 · Batch P4-B1
- Objectives: generate questions by category (actors, scope, volume,
  failure, rules); avoid leading questions; record answers.
- Examples: none. Diagrams: question-category map.
- Exercises: write 10 questions for a one-line problem; compare to model set.
- Related: REQ-05, PRC-05 · Status: NS · NR · n/a

### REQ-03 — Stakeholders, goals, scope, and exclusions

- Route `/requirements/scope/` · B · Prereqs: REQ-02 · Batch P4-B1
- Objectives: identify stakeholders and goals; write explicit scope and
  non-goals; detect scope creep.
- Examples: none. Diagrams: context diagram (component).
- Exercises: write an exclusion list.
- Related: REQ-09 · Status: NS · NR · n/a

### REQ-04 — Functional and non-functional requirements

- Route `/requirements/functional-and-non-functional/` · B · Prereqs: REQ-03 · Batch P4-B2
- Objectives: write testable functional requirements; express
  non-functional requirements measurably; avoid vague quality words.
- Examples: none. Diagrams: none.
- Exercises: rewrite 6 vague requirements as testable ones.
- Related: REQ-07, REQ-10 · Status: NS · NR · n/a

### REQ-05 — Assumptions versus confirmed requirements

- Route `/requirements/assumptions/` · B · Prereqs: REQ-02 · Batch P4-B2
- Objectives: label assumptions; show how each assumption affects the
  design; plan validation of risky assumptions.
- Examples: none. Diagrams: none.
- Exercises: sort statements into confirmed/assumed/unknown.
- Related: REQ-09 · Status: NS · NR · n/a

### REQ-06 — Use cases, user stories, and acceptance criteria

- Route `/requirements/use-cases/` · B · Prereqs: REQ-04, MOD-09 · Batch P4-B2
- Objectives: write use cases with main and alternate flows; user
  stories; Given/When/Then acceptance criteria; use-case diagrams.
- Examples: `requirements/acceptance/print-release` (verified tests
  derived from acceptance criteria).
- Diagrams: use-case diagram; sequence for one use case.
- Exercises: write acceptance criteria for a story.
- Related: REQ-10, TST-01 · Status: NS · NR · NV

### REQ-07 — Quality constraints: scale, consistency, concurrency, latency, security, reliability

- Route `/requirements/quality-constraints/` · I · Prereqs: REQ-04 · Batch P4-B3
- Objectives: make order-of-magnitude scale assumptions; explain how
  each constraint changes local design (locking, idempotency,
  validation, persistence); avoid premature distributed design.
- Examples: none. Diagrams: constraint → design-impact table.
- Exercises: identify which constraints matter for 3 scenarios.
- Related: ADV-05, ADV-09, ADV-16 · Status: NS · NR · n/a

### REQ-08 — Invariants and failure scenarios

- Route `/requirements/invariants-and-failures/` · I · Prereqs: REQ-06, MOD-06 · Batch P4-B3
- Objectives: derive invariants from requirements; enumerate failure
  scenarios; decide detection and handling per failure.
- Examples: `requirements/failures/printer-offline` (verified).
- Diagrams: state diagram with failure transitions.
- Exercises: list failure scenarios and responses.
- Related: ADV-02, ADV-04 · Status: NS · NR · NV

### REQ-09 — Prioritization, conflicts, and changing requirements

- Route `/requirements/prioritization-and-change/` · I · Prereqs: REQ-05 · Batch P4-B4
- Objectives: prioritize (MoSCoW, risk/value); resolve contradictory
  requirements by asking; absorb changes with bounded rework.
- Examples: none. Diagrams: none.
- Exercises: resolve two conflicting requirements with questions.
- Related: TST-06 · Status: NS · NR · n/a

### REQ-10 — Traceability: requirement → design → test

- Route `/requirements/traceability/` · I · Prereqs: REQ-06 · Batch P4-B4
- Objectives: build a traceability table; find untested requirements and
  unjustified code.
- Examples: reuse `requirements/acceptance/print-release`.
- Diagrams: none (table).
- Exercises: fill gaps in a traceability table.
- Related: CS-00, TST-01 · Status: NS · NR · NV

### REQ-11 — How different answers change the design

- Route `/requirements/answers-change-design/` · I · Prereqs: REQ-01 – REQ-10 · Batch P4-B4
- Objectives: compare two designs of the running example under different
  clarification answers; explain the cost of each choice.
- Examples: `requirements/variants/print-release-a`, `-b` (verified).
- Diagrams: two class outlines side by side.
- Exercises: predict design impact of a new answer.
- Related: PRC-09, CS-00 · Status: NS · NR · NV

## 5. Design principles and SOLID

Each page: concrete problem, simple explanation, bounded C++ refactoring,
benefits, costs, limits, harmful simplistic reading, requirement change,
review exercise.

### PRN-01 — Encapsulation and abstraction

- Route `/principles/encapsulation-and-abstraction/` · B · Prereqs: CPP-04, MOD-06 · Batch P4-B5
- Objectives: hide decisions likely to change; choose abstraction level;
  avoid leaky abstractions and getter/setter "encapsulation".
- Examples: `principles/encapsulation/thermostat` (verified, before/after).
- Diagrams: before/after class outlines.
- Exercises: review an over-exposed class.
- Related: PRN-02 · Status: NS · NR · NV

### PRN-02 — Cohesion and coupling

- Route `/principles/cohesion-and-coupling/` · B · Prereqs: PRN-01 · Batch P4-B5
- Objectives: recognise kinds of coupling; measure cohesion informally;
  reduce coupling without fragmenting.
- Examples: `principles/coupling/invoice` (verified).
- Diagrams: dependency diagram before/after.
- Exercises: rank modules by cohesion.
- Related: PRN-03, ARC-03 · Status: NS · NR · NV

### PRN-03 — Separation of concerns

- Route `/principles/separation-of-concerns/` · B · Prereqs: PRN-02 · Batch P4-B5
- Objectives: separate domain rules, I/O, formatting, and orchestration.
- Examples: `principles/soc/report-generator` (verified).
- Diagrams: component diagram.
- Exercises: split a mixed-concern function.
- Related: PRN-08, ARC-02 · Status: NS · NR · NV

### PRN-04 — Composition over inheritance and programming to interfaces

- Route `/principles/composition-and-interfaces/` · I · Prereqs: CPP-11, PRN-02 · Batch P4-B6
- Objectives: apply composition as a default for variation; introduce
  interfaces only at real variation points; restraint with one-impl
  interfaces.
- Examples: `principles/interfaces/shipping-cost` (verified).
- Diagrams: before/after class outlines.
- Exercises: decide whether an interface is warranted (4 cases).
- Related: PRN-13, PAT-21, PAT-29 · Status: NS · NR · NV

### PRN-05 — DRY, KISS, and YAGNI

- Route `/principles/dry-kiss-yagni/` · B · Prereqs: PRN-02 · Batch P4-B6
- Objectives: distinguish duplicated knowledge from coincidental
  similarity; keep designs simple; defer speculative features.
- Examples: `principles/dry/discount-rules` (verified, wrong-abstraction case).
- Diagrams: none.
- Exercises: decide whether to merge three similar functions.
- Related: PRN-13 · Status: NS · NR · NV

### PRN-06 — Law of Demeter

- Route `/principles/law-of-demeter/` · I · Prereqs: PRN-02 · Batch P4-B6
- Objectives: recognise train-wreck calls; tell-don't-ask; when the law
  does not apply (value types, fluent builders).
- Examples: `principles/demeter/order-shipping` (verified).
- Diagrams: sequence before/after.
- Exercises: refactor a chained call.
- Related: PRN-02 · Status: NS · NR · NV

### PRN-07 — Dependency direction and dependency injection

- Route `/principles/dependency-injection/` · I · Prereqs: PRN-04 · Batch P4-B7
- Objectives: point dependencies toward stable policy; constructor
  injection by reference or `unique_ptr`; no DI container needed.
- Examples: `principles/di/alarm-clock` (verified with test double).
- Diagrams: dependency diagram before/after.
- Exercises: make a class testable by injecting a clock.
- Related: PRN-12, ARC-13, TST-02 · Status: NS · NR · NV

### PRN-08 — Single Responsibility Principle

- Route `/principles/srp/` · I · Prereqs: PRN-03 · Batch P4-B7
- Objectives: define responsibility as a reason to change (actors);
  avoid over-splitting into tiny classes.
- Examples: `principles/srp/payroll` (verified).
- Diagrams: before/after class outlines.
- Exercises: identify actors behind a class's changes.
- Related: PRN-03, PRN-13 · Status: NS · NR · NV

### PRN-09 — Open/Closed Principle

- Route `/principles/ocp/` · I · Prereqs: PRN-04 · Batch P4-B8
- Objectives: close against likely variation; data-driven vs
  polymorphic extension; cost of premature extension points.
- Examples: `principles/ocp/tax-rules` (verified).
- Diagrams: before/after class outlines.
- Exercises: choose extension mechanism for a new rule.
- Related: PAT-21, ADV-14 · Status: NS · NR · NV

### PRN-10 — Liskov Substitution Principle

- Route `/principles/lsp/` · I · Prereqs: CPP-10, PRN-09 · Batch P4-B8
- Objectives: substitutability via contracts (pre/postconditions,
  invariants); classic violations; fixing by redesigning hierarchy.
- Examples: `principles/lsp/read-only-collection` (verified); flawed:
  overriding to throw "not supported".
- Diagrams: hierarchy before/after.
- Exercises: spot the LSP violation.
- Related: CPP-14, ADV-03 · Status: NS · NR · NV

### PRN-11 — Interface Segregation Principle

- Route `/principles/isp/` · I · Prereqs: PRN-04 · Batch P4-B9
- Objectives: split fat interfaces by client need; avoid one-method
  interface explosion.
- Examples: `principles/isp/device-driver` (verified).
- Diagrams: before/after class outlines.
- Exercises: segregate an interface for two clients.
- Related: PRN-12 · Status: NS · NR · NV

### PRN-12 — Dependency Inversion Principle

- Route `/principles/dip/` · I · Prereqs: PRN-07 · Batch P4-B9
- Objectives: high-level policy owns the abstraction; DIP vs DI;
  inversion at module boundaries.
- Examples: `principles/dip/order-repository` (verified).
- Diagrams: module dependency diagram before/after.
- Exercises: decide where an interface should live.
- Related: ARC-04, ARC-10 · Status: NS · NR · NV

### PRN-13 — The cost of unnecessary abstraction

- Route `/principles/cost-of-abstraction/` · I · Prereqs: PRN-04, PRN-05 · Batch P4-B10
- Objectives: recognise speculative generality, indirection without
  variation, and interface-per-class habits; measure cost in reading time,
  debugging, and change effort (qualitatively).
- Examples: `principles/overengineering/greeting` (verified, over- and
  right-sized versions).
- Diagrams: before/after class outlines.
- Exercises: simplify an overengineered design.
- Related: PAT-34, PRN-14 · Status: NS · NR · NV

### PRN-14 — Refactoring toward principles

- Route `/principles/refactoring-toward-principles/` · I · Prereqs: PRN-08 – PRN-13 · Batch P4-B10
- Objectives: apply principles in small steps driven by actual pain;
  balance competing principles.
- Examples: `principles/refactoring/rental-statement` (verified, stepwise).
- Diagrams: before/after per step.
- Exercises: plan a 4-step refactoring.
- Related: TST-05, TST-06 · Status: NS · NR · NV

## 6. Design patterns

Reading order: introduction, creational, structural, behavioral,
comparisons, idioms and architectural patterns, critique. Build order
differs (technical-plan §11, Phase 5). Every GoF page uses the pattern
template; listed examples are verified unless marked flawed.

### PAT-00 — How to study design patterns

- Route `/patterns/` · I · Prereqs: PRN-04, PRN-13 · Batch P5-B1
- Objectives: what a pattern is (problem, forces, solution, consequences);
  GoF vs C++ idioms vs architectural patterns; recognise problems before
  naming patterns; which patterns come up most in application design
  (Strategy, Observer, State; then Factory, Decorator, Facade, Command;
  Builder and Singleton rarely) and the requirement wording that suggests
  each; a good design usually uses zero to two patterns (D-014).
- Examples: none. Diagrams: pattern taxonomy (component).
- Exercises: classify 6 named techniques.
- Related: PAT-30, PAT-31, PAT-33, PAT-34 · Status: NS · NR · n/a

**Creational**

### PAT-01 — Factory Method

- Route `/patterns/factory-method/` · I · Prereqs: PAT-00, CPP-07 · Batch P5-B4
- Objectives: defer creation to subclasses or a creation function; return
  `unique_ptr`; when a plain function or `std::function` factory suffices.
- Examples: `patterns/factory-method/document-export`.
- Diagrams: class. Exercises: add a format; justify approach.
- Related: PAT-02, PAT-24 · Status: NS · NR · NV

### PAT-02 — Abstract Factory

- Route `/patterns/abstract-factory/` · I · Prereqs: PAT-01 · Batch P5-B4
- Objectives: create families of related objects consistently; cost of
  adding a new product kind.
- Examples: `patterns/abstract-factory/ui-theme-widgets`.
- Diagrams: class. Exercises: add a product vs add a family.
- Related: PAT-24, PAT-07 · Status: NS · NR · NV

### PAT-03 — Builder

- Route `/patterns/builder/` · I · Prereqs: PAT-00, CPP-08 · Batch P5-B5
- Objectives: construct complex objects stepwise with validation at
  `build()`; compare with designated initializers and named params.
- Examples: `patterns/builder/http-request`.
- Diagrams: class + sequence. Exercises: add a required field.
- Related: PAT-24 · Status: NS · NR · NV

### PAT-04 — Prototype

- Route `/patterns/prototype/` · I · Prereqs: CPP-08, CPP-10 · Batch P5-B5
- Objectives: polymorphic copying via `clone()` returning `unique_ptr`;
  deep vs shallow copy; when value types make it unnecessary.
- Examples: `patterns/prototype/shape-palette`.
- Diagrams: class. Exercises: fix a shallow-copy bug.
- Related: PAT-31 · Status: NS · NR · NV

### PAT-05 — Singleton (and why to avoid it)

- Route `/patterns/singleton/` · I · Prereqs: PAT-00, PRN-07 · Batch P5-B6
- Objectives: explain intent and Meyers singleton thread-safe
  initialization; critique hidden global state, testability, and
  initialization order; replace with explicit dependencies.
- Examples: `patterns/singleton/config` (singleton, then injected refactor).
- Diagrams: dependency diagram before/after.
- Exercises: remove a singleton from a design.
- Related: PAT-34, ARC-13 · Status: NS · NR · NV

**Structural**

### PAT-06 — Adapter

- Route `/patterns/adapter/` · I · Prereqs: PAT-00, PRN-12 · Batch P5-B7
- Objectives: convert an incompatible interface (object adapter);
  adapters at system boundaries.
- Examples: `patterns/adapter/legacy-payment-gateway` (stubbed).
- Diagrams: class. Exercises: adapt a second vendor.
- Related: PAT-25, ARC-04 · Status: NS · NR · NV

### PAT-07 — Bridge

- Route `/patterns/bridge/` · A · Prereqs: PAT-06 · Batch P5-B7
- Objectives: separate abstraction and implementation hierarchies;
  relation to PImpl.
- Examples: `patterns/bridge/shape-renderer`.
- Diagrams: class. Exercises: add a renderer without class explosion.
- Related: PAT-25, ADV-14 · Status: NS · NR · NV

### PAT-08 — Composite

- Route `/patterns/composite/` · I · Prereqs: PAT-00, CPP-07 · Batch P5-B8
- Objectives: treat part-whole trees uniformly; explicit tree ownership
  (`vector<unique_ptr<Node>>`), parent observers, cycle prevention.
- Examples: `patterns/composite/file-tree`.
- Diagrams: class + object tree. Exercises: add size computation safely.
- Related: PAT-23, PAT-16 · Status: NS · NR · NV

### PAT-09 — Decorator

- Route `/patterns/decorator/` · I · Prereqs: PAT-00, PRN-04 · Batch P5-B8
- Objectives: add behaviour by wrapping; ownership of wrapped object;
  ordering effects.
- Examples: `patterns/decorator/data-stream` (compression/encryption stubs).
- Diagrams: class + object chain. Exercises: reorder decorators; explain.
- Related: PAT-26, PAT-13 · Status: NS · NR · NV

### PAT-10 — Facade

- Route `/patterns/facade/` · B · Prereqs: PAT-00 · Batch P5-B7
- Objectives: simplify a subsystem behind a focused interface without
  hiding necessary control.
- Examples: `patterns/facade/home-theater`.
- Diagrams: component. Exercises: decide facade scope.
- Related: ARC-02, PAT-06 · Status: NS · NR · NV

### PAT-11 — Flyweight

- Route `/patterns/flyweight/` · A · Prereqs: PAT-00, CPP-12 · Batch P5-B9
- Objectives: share intrinsic state; separate extrinsic state; lifetime
  of the shared pool; when memory savings are unproven.
- Examples: `patterns/flyweight/glyph-cache`.
- Diagrams: class. Exercises: identify intrinsic vs extrinsic state.
- Related: ADV-11, PAT-32 · Status: NS · NR · NV

### PAT-12 — Proxy

- Route `/patterns/proxy/` · I · Prereqs: PAT-00 · Batch P5-B9
- Objectives: control access (lazy, protection, caching proxy);
  difference from decorator; lifetime of real subject.
- Examples: `patterns/proxy/lazy-image`.
- Diagrams: class + sequence. Exercises: add access checks.
- Related: PAT-26, ADV-10 · Status: NS · NR · NV

**Behavioral**

### PAT-13 — Chain of Responsibility

- Route `/patterns/chain-of-responsibility/` · I · Prereqs: PAT-00 · Batch P5-B10
- Objectives: pass requests along handlers; vector-of-handlers
  alternative; guaranteed handling.
- Examples: `patterns/chain/support-escalation`.
- Diagrams: sequence. Exercises: handle an unhandled request.
- Related: PAT-09, CS-04 · Status: NS · NR · NV

### PAT-14 — Command

- Route `/patterns/command/` · I · Prereqs: PAT-00, CPP-07 · Batch P5-B2
- Objectives: encapsulate requests as objects; undo/redo; queueing;
  `std::function` as a lightweight alternative.
- Examples: `patterns/command/text-editor-undo`.
- Diagrams: class + sequence. Exercises: add redo.
- Related: PAT-18, CS-13 · Status: NS · NR · NV

### PAT-15 — Interpreter

- Route `/patterns/interpreter/` · A · Prereqs: PAT-08 · Batch P5-B11
- Objectives: represent a small grammar as a class tree; limits vs a
  parser or table-driven approach.
- Examples: `patterns/interpreter/boolean-rules`.
- Diagrams: class + expression tree. Exercises: add an operator.
- Related: PAT-08, PAT-23 · Status: NS · NR · NV

### PAT-16 — Iterator

- Route `/patterns/iterator/` · I · Prereqs: CPP-12, CPP-13 · Batch P5-B10
- Objectives: traverse without exposing representation; standard
  iterator conventions and ranges; invalidation.
- Examples: `patterns/iterator/ring-buffer`.
- Diagrams: class. Exercises: make the type usable in range-for.
- Related: PAT-08 · Status: NS · NR · NV

### PAT-17 — Mediator

- Route `/patterns/mediator/` · I · Prereqs: CPP-07 (PAT-19 is related, not a prerequisite: it comes later; P10-F2) · Batch P5-B3
- Objectives: centralize interaction between colleagues; avoid god mediator.
- Examples: `patterns/mediator/chat-room`.
- Diagrams: component + sequence. Exercises: add a colleague.
- Related: PAT-28 · Status: NS · NR · NV

### PAT-18 — Memento

- Route `/patterns/memento/` · I · Prereqs: PAT-14 · Batch P5-B11
- Objectives: capture and restore state without breaking encapsulation;
  memory cost; value-type snapshots.
- Examples: `patterns/memento/editor-snapshots`.
- Diagrams: class + sequence. Exercises: limit history size.
- Related: PAT-14, CS-13 · Status: NS · NR · NV

### PAT-19 — Observer

- Route `/patterns/observer/` · I · Prereqs: PAT-00, CPP-07 · Batch P5-B3
- Objectives: notify dependents; subscription lifetime and unsubscribe
  (RAII subscription handle); re-entrancy; no casual threading.
- Examples: `patterns/observer/stock-ticker`; flawed: dangling observer.
- Diagrams: class + sequence. Exercises: fix unsubscribe-during-notify.
- Related: PAT-28, ARC-07, CS-06 · Status: NS · NR · NV

### PAT-20 — State

- Route `/patterns/state/` · I · Prereqs: MOD-10, PAT-00 · Batch P5-B2
- Objectives: state-dependent behaviour via state objects; compare with
  `enum`+switch and `std::variant`.
- Examples: `patterns/state/document-workflow`.
- Diagrams: state + class. Exercises: add a state; compare approaches.
- Related: PAT-27, ADV-04, CS-02 · Status: NS · NR · NV

### PAT-21 — Strategy

- Route `/patterns/strategy/` · B · Prereqs: PAT-00, CPP-13 · Batch P5-B1
- Objectives: interchangeable algorithms via interface, `std::function`,
  or template parameter; choosing between them.
- Examples: `patterns/strategy/ticket-assignment` (three forms; renamed
  from `shipping-pricing` in P5-B1 because PRN-04 already uses shipping
  cost as its running example).
- Diagrams: class. Exercises: add a strategy; pick a form.
- Related: PAT-27, CS-05 · Status: NS · NR · NV

### PAT-22 — Template Method

- Route `/patterns/template-method/` · I · Prereqs: CPP-10, PAT-21 · Batch P5-B1
- Objectives: fixed algorithm skeleton with overridable steps;
  non-virtual interface idiom; fragility of inheritance.
- Examples: `patterns/template-method/data-import`.
- Diagrams: class + sequence. Exercises: convert to Strategy; compare.
- Related: PAT-27 · Status: NS · NR · NV

### PAT-23 — Visitor

- Route `/patterns/visitor/` · A · Prereqs: PAT-08, CPP-13 · Batch P5-B12
- Objectives: double dispatch; extensibility trade-off (easy new
  operations, hard new types); `std::variant` + `std::visit` alternative.
- Examples: `patterns/visitor/expression-tree` (classic and variant forms).
- Diagrams: class + sequence. Exercises: add a node type; count changes.
- Related: PAT-08, PAT-15 · Status: NS · NR · NV

**Comparisons**

### PAT-24 — Factory Method vs Abstract Factory vs Builder

- Route `/patterns/compare-creational/` · I · Prereqs: PAT-01 – PAT-03 · Batch P5-B13
- Objectives: choose among creational patterns and plain constructors.
- Examples: reuse earlier examples. Diagrams: comparison table + small class outlines.
- Exercises: pick a creation approach for 4 scenarios.
- Related: PAT-30 · Status: NS · NR · n/a

### PAT-25 — Adapter vs Bridge

- Route `/patterns/compare-adapter-bridge/` · A · Prereqs: PAT-06, PAT-07 · Batch P5-B13
- Objectives: retrofit vs up-front separation. Examples: reuse.
- Diagrams: paired class outlines. Exercises: classify 3 designs.
- Related: PAT-31 · Status: NS · NR · n/a

### PAT-26 — Decorator vs Proxy

- Route `/patterns/compare-decorator-proxy/` · I · Prereqs: PAT-09, PAT-12 · Batch P5-B13
- Objectives: added behaviour vs controlled access; who creates the wrapped object.
- Examples: reuse. Diagrams: paired class outlines. Exercises: classify 3 wrappers.
- Related: PAT-13 · Status: NS · NR · n/a

### PAT-27 — Strategy vs State vs Template Method

- Route `/patterns/compare-strategy-state-template/` · I · Prereqs: PAT-20 – PAT-22 · Batch P5-B14
- Objectives: who chooses the variation and when it changes; inheritance vs composition.
- Examples: one problem solved three ways (`patterns/compare/billing-modes`).
- Diagrams: three class outlines. Exercises: choose for 4 scenarios.
- Related: PAT-29 · Status: NS · NR · NV

### PAT-28 — Observer vs Mediator

- Route `/patterns/compare-observer-mediator/` · I · Prereqs: PAT-17, PAT-19 · Batch P5-B14
- Objectives: broadcast dependency vs coordinated interaction; event bus pitfalls.
- Examples: reuse. Diagrams: paired sequence diagrams. Exercises: pick for 3 UIs.
- Related: ARC-07 · Status: NS · NR · n/a

### PAT-29 — Composition-based alternatives to inheritance-heavy patterns

- Route `/patterns/composition-alternatives/` · A · Prereqs: PAT-21, PAT-22, PRN-04 · Batch P5-B15
- Objectives: replace inheritance with `std::function`, `std::variant`,
  templates, or delegation; trade-offs.
- Examples: `patterns/alternatives/plugin-hooks`.
- Diagrams: before/after class. Exercises: refactor a hierarchy.
- Related: ADV-13, ADV-12 · Status: NS · NR · NV

### PAT-30 — Pattern or a simple function, value type, or standard facility?

- Route `/patterns/pattern-or-not/` · I · Prereqs: PAT-00, several GoF pages · Batch P5-B15
- Objectives: recognise when a lambda, free function, `std::optional`,
  `std::variant`, or standard algorithm replaces a pattern.
- Examples: `patterns/alternatives/simple-first` (pairs).
- Diagrams: none. Exercises: 6 pattern-or-not decisions.
- Related: PAT-34, PRC-07 · Status: NS · NR · NV

**Idioms and architectural patterns**

### PAT-31 — C++ idioms alongside patterns: RAII, PImpl, type erasure, policy-based design

- Route `/patterns/cpp-idioms/` · I · Prereqs: CPP-06, CPP-13 · Batch P5-B16
- Objectives: define each idiom and how it differs from a GoF pattern;
  pointer to depth pages (CPP-06, ADV-12, ADV-13, ADV-14).
- Examples: `patterns/idioms/overview` (small, one per idiom).
- Diagrams: idiom map. Exercises: match idioms to problems.
- Related: ADV-12 – ADV-14 · Status: NS · NR · NV

### PAT-32 — Null Object and Object Pool

- Route `/patterns/null-object-and-object-pool/` · I · Prereqs: PAT-00, CPP-07 · Batch P5-B16
- Objectives: Null Object vs `std::optional` and hidden failures; object
  pool only when allocation cost is measured to matter; pool ownership
  and return-on-destruction handles.
- Examples: `patterns/null-object/logger`, `patterns/object-pool/buffers`.
- Diagrams: class. Exercises: decide if a pool is justified.
- Related: ADV-11 · Status: NS · NR · NV

### PAT-33 — Architectural patterns are not GoF: DI, Repository, Unit of Work

- Route `/patterns/architectural-patterns/` · I · Prereqs: PRN-07, PRN-12 · Batch P5-B16
- Objectives: classify these correctly; short intro with links to ARC
  pages for depth.
- Examples: none (links to ARC-10, ARC-13). Diagrams: component.
- Exercises: classify techniques by level.
- Related: ARC-10, ARC-13 · Status: NS · NR · n/a

### PAT-34 — When patterns hurt: Singleton, shared mutable state, overengineering

- Route `/patterns/when-patterns-hurt/` · I · Prereqs: PAT-05, PRN-13 · Batch P5-B6
- Objectives: identify pattern overuse; global and shared mutable state
  costs (testing, concurrency, reasoning); simplify a pattern-heavy design.
- Examples: `patterns/overuse/pattern-soup` (before/after).
- Diagrams: before/after class. Exercises: simplify a design and justify.
- Related: PRN-13, TST-07 · Status: NS · NR · NV

## 7. Architecture, APIs, and component boundaries

Running application (P-002): "Course enrollment" (students enroll in
courses with capacity, waitlists, and notifications). Introduced in
ARC-01 and compared across selected styles, not rebuilt everywhere.

### ARC-01 — From classes to components

- Route `/architecture/` · I · Prereqs: PRN-12, REQ-07 · Batch P6-B1
- Objectives: what application architecture decides; module vs component;
  why distributed microservices are not the default LLD answer;
  introduce the running application.
- Examples: `architecture/enrollment/v0-single-module`.
- Diagrams: component. Exercises: identify module candidates.
- Related: ORI-02, ARC-15 · Status: NS · NR · NV

### ARC-02 — Layered architecture

- Route `/architecture/layered/` · I · Prereqs: ARC-01 · Batch P6-B1
- Objectives: presentation/application/domain/infrastructure layers;
  strict vs relaxed layering; anemic-domain risk.
- Examples: `architecture/enrollment/layered`.
- Diagrams: layer + dependency. Exercises: find a layer violation.
- Related: ARC-04, ARC-05 · Status: NS · NR · NV

### ARC-03 — Modular monolith

- Route `/architecture/modular-monolith/` · I · Prereqs: ARC-02 · Batch P6-B2
- Objectives: modules with explicit public interfaces; enforcing
  boundaries with CMake targets; inter-module communication.
- Examples: `architecture/enrollment/modules` (separate CMake targets).
- Diagrams: component dependency. Exercises: split a module boundary.
- Related: ARC-08 · Status: NS · NR · NV

### ARC-04 — Hexagonal (ports and adapters)

- Route `/architecture/hexagonal/` · I · Prereqs: ARC-02, PRN-12, PAT-06 · Batch P6-B2
- Objectives: driving and driven ports; adapters; testing the core with
  in-memory adapters.
- Examples: `architecture/enrollment/hexagonal`.
- Diagrams: hexagon component diagram. Exercises: add a CLI adapter.
- Related: ARC-05, TST-02 · Status: NS · NR · NV

### ARC-05 — Clean architecture concepts

- Route `/architecture/clean-architecture/` · A · Prereqs: ARC-04 · Batch P6-B3
- Objectives: dependency rule; use-case interactors; relation to
  hexagonal; when the ceremony is not worth it.
- Examples: reuse hexagonal example with use-case classes.
- Diagrams: concentric dependency diagram. Exercises: judge fit for 3 apps.
- Related: ARC-15 · Status: NS · NR · NV

### ARC-06 — MVC, MVP, and MVVM

- Route `/architecture/mvc-mvp-mvvm/` · I · Prereqs: ARC-02, PAT-19 · Batch P6-B6
- Objectives: UI-separation patterns; where each fits (desktop/
  embedded/terminal UIs); testability of presenters/view models.
- Examples: `architecture/ui/terminal-mvp` (console UI).
- Diagrams: three component diagrams. Exercises: test a presenter.
- Related: PAT-19 · Status: NS · NR · NV

### ARC-07 — Event-driven application components

- Route `/architecture/event-driven/` · A · Prereqs: PAT-19, PAT-28 · Batch P6-B6
- Objectives: in-process domain events; synchronous vs queued dispatch;
  ordering, failure, and debugging costs.
- Examples: `architecture/enrollment/events`.
- Diagrams: sequence. Exercises: handle a failing subscriber.
- Related: ADV-08, ADV-09 · Status: NS · NR · NV

### ARC-08 — Plugin architecture

- Route `/architecture/plugins/` · A · Prereqs: ARC-03, ADV-14 (forward link; basics on page) · Batch P6-B7
- Objectives: registration, discovery, versioned plugin interfaces; static
  registration vs dynamic loading (described; static in examples).
- Examples: `architecture/plugins/report-plugins` (static registry).
- Diagrams: component. Exercises: version a plugin interface.
- Related: ADV-14 · Status: NS · NR · NV

### ARC-09 — DDD building blocks

- Route `/architecture/ddd-building-blocks/` · I · Prereqs: MOD-02, MOD-06 · Batch P6-B4
- Objectives: aggregates and consistency boundaries; entities, value
  objects, domain services, domain events; bounded context (intro).
- Examples: `architecture/enrollment/aggregate`.
- Diagrams: class with aggregate boundary. Exercises: choose aggregate roots.
- Related: ARC-10, ARC-14 · Status: NS · NR · NV

### ARC-10 — Repository and Unit of Work

- Route `/architecture/repository-and-unit-of-work/` · I · Prereqs: ARC-09, PRN-12 · Batch P6-B4
- Objectives: collection-like persistence interface; in-memory and
  file-backed implementations; Unit of Work for tracking changes; costs.
- Examples: `architecture/enrollment/repository`.
- Diagrams: class + sequence. Exercises: add a query without leaking storage.
- Related: ARC-14, PAT-33 · Status: NS · NR · NV

### ARC-11 — DTOs, domain objects, and persistence records

- Route `/architecture/dtos-and-domain-objects/` · I · Prereqs: ARC-10 · Batch P6-B5
- Objectives: separate shapes per boundary; mapping costs; when one type is enough.
- Examples: `architecture/enrollment/mapping`.
- Diagrams: data-flow. Exercises: decide whether to add a DTO.
- Related: ARC-12 · Status: NS · NR · NV

### ARC-12 — API contracts and validation placement

- Route `/architecture/api-contracts-and-validation/` · I · Prereqs: CPP-14, ARC-11 · Batch P6-B5
- Objectives: syntactic vs semantic validation; validate at boundary,
  enforce invariants in domain; error reporting contracts.
- Examples: `architecture/enrollment/validation`.
- Diagrams: sequence with validation points. Exercises: place 6 checks.
- Related: ADV-03, ADV-16 · Status: NS · NR · NV

### ARC-13 — Dependency injection and composition roots

- Route `/architecture/composition-root/` · I · Prereqs: PRN-07, ARC-04 · Batch P6-B3
- Objectives: wire the object graph in `main`; ownership of injected
  objects; avoiding service locators.
- Examples: `architecture/enrollment/composition-root`.
- Diagrams: ownership graph. Exercises: find a hidden dependency.
- Related: PAT-05, ADV-01 · Status: NS · NR · NV

### ARC-14 — Transaction and persistence boundaries

- Route `/architecture/transaction-boundaries/` · A · Prereqs: ARC-10, ADV-02 (basics on page) · Batch P6-B5
- Objectives: who begins/commits/rolls back; one aggregate per
  transaction guideline; failure atomicity across steps.
- Examples: `architecture/enrollment/transactions` (in-memory store).
- Diagrams: sequence with commit/rollback. Exercises: assign transaction ownership.
- Related: ADV-02, ADV-09 · Status: NS · NR · NV

### ARC-15 — Choosing an architecture from requirements

- Route `/architecture/choosing/` · I · Prereqs: ARC-01 – ARC-14 · Batch P6-B7
- Objectives: map requirements to architectural choices; justify each
  added layer; record decisions (ADR-style).
- Examples: none. Diagrams: decision table.
- Exercises: choose architecture for 3 requirement sets.
- Related: CS-00 · Status: NS · NR · n/a

## 8. Advanced C++ and application design

### ADV-01 — Ownership graphs and lifetime design

- Route `/advanced/ownership-graphs/` · A · Prereqs: CPP-07, MOD-05 · Batch P7-B1
- Objectives: draw and analyse ownership graphs; parent/child and
  back-references; borrowing rules; avoiding cycles.
- Examples: `advanced/ownership/document-model`.
- Diagrams: ownership graph. Exercises: find a lifetime bug.
- Related: ARC-13, PAT-08 · Status: NS · NR · NV

### ADV-02 — Exception safety and failure atomicity

- Route `/advanced/exception-safety/` · A · Prereqs: CPP-14, CPP-08 · Batch P7-B1
- Objectives: basic/strong/nothrow guarantees; copy-and-swap; commit/
  rollback ordering; `noexcept` correctness.
- Examples: `advanced/exception-safety/inventory-transfer`.
- Diagrams: state before/after failure. Exercises: upgrade to strong guarantee.
- Related: ARC-14 · Status: NS · NR · NV

### ADV-03 — Strong types and API contracts

- Route `/advanced/strong-types/` · A · Prereqs: MOD-03, CPP-13 · Batch P7-B2
- Objectives: wrap primitives (IDs, money, units); make misuse
  uncompilable; documenting contracts.
- Examples: `advanced/strong-types/money-and-ids`.
- Diagrams: none. Exercises: eliminate a parameter-swap bug.
- Related: CS-08, CS-09 · Status: NS · NR · NV

### ADV-04 — State machines and invalid-state prevention

- Route `/advanced/state-machines/` · A · Prereqs: MOD-10, PAT-20 · Batch P7-B2
- Objectives: make invalid states unrepresentable with `std::variant`;
  transition tables; testing transitions exhaustively.
- Examples: `advanced/state/connection-lifecycle`.
- Diagrams: state. Exercises: remove an impossible state.
- Related: CS-02, CS-07, CS-12 · Status: NS · NR · NV

Concurrency pages are framed by the three questions a design must answer
(D-014): **correctness** (shared state stays consistent: ADV-05, ADV-06),
**coordination** (threads wait for and hand work to each other: ADV-07),
and **scarcity** (limited resources are shared fairly and bounded:
ADV-08, including `std::counting_semaphore` and resource pools).

### ADV-05 — Thread safety and synchronization

- Route `/advanced/thread-safety/` · A · Prereqs: CPP-06, REQ-07 · Batch P7-B3
- Objectives: data races and why they are UB; `mutex`, `scoped_lock`,
  `condition_variable`, atomics (basic); thread-safety contracts on types.
- Examples: `advanced/concurrency/counter` (TSan); flawed: racy counter.
- Diagrams: sequence of interleavings. Exercises: document a thread-safety contract.
- Related: ADV-06, TST-04 · Status: NS · NR · NV

### ADV-06 — Deadlocks and lock ordering

- Route `/advanced/deadlocks/` · A · Prereqs: ADV-05 · Batch P7-B3
- Objectives: deadlock conditions; lock ordering; `std::scoped_lock` for
  multiple mutexes; avoid calling unknown code under a lock.
- Examples: `advanced/concurrency/account-transfer`; flawed: lock-order
  deadlock (not executed in tests).
- Diagrams: lock-order graph. Exercises: fix a lock ordering.
- Related: CS-10 · Status: NS · NR · NV

### ADV-07 — Asynchronous work, cancellation, and shutdown

- Route `/advanced/async-cancellation-shutdown/` · A · Prereqs: ADV-05 · Batch P7-B4
- Objectives: `std::jthread` and `std::stop_token`; futures; graceful
  shutdown ordering; joining vs detaching.
- Examples: `advanced/concurrency/worker-pool`.
- Diagrams: sequence for shutdown. Exercises: fix a shutdown race.
- Related: CS-11 · Status: NS · NR · NV

### ADV-08 — Backpressure and bounded queues

- Route `/advanced/backpressure/` · A · Prereqs: ADV-07 · Batch P7-B4
- Objectives: bounded blocking queue; block vs drop vs reject policies;
  producer/consumer contracts; limiting concurrent use of a scarce resource
  (`std::counting_semaphore`, a fixed pool).
- Examples: `advanced/concurrency/bounded-queue`.
- Diagrams: component + sequence. Exercises: choose a policy per scenario.
- Related: CS-04, CS-06, CS-11 · Status: NS · NR · NV

### ADV-09 — Idempotency, retries, and duplicate handling

- Route `/advanced/idempotency-and-retries/` · A · Prereqs: REQ-07, CPP-14 · Batch P7-B5
- Objectives: idempotency keys; retry with backoff (deterministic clock
  in tests); deduplication; when retrying is unsafe.
- Examples: `advanced/reliability/idempotent-payments` (stubbed).
- Diagrams: sequence with retry. Exercises: make an operation idempotent.
- Related: CS-06, CS-08, CS-10 · Status: NS · NR · NV

### ADV-10 — Cache policies and invalidation

- Route `/advanced/caching/` · A · Prereqs: CPP-12, PAT-12 · Batch P7-B5
- Objectives: read-through/write-through/write-behind; TTL; LRU/LFU
  overview; invalidation strategies; stale-data risks.
- Examples: `advanced/caching/ttl-cache`.
- Diagrams: sequence. Exercises: choose invalidation for a scenario.
- Related: CS-05 · Status: NS · NR · NV

### ADV-11 — Performance: allocation, locality, data-oriented trade-offs

- Route `/advanced/performance/` · A · Prereqs: CPP-12 · Batch P7-B6
- Objectives: allocation costs; contiguous memory and cache locality;
  array-of-structs vs struct-of-arrays; measure before optimizing (no
  fabricated numbers; show how to measure).
- Examples: `advanced/performance/particles` (both layouts; no claimed results).
- Diagrams: memory layout. Exercises: identify allocation hotspots.
- Related: PAT-11, PAT-32 · Status: NS · NR · NV

### ADV-12 — Generic programming: templates, concepts, and policies

- Route `/advanced/generic-programming/` · A · Prereqs: CPP-13 · Batch P7-B7
- Objectives: constrain templates with concepts; policy-based design;
  error messages, compile-time cost, and readability trade-offs.
- Examples: `advanced/generic/policy-logger`.
- Diagrams: none. Exercises: add a concept constraint.
- Related: PAT-31, ADV-13 · Status: NS · NR · NV

### ADV-13 — Type erasure

- Route `/advanced/type-erasure/` · A · Prereqs: ADV-12, CPP-10 · Batch P7-B7
- Objectives: value-semantic polymorphism; `std::function` and
  `std::any` as examples; hand-written type erasure; costs.
- Examples: `advanced/type-erasure/drawable`.
- Diagrams: class (concept/model). Exercises: compare with inheritance.
- Related: PAT-29 · Status: NS · NR · NV

### ADV-14 — PImpl, ABI, versioning, and compatibility

- Route `/advanced/pimpl-abi-versioning/` · A · Prereqs: CPP-09, CPP-15 · Batch P7-B8
- Objectives: PImpl for compile firewalls and ABI stability; what breaks
  ABI; source vs binary compatibility; versioning and deprecation;
  extensibility points.
- Examples: `advanced/abi/pimpl-widget`.
- Diagrams: component. Exercises: classify changes as ABI-breaking or not.
- Related: PAT-07, ARC-08 · Status: NS · NR · NV

### ADV-15 — Observability

- Route `/advanced/observability/` · A · Prereqs: ARC-04 · Batch P7-B9
- Objectives: logs, metrics, traces at component level; injectable
  observability seams; avoiding logging-driven coupling.
- Examples: `advanced/observability/instrumented-service`.
- Diagrams: component. Exercises: add a metric seam.
- Related: CS-04 · Status: NS · NR · NV

### ADV-16 — Security-sensitive boundaries

- Route `/advanced/security-boundaries/` · A · Prereqs: ARC-12 · Batch P7-B9
- Objectives: trust boundaries; input validation; least privilege in
  interfaces; secrets handling; safe failure; buffer and integer safety.
- Examples: `advanced/security/input-boundary`.
- Diagrams: trust-boundary diagram. Exercises: find boundary flaws.
- Related: CS-07 · Status: NS · NR · NV

## 9. Testing, refactoring, and design evolution

### TST-01 — Testing strategy: unit, integration, and contract tests

- Route `/testing/strategy/` · I · Prereqs: CPP-16, REQ-10 · Batch P7-B10
- Objectives: choose test levels; contract tests for interfaces with
  multiple implementations; deriving tests from acceptance criteria.
- Examples: `testing/strategy/repository-contract`.
- Diagrams: test-level map. Exercises: plan tests for a feature.
- Related: TST-02 · Status: NS · NR · NV

### TST-02 — Test doubles, seams, and designing for testability

- Route `/testing/test-doubles-and-seams/` · I · Prereqs: PRN-07, TST-01 · Batch P7-B10
- Objectives: stubs, fakes, mocks (hand-written), spies; link/
  template/interface seams; over-mocking risks.
- Examples: `testing/doubles/notification-fake`.
- Diagrams: component. Exercises: introduce a seam.
- Related: ARC-04 · Status: NS · NR · NV

### TST-03 — Property-based and table-driven tests

- Route `/testing/property-and-table-tests/` · A · Prereqs: TST-01 · Batch P7-B11
- Objectives: table-driven tests; simple generated-input property checks
  with a fixed seed; invariants as properties.
- Examples: `testing/properties/split-money`.
- Diagrams: none. Exercises: state a property for an algorithm.
- Related: CS-09 · Status: NS · NR · NV

### TST-04 — Testing concurrent code and its limits

- Route `/testing/concurrency-testing/` · A · Prereqs: ADV-05 – ADV-08 · Batch P7-B11
- Objectives: deterministic designs for testability; stress tests;
  ThreadSanitizer; why passing tests do not prove correctness.
- Examples: `testing/concurrency/bounded-queue-tests` (TSan).
- Diagrams: none. Exercises: make a concurrent test deterministic.
- Related: CS-10, CS-11 · Status: NS · NR · NV

### TST-05 — Refactoring safely in small steps

- Route `/testing/refactoring/` · I · Prereqs: TST-01, PRN-14 · Batch P7-B12
- Objectives: characterization tests; common refactorings (extract
  function/class, introduce parameter object, replace conditional with
  polymorphism and back); keep behaviour.
- Examples: `testing/refactoring/legacy-pricing` (stepwise).
- Diagrams: before/after. Exercises: plan refactoring steps.
- Related: TST-06 · Status: NS · NR · NV

### TST-06 — Incremental design evolution

- Route `/testing/design-evolution/` · I · Prereqs: TST-05, REQ-09 · Batch P7-B12
- Objectives: evolve a design across 3 requirement changes; decide when
  to refactor vs rewrite; protect public interfaces.
- Examples: `testing/evolution/parking-fee-v1-v3`.
- Diagrams: before/after per change. Exercises: plan the next change.
- Related: CS-00 · Status: NS · NR · NV

### TST-07 — Anti-patterns, design smells, and design debt

- Route `/testing/anti-patterns-and-debt/` · I · Prereqs: TST-05, PAT-34 · Batch P7-B12
- Objectives: catalogue of smells (god class, feature envy, shotgun
  surgery, primitive obsession, etc.) with C++ examples; tracking and
  paying down design debt.
- Examples: `testing/smells/catalog` (small flawed + fixed pairs).
- Diagrams: none. Exercises: name the smell (links PRC-06).
- Related: PRC-06 · Status: NS · NR · NV

## 10. Practice and assessments

### PRC-01 — Practice hub

- Route `/practice/` · B · Prereqs: none · Batch P9-B1
- Objectives: explain the exercise types, local persistence, and reset.
- Examples/diagrams: none. Exercises: links only.
- Related: ORI-04 · Status: NS · NR · n/a

### PRC-02 — Concept quizzes: C++ foundations and modeling

- Route `/practice/quiz-cpp-and-modeling/` · B–I · Prereqs: CPP, MOD sections · Batch P9-B1
- Objectives: check understanding; every option explained and linked.
- Exercises: ~20 questions (data-driven). Related: CPP-*, MOD-* · Status: NS · NR · n/a

### PRC-03 — Concept quizzes: requirements, principles, and patterns

- Route `/practice/quiz-requirements-principles-patterns/` · I · Prereqs: REQ, PRN, PAT · Batch P9-B2
- Exercises: ~24 questions. Related: REQ-*, PRN-*, PAT-* · Status: NS · NR · n/a

### PRC-04 — Concept quizzes: architecture, advanced design, and testing

- Route `/practice/quiz-architecture-advanced-testing/` · A · Prereqs: ARC, ADV, TST · Batch P9-B2
- Exercises: ~20 questions. Related: ARC-*, ADV-*, TST-* · Status: NS · NR · n/a

### PRC-05 — Requirement-discovery exercises

- Route `/practice/requirement-discovery/` · I · Prereqs: REQ section · Batch P9-B4
- Objectives: practise clarification questions, assumptions, acceptance
  criteria on 4 short prompts with model answers.
- Related: REQ-02, REQ-06 · Status: NS · NR · n/a

### PRC-06 — Identify the design smell

- Route `/practice/design-smells/` · I · Prereqs: TST-07 · Batch P9-B5
- Objectives: identify smells in 8 C++ snippets; propose refactoring.
- Examples: `practice/smells/*` (flawed, compiled). Related: TST-07 · Status: NS · NR · NV

### PRC-07 — Pattern or no pattern?

- Route `/practice/pattern-or-not/` · I · Prereqs: PAT-30 · Batch P9-B5
- Objectives: 8 scenarios; multiple justified answers accepted.
- Related: PAT-30, PAT-34 · Status: NS · NR · n/a

### PRC-08 — C++ refactoring exercises

- Route `/practice/refactoring/` · I · Prereqs: TST-05 · Batch P9-B6
- Objectives: 4 refactoring tasks with starting code, tests, and
  reference solution.
- Examples: `practice/refactoring/*` (start and solution, verified).
- Related: TST-05, PRN-14 · Status: NS · NR · NV

### PRC-09 — Walkthrough: coffee-shop ordering kiosk

- Route `/practice/walkthrough-coffee-kiosk/` · I · Prereqs: REQ-11, PRN section · Batch P9-B3
- Objectives: progressive reveal: problem → questions → requirement
  choices → consequences → candidate designs → chosen design → tests.
- Examples: `practice/walkthroughs/coffee-kiosk`. Diagrams: class, sequence.
- Related: REQ-11 · Status: NS · NR · NV

### PRC-10 — Walkthrough: in-process rate limiter

- Route `/practice/walkthrough-rate-limiter/` · A · Prereqs: ADV-05, ADV-09 · Batch P9-B4
- Objectives: as PRC-09, including concurrency and clock injection.
- Examples: `practice/walkthroughs/rate-limiter` (TSan). Diagrams: entity sketch, class outlines, state.
- Related: ADV-05 · Status: NS · NR · NV

### PRC-11 — Design-readiness checklist

- Route `/practice/design-readiness/` · I · Prereqs: none (recommended before and after case studies) · Batch P9-B6
- Objectives: self-assess against the workflow; links to weak areas.
- Related: ORI-04, CS-00 · Status: NS · NR · n/a

## 11. End-to-end case studies (final section)

Every study follows the case-study template (content-standard §4),
stubs external services, and includes a traceability table. Examples
live under `examples/case-studies/<slug>/` with step folders
(`step-1`, `step-2`, …) and tests. Batch `a` = design narrative, `b` =
implementation, tests, evolution (technical-plan §11, Phase 8).

### CS-00 — How to approach a case study

- Route `/case-studies/` · I · Prereqs: REQ-11, ARC-15 · Batch P8-B0
- Objectives: apply the workflow under time limits; interview
  communication strategy; how to read the studies.
- Diagrams: workflow with time boxes. Exercises: none.
- Related: ORI-03, PRC-11 · Status: NS · NR · n/a

### CS-01 — Parking lot

- Route `/case-studies/parking-lot/` · I · Prereqs: CS-00, PAT-21 · Batch P8-B1a/b
- Focus: spot allocation, vehicle/spot compatibility, fee strategies,
  ticket lifecycle; resisting over-modeling.
- Diagrams: class, sequence (entry/exit), state (ticket).
- Changes: multiple floors; EV charging. Related: TST-06 · Status: NS · NR · NV

### CS-02 — Vending machine

- Route `/case-studies/vending-machine/` · I · Prereqs: PAT-20, ADV-04 · Batch P8-B2a/b
- Focus: state handling, inventory, change-making, cancellation.
- Diagrams: state, class, sequence. Changes: card payment (stubbed).
- Related: PAT-27 · Status: NS · NR · NV

### CS-03 — Library management

- Route `/case-studies/library-management/` · I · Prereqs: ARC-10, MOD-05 · Batch P8-B3a/b
- Focus: entities vs copies, loans, holds, fines; repository boundary.
- Diagrams: entity sketch, class outlines, trace, state (copy status). Changes: reservations queue.
- Related: ARC-09 · Status: NS · NR · NV

### CS-04 — Logging framework

- Route `/case-studies/logging-framework/` · I · Prereqs: PAT-09, PAT-13, ADV-08 · Batch P8-B4a/b
- Focus: loggers, levels, formatters, sinks, filtering; async sink with
  bounded queue and shutdown flush; avoiding global singletons.
- Diagrams: class, sequence. Changes: structured fields; rotating file sink.
- Related: ADV-15, PAT-05 · Status: NS · NR · NV

### CS-05 — Cache with eviction policies

- Route `/case-studies/cache-eviction/` · A · Prereqs: ADV-10, PAT-21, CPP-12 · Batch P8-B5a/b
- Focus: LRU/LFU/FIFO policies as strategies, O(1) LRU, capacity
  invariants, optional thread safety.
- Diagrams: class, data-structure diagram. Changes: TTL; thread-safe wrapper.
- Related: ADV-12 · Status: NS · NR · NV

### CS-06 — Notification service

- Route `/case-studies/notification-service/` · I · Prereqs: PAT-06, PAT-19, ADV-09 · Batch P8-B6a/b
- Focus: channels via adapters (stubbed email/SMS/push), templates,
  preferences, retries and idempotency.
- Diagrams: component, sequence. Changes: rate limiting; quiet hours.
- Related: ARC-07 · Status: NS · NR · NV

### CS-07 — ATM workflow

- Route `/case-studies/atm/` · A · Prereqs: ADV-04, ADV-16, ARC-14 · Batch P8-B7a/b
- Focus: session state machine, stubbed bank interface, cash dispenser
  failure, transaction atomicity; educational, not a banking system.
- Diagrams: state, sequence, class. Changes: daily limits; deposit flow.
- Related: ADV-02 · Status: NS · NR · NV

### CS-08 — Shopping cart and checkout

- Route `/case-studies/shopping-cart/` · I · Prereqs: ADV-03, ARC-12, ADV-09 · Batch P8-B8a/b
- Focus: cart lines, pricing/discount rules, money type, checkout with
  stubbed payment, inventory reservation, idempotent submission.
- Diagrams: entity sketch, class outlines, trace, state (order). Changes: coupons stacking rules.
- Related: PAT-21, PRN-09 · Status: NS · NR · NV

### CS-09 — Expense-sharing application

- Route `/case-studies/expense-sharing/` · I · Prereqs: ADV-03, TST-03 · Batch P8-B9a/b
- Focus: split strategies (equal, exact, percentage), rounding rules,
  balance simplification, invariants (sums balance).
- Diagrams: class, sequence. Changes: multi-currency (fixed rates).
- Related: PAT-21 · Status: NS · NR · NV

### CS-10 — Booking / ticket reservation

- Route `/case-studies/ticket-reservation/` · A · Prereqs: ADV-06, ADV-09, ARC-14 · Batch P8-B10a/b
- Focus: seat holds with expiry, concurrent booking without double
  allocation, idempotent confirmation, stubbed payment.
- Diagrams: state (seat), sequence, class. Changes: group bookings.
- Related: TST-04 · Status: NS · NR · NV

### CS-11 — Task scheduler

- Route `/case-studies/task-scheduler/` · A · Prereqs: ADV-07, ADV-08 · Batch P8-B11a/b
- Focus: delayed and periodic tasks, priority queue, worker threads,
  cancellation, shutdown, injected clock for tests.
- Diagrams: entity sketch, class outlines, trace, state (task). Changes: retries; dependencies between tasks.
- Related: TST-04 · Status: NS · NR · NV

### CS-12 — Elevator system

- Route `/case-studies/elevator/` · A · Prereqs: ADV-04, PAT-21 · Batch P8-B12a/b
- Focus: elevator state machine, request dispatching strategies,
  discrete-time simulation for determinism.
- Diagrams: state, class, sequence. Changes: express elevators; maintenance mode.
- Related: PAT-20 · Status: NS · NR · NV

### CS-13 — Chess

- Route `/case-studies/chess/` · A · Prereqs: PAT-14, PAT-18, ADV-04 · Batch P8-B13a/b
- Focus: board and piece modeling (variant vs hierarchy trade-off),
  move generation and validation, check/checkmate, undo via commands.
- Diagrams: entity sketch, class outlines, trace, state (game). Changes: clocks; PGN export.
- Related: PAT-23 · Status: NS · NR · NV

### CS-15 — Connect Four

- Route `/case-studies/connect-four/` · B · Prereqs: CS-00, MOD-11 · Batch P8-B15a/b (D-014)
- Focus: the delivery framework end to end on a small problem: board,
  game state as an `enum` with the winner, validating a move before
  changing state, win detection with direction vectors, a verification
  trace. Changes: board size; undo (command history); computer opponent.
- Diagrams: entity sketch, class outlines, state (game).
- Related: CS-13, PAT-14 · Status: NS · NR · NV

### CS-16 — Parcel locker

- Route `/case-studies/parcel-locker/` · I · Prereqs: CS-00, MOD-11, ADV-04 · Batch P8-B16a/b (D-014)
- Focus: lockers of several sizes, assigning the smallest free one,
  pickup codes (generated, single use, expiring), courier vs customer
  operations, expired parcels. Changes: size upgrade when full;
  notifications (Observer).
- Diagrams: entity sketch, class outlines, state (compartment, parcel).
- Related: CS-01, PAT-19 · Status: NS · NR · NV

### CS-17 — In-memory file system

- Route `/case-studies/file-system/` · I · Prereqs: CS-00, PAT-08 · Batch P8-B17a/b (D-014)
- Focus: files and directories (Composite vs a single node type with a
  variant), path resolution, `mkdir`/`ls`/`write`/`read`/`mv`/`rm`,
  ownership as a tree of `unique_ptr`, invalid paths. Changes: sizes and
  quotas; search by name (Visitor or a plain recursive function).
- Diagrams: entity sketch, class outlines, trace of path resolution.
- Related: PAT-08, PAT-23 · Status: NS · NR · NV

### CS-18 — Inventory management

- Route `/case-studies/inventory/` · I · Prereqs: CS-00, ADV-05 · Batch P8-B18a/b (D-014)
- Focus: products, stock per warehouse, reservations vs committed stock,
  no negative stock, low-stock alerts, concurrent orders for the last
  item. Changes: transfers between warehouses; batch expiry dates.
- Diagrams: entity sketch, class outlines, state (reservation).
- Related: CS-08, ADV-05, PAT-19 · Status: NS · NR · NV

### CS-14 — Case-study extension challenges

- Route `/case-studies/extensions/` · A · Prereqs: CS-01 – CS-13 (CS-15 – CS-18 are related: they come later; P10-F2) · Batch P9-B7
- Objectives: one extension per study with hints and evaluation
  criteria (multiple valid designs).
- Related: PRC-11 · Status: NS · NR · n/a

## Supporting pages

### SUP-00 — Home

- Route `/` · Batch P1-B2 (minimal), revised P2 and P10
- Site entry point; links to orientation once content exists. Excluded
  from search.

### SUP-01 — Glossary

- Route `/glossary/` · Batch P2-B6 (terms added by each content batch)
- Data-driven entries: term, short definition, defining page, related.

### SUP-02 — About, sources, and provenance

- Route `/about/` · Batch P2-B6 (updated P10)
- Purpose, standard used, validation labels explained, provenance policy,
  limitations.

### SUP-03 — My progress and bookmarks

- Route `/my-progress/` · Batch P2-B7
- Local-only progress and bookmarks with reset and persistence notice.
  Excluded from search.

---

## Requirement coverage map

Master-prompt requirements → pages or features.

| Master requirement | Covered by |
|---|---|
| Repeatable workflow (problem → evolution) | ORI-03, REQ-01, REQ-11, CS-00, all CS |
| LLD vs architecture vs HLD | ORI-02, ARC-01 |
| Bounded curriculum statement | ORI-01, SUP-02 |
| Classes, objects, access, ctors, dtors | CPP-01, CPP-02 |
| Value/reference semantics | CPP-03 |
| const correctness | CPP-04 |
| References, pointers, ownership | CPP-05 |
| RAII | CPP-06 |
| unique/shared/weak_ptr | CPP-07 |
| Copy/move, Rule of Zero/Five | CPP-08, CPP-09 |
| Inheritance, virtual, interfaces, virtual dtors | CPP-10 |
| Composition vs inheritance | CPP-11, PRN-04 |
| Containers and complexity | CPP-12 |
| Templates; runtime vs compile-time polymorphism | CPP-13 |
| Exceptions, error values, failure contracts | CPP-14 |
| Build and testing basics | CPP-15, CPP-16 |
| Consistent standard; later-standard labels | D-003, ORI-05, `later-standard` callout |
| Classes vs objects; responsibilities, collaborations | MOD-01 |
| Entities, value objects, services | MOD-02 |
| Identity and equality | MOD-03 |
| Association/aggregation/composition/inheritance/dependency | MOD-04 |
| Multiplicity and lifecycle | MOD-05 |
| Invariants and encapsulation | MOD-06 |
| Use cases (modeling) | REQ-06 (use-case diagrams) |
| Class outlines and entity sketches (D-014); UML class diagrams (taught in MOD-08, allowed elsewhere by D-017); traces, sequence and state diagrams | MOD-08, MOD-09, MOD-10 |
| Not every noun is a class | MOD-07 |
| Step-by-step method for finding classes, data members, and member functions | MOD-11, MOD-12 |
| Stakeholders, goals, scope, exclusions | REQ-03 |
| Functional / non-functional | REQ-04 |
| Clarification questions | REQ-02 |
| Assumptions vs confirmed | REQ-05 |
| Use cases, stories, acceptance criteria | REQ-06 |
| Scale; consistency/concurrency/latency/security/reliability | REQ-07 |
| Prioritization; changed/contradictory requirements | REQ-09 |
| Traceability | REQ-10, CS traceability tables |
| Invariants and failure scenarios (Phase 4) | REQ-08 |
| Encapsulation, abstraction, cohesion, coupling | PRN-01, PRN-02 |
| Separation of concerns | PRN-03 |
| Composition over inheritance; program to interfaces | PRN-04 |
| DRY, KISS, YAGNI | PRN-05 |
| Law of Demeter | PRN-06 |
| Dependency direction and DI | PRN-07, ARC-13 |
| SOLID | PRN-08 – PRN-12 |
| Cost of unnecessary abstraction | PRN-13, PAT-34 |
| Refactoring toward principles | PRN-14 |
| All 23 GoF patterns | PAT-01 – PAT-23 |
| Comparison pages (Phase 5 list) | PAT-24 – PAT-30 |
| RAII and PImpl | CPP-06, PAT-31, ADV-14 |
| Dependency injection | PRN-07, PAT-33, ARC-13 |
| Repository and Unit of Work | PAT-33, ARC-10 |
| Object pools when justified | PAT-32 |
| Type erasure, policy-based design | PAT-31, ADV-12, ADV-13 |
| Null Object with trade-offs | PAT-32 |
| Critique Singleton, shared mutable state, overengineering | PAT-05, PAT-34, PRN-13 |
| Layered | ARC-02 |
| Modular monolith | ARC-03 |
| Hexagonal | ARC-04 |
| Clean architecture | ARC-05 |
| MVC/MVP/MVVM | ARC-06 |
| Event-driven components | ARC-07 |
| Plugin architecture | ARC-08 |
| DDD building blocks | ARC-09 |
| Service and persistence boundaries; transactions | ARC-10, ARC-14 |
| DTOs vs domain objects | ARC-11 |
| Validation placement, API contracts | ARC-12, ADV-03 |
| Dependency inversion at boundaries | PRN-12, ARC-04 |
| Architecture selection from requirements | ARC-15 |
| Ownership graphs and lifetime | ADV-01 |
| Exception safety, failure atomicity | ADV-02 |
| Strong types, API contracts | ADV-03 |
| State machines, invalid-state prevention | ADV-04 |
| Concurrency, synchronization, deadlocks, thread safety | ADV-05, ADV-06 |
| Async, cancellation, shutdown, backpressure | ADV-07, ADV-08 |
| Idempotency and retries | ADV-09 |
| Cache policies and invalidation | ADV-10 |
| Performance, allocation, locality, DOD | ADV-11 |
| Generic programming, concepts, policies, type erasure | ADV-12, ADV-13 |
| ABI and PImpl; extensibility, versioning, compatibility | ADV-14 |
| Observability; security-sensitive boundaries | ADV-15, ADV-16 |
| Anti-patterns, refactoring, testability, design debt | TST-02, TST-05, TST-07 |
| Unit/integration/contract/property/concurrency testing | TST-01, TST-03, TST-04 |
| Test doubles and seams | TST-02 |
| Incremental evolution | TST-06 |
| Required article format | content-standard §2–3 |
| C++ example requirements | content-standard §5, technical-plan §6 |
| Diagram requirements | content-standard §6, Diagram component (P2-B3) |
| Responsive layout, sidebar, breadcrumbs, prev/next, TOC | P2-B1, P2-B2 |
| Search across titles, summaries, concepts, content; empty states | P2-B5 |
| Typography, code readability, copy-code | P2-B2 |
| Accessible icons, focus, reduced motion, themes | P2-B2, P-006 |
| Difficulty labels | frontmatter `difficulty`, P2-B1 |
| Glossary and cross-links | SUP-01, P2-B6, `related` frontmatter |
| Local progress and bookmarks | D-007, SUP-03, P2-B7 |
| Quizzes, exercises, walkthroughs | Exercise (P2-B2), Quiz/Walkthrough (P9), PRC-02 – PRC-10 |
| No login | D-007 |
| 13 core case studies | CS-01 – CS-13 |
| Further case studies (added after the core 13) | CS-15 – CS-18 |
| 18 case-study elements | content-standard §4 |
| Stubbed payment/banking; not production finance | content-standard §4, CS-07, CS-08 |
| Concept quizzes with explained options | PRC-02 – PRC-04 |
| Requirement-discovery exercises | PRC-05 |
| Design-smell exercises | PRC-06 |
| Pattern-vs-no-pattern | PRC-07, PAT-30 |
| Refactoring exercises | PRC-08 |
| Progressive walkthroughs | PRC-09, PRC-10 |
| Case-study extensions | CS-14 |
| Final design-readiness checklist | PRC-11 |
| Provenance field; no fabricated sources | frontmatter `provenance`, content-standard §8 |
| Definition of done; setup/maintenance/deploy docs | Phase 10 (technical-plan §11) |

## Size and trimming options

The curriculum has 161 curriculum pages (plus 4 supporting pages; 164
pages in the sidebar), above the rough 110–130 planning estimate. If a smaller site is preferred, the lowest-cost merges
are:
1. Merge PAT-24 – PAT-28 into two comparison pages (−3).
2. Merge PRC-02 – PRC-04 into one quiz hub with section filters (−2).
3. Merge ORI-04 into ORI-01 and ORI-05 into CPP-15 (−2).
4. Merge REQ-05 into REQ-02 and REQ-08 into REQ-06 (−2).
5. Merge ADV-15 and ADV-16 (−1), ADV-07 and ADV-08 (−1).

Merging reduces navigation granularity but not required content depth.
