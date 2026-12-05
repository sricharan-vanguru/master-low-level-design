# Content Standard

Applies to every published page. Templates are a checklist, not a
mandatory heading list: omit sections that would be irrelevant, but
never omit "when not to use", trade-offs, or the exercise without a
stated reason.

## 1. Voice and level

- Plain language first, precise terminology second. Define every
  specialized term on first use on the page and link it to the glossary.
- Assume basic programming knowledge, not prior OOP or design expertise.
- Separate the first explanation from advanced material with an
  `advanced` callout or an "Going deeper" section at the end.
- Prefer concrete examples to abstract definitions. One idea per
  paragraph. Short sentences.
- Explain why a design fits and when it does not. Never present a
  pattern or principle as universally correct.
- Distinguish LLD, application architecture, and high-level distributed
  design whenever a page touches the boundary.

### Difficulty labels

- **Beginner** — needs only orientation and earlier beginner pages.
- **Intermediate** — combines several concepts; assumes C++ foundations.
- **Advanced** — subtle ownership, concurrency, generic programming, ABI,
  or multi-component trade-offs.

## 2. Standard article template

1. Learning objectives and prerequisites (from frontmatter).
2. Plain-language explanation.
3. Concrete motivating problem.
4. Naive approach and its limitations.
5. Improved design, step by step. Where classes are designed, follow the
   class-design steps in §2a.
6. Diagrams (only where they clarify; notation in §6).
7. Modern C++ implementation.
8. Code walkthrough.
9. Expected output (when meaningful; from `expected_output.txt`).
10. Tests or verification examples.
11. When to use it.
12. When not to use it.
13. Trade-offs and alternatives.
14. Common mistakes and C++ pitfalls.
15. Requirement-change scenario.
16. Short exercise with explained answer.
17. Summary and related pages.

## 2a. Class-design steps (D-014)

Whenever a page designs classes, show the reasoning, not only the result:

1. **Entities.** List the nouns from the requirements and filter them: a
   noun that holds changing state or enforces a rule becomes a class; a
   noun that is only information about something else becomes a data
   member of that class; a noun outside the system becomes an interface
   (or is dropped).
2. **Relationships.** An entity sketch (§6): who orchestrates the main
   workflow, who owns which state, who only uses whom.
3. **Data members.** A table *requirement → what this class must
   remember*, one row per data member, with its C++ type and why that
   type (value, `std::optional`, container, reference, `unique_ptr`).
4. **Member functions.** A table *need → member function*, one row per
   function, naming the caller and the requirement. Keep the interface
   small; queries are `const`.
5. **Class outline** (§6) for the result.
6. **Where each rule lives.** A rule goes to the class that owns the data
   it checks; workflow and lifecycle checks go to the orchestrator.
7. **Alternatives** as `bad-solution` / `good-solution` /
   `great-solution` callouts where a real choice exists, each stating the
   approach and its problems.
8. **Verification trace** of one scenario through the finished design.

## 3. Pattern page template

Extends the article template with:
- Problem shown before the pattern is named.
- Straightforward solution and its limitations.
- Intent and participants (roles mapped to the C++ types in the example).
- Class outline of the participants and an entity sketch of how they
  connect (§6), using the same identifiers as the code; a trace (or a
  sequence diagram, if three or more objects exchange messages) where
  interaction matters.
- Where it appears: the requirement wording or code smell that suggests
  the pattern, and how often it is actually needed.
- Ownership and lifetime decisions for each participant.
- Example behaviour and tests.
- Costs, alternatives (including "no pattern"), and common misuse.
- Requirement-change exercise.
- "Related patterns" with a one-line distinction each.

## 3a. Comparison page template

For pages that compare patterns already taught on their own pages
(PAT-24 – PAT-26, PAT-28). They reuse those pages' examples and do not
repeat their problem, intent, or tests. Sections, in order:
- What you will learn on this page.
- The short answer: one paragraph or bullet per pattern saying which
  decision it hides or where its decision lives, and a one-line test.
- Side by side: the patterns' examples, or a table, with the same
  identifiers as the pattern pages.
- Questions that tell them apart (or a "Choosing" decision diagram).
- Ownership in C++ for each pattern, linking to the pattern pages.
- Where they meet: how they combine and the cases that blur. This
  replaces a separate "Common mistakes" section, since the usual
  mistake on these pages is confusing the patterns.
- When neither (or none) is needed.
- Exercise with an answer.
- Summary, then Related pages.

A comparison page has no requirement-change section of its own; the
pattern pages carry it.

## 4. Case-study template

Case studies follow the delivery framework (ORI-03): requirements →
entities and relationships → class design → implementation →
extensibility. The list below is the detailed checklist.

1. Original (ambiguous) problem statement.
2. Clarification questions with example answers.
3. Scope, exclusions, and assumptions (confirmed vs assumed, labeled).
4. Functional and non-functional requirements (IDs `FR-n`, `NFR-n`).
5. Use cases and acceptance criteria (IDs `UC-n`, `AC-n`).
6. Invariants (IDs `INV-n`).
7. Entities and relationships (entity sketch), then class design with
   the §2a tables and class outlines.
8. Architecture choice and rejected alternatives.
9. Traces, and state diagrams where relevant (§6).
10. Patterns used, justification, and rejected alternatives.
11. Incremental C++ implementation (small steps, not one code dump).
12. Runnable example scenarios.
13. Tests including boundaries and failure paths.
14. Concurrency and persistence discussion, where relevant.
15. Requirement changes and corresponding refactoring.
16. Interview explanation strategy, including what is expected at each
    level (junior, mid-level, senior).
17. Production limitations (and, for money-handling studies, a clear
    statement that this is not a production financial system).
18. Traceability table: requirement → design element → code → test.

External payment, banking, messaging, and infrastructure services are
always stubbed behind an interface.

## 5. C++ example rules

- C++20 (D-003). Later-standard features appear only in a
  `later-standard` callout and are never used in verified code.
- Show required includes. No hidden dependencies.
- State ownership, lifetime, and thread-safety assumptions in a short
  comment or prose note next to each non-trivial type.
- For ownership examples state: who owns, who observes, how long it is
  valid, why this pointer/reference/value type fits.
- Prefer values, references, and `std::unique_ptr`. Use `std::shared_ptr`
  only when shared ownership is a real requirement, and say so.
- No raw owning pointers except in labeled legacy/flawed examples.
- Virtual destructor wherever deletion through a base pointer is possible.
- No undefined behaviour, slicing, dangling references, or data races in
  non-flawed code.
- Snippets in articles come from source files via `CodeFromExample`
  regions. Do not paste code that diverges from the source.
- Every code block shows a validation label (Verified / Compiled /
  Illustrative / Flawed) as defined in docs/technical-plan.md §6.
  `CodeFromExample` adds it for example code. A hand-written block is
  never Verified or Compiled: put `<CodeLabel kind="illustrative" />`
  (a sketch or fragment) or `<CodeLabel kind="flawed" />` (a mistake shown
  on purpose, including exercise code to be fixed) on the line before it.
  `scripts/check-content.ts` fails on a ```` ```cpp ```` block without one.
- Flawed examples live under `examples/flawed/`, are labeled at the top
  of the snippet, and are followed by the corrected version. Exception:
  the start points of practice exercises (`examples/practice/**/start`,
  `examples/practice/smells/flawed`) stay next to their solutions, with
  `kind: flawed` in `example.json`.

## 6. Diagram policy

- Use a diagram only if it clarifies structure, interaction, state, or
  flow better than prose.
- Notation (D-014):
  - **Class outline** (`ClassOutline`): one plain box per class, data
    members (`-`) and member functions (`+`) written as C++ declarations,
    each with an optional short note. Use it for the structure of a class.
  - **Entity sketch** (`Diagram kind="flowchart"`): plain boxes with class
    names, joined by arrows labelled in words: "owns", "owns 0..*",
    "uses", "is a", "creates", "notifies". No UML diamonds or triangles.
  - **Trace**: a numbered list, one step per line, the resulting state
    after `→`. Use it for a scenario through the design.
  - **Sequence diagram** (`kind="sequence"`): only when three or more
    objects exchange messages and a trace would be hard to follow.
  - **State diagram** (`kind="state"`): states and labelled transitions.
  - **Flowchart / component** sketches for processes and modules.
  - **UML class diagram** (`kind="uml-class"`, D-017): taught in MOD-08;
    may be used on any page where it shows structure more clearly than a
    class outline or entity sketch (pattern participants, a case study's
    class model). Class outlines and entity sketches stay the default for
    new diagrams. `kind="class"` is retired.
- Every diagram has: an `id`, a caption stating what it shows, and a text
  equivalent that conveys the same information (relationships, sequence
  of messages, states and transitions), not merely "a diagram of X".
- Identifiers in diagrams match code identifiers exactly.
- Meaning never relies on colour alone; arrows and line styles are
  explained in the caption or text equivalent on first use per page.
- Keep diagrams small (roughly ≤ 12 nodes); split otherwise.
- Before/after refactoring diagrams are paired with matching captions.
- When code changes, update the diagram in the same batch.

## 7. Exercises and quizzes

- Every exercise has an explained answer. Trade-off questions state that
  multiple answers can be valid and explain what would justify each.
- Quiz options each carry an explanation (why right or why wrong).
- No trick questions; avoid double negatives.
- Link feedback to the page that teaches the concept.

## 8. Provenance and integrity

- Frontmatter `provenance` lists sources actually consulted (title, URL
  when available, note). If none were consulted, say so in `notes`.
- No fabricated references, quotations, benchmarks, or outputs.
- Claims that cannot be verified are marked with a `needs-review` comment
  and the page's `reviewStatus` stays `not-reviewed`.
- Performance statements are qualitative unless a measurement was
  actually run and recorded with its environment.

## 9. Status definitions

| Field | Values | Meaning |
|---|---|---|
| contentStatus | not-started / draft / review / complete | `complete` only when the template is satisfied |
| reviewStatus | not-reviewed / reviewed / needs-changes | technical review |
| cppStatus | n/a / not-validated / partial / validated | derived from validation report |

A page may be `complete` only if `reviewStatus` is `reviewed` and
`cppStatus` is `validated` or `n/a`.

## 10. Per-page review checklist

- [ ] Objectives and prerequisites match frontmatter.
- [ ] Terms defined and glossary-linked.
- [ ] "When not to use" and trade-offs present.
- [ ] Code compiled; labels correct; snippets from source.
- [ ] Ownership/lifetime/thread-safety stated.
- [ ] Diagrams have captions, text equivalents, matching identifiers.
- [ ] Exercise answer explained.
- [ ] Related links resolve.
- [ ] Provenance filled; no unsupported claims.
