# Case-study authoring skeleton

For authors of CS-01 … CS-18. The required elements are in
docs/content-standard.md §4; this file is the page order and the
conventions, so each study looks the same to a reader. CS-00
(`/case-studies/`) explains the layout to readers; keep the two in step.

## Batches

- `a` (design narrative): sections 1–10 below. The page is a draft
  with `cppStatus: not-validated` until `b`.
- `b` (implementation): sections 11–18, the example, the tests, and the
  traceability table. Then validate, Opus review, complete/reviewed.

## Frontmatter

`section: case-studies`; `prerequisites` and `related` from
docs/curriculum.md; provenance says the problem and all code are
original, which parts were compiled and tested, and any measured
numbers and how they were produced.

## Page order (headings)

1. `## What you will learn on this page`
2. `## The request` — the vague one-line problem, quoted.
3. `## Clarifying questions` — table: question · example answer ·
   what it changes in the design.
4. `## Scope` — in scope, out of scope, and assumptions, each marked
   **confirmed** (settled by an answer) or **assumed** (a default).
5. `## Requirements` — `FR-n` and `NFR-n`, numbered.
6. `## Use cases and acceptance criteria` — `UC-n` with `AC-n.m`.
7. `## Invariants` — `INV-n`.
8. `## Entities and relationships` — entity sketch (D-014 arrow styles).
9. `## Class design` — the two §2a tables per class, class outlines
   (`ClassOutline`), ownership stated for every member.
10. `## Architecture and patterns` — the simplest viable design first;
    each pattern justified by a requirement; rejected alternatives as
    `bad-solution` / `good-solution` / `great-solution` callouts where a
    comparison helps.
11. `## Building it step by step` — one subsection per example step
    (`step-1`, `step-2`, …), each excerpted with `CodeFromExample`.
12. `## Scenarios` — numbered traces, `ExampleOutput` for the demo.
    Sequence diagrams only for three or more objects; state diagrams
    where an object has states.
13. `## Tests` — boundaries, failures, invariants; names map to `AC-n.m`.
14. `## Concurrency and persistence` — only where the requirements need
    them; otherwise one paragraph saying why not.
15. `## When the requirements change` — the curriculum's changes, each
    as a new step with what moved and what did not.
16. `## Presenting it in an interview` — a 45-minute plan, what to say,
    and expectations at junior / mid-level / senior.
17. `## Production limitations` — what is missing; money-handling
    studies say plainly that they are not financial systems.
18. `## Traceability` — table: Requirement · Design element · Code ·
    Tests · Status (REQ-10's format with a Code column, as on CS-00).
19. `## Exercise` (optional), `## Summary`, `## Related pages`.

## Example layout

```
examples/case-studies/<slug>/
  example.json            kind runnable; pages [CS-nn]
  CMakeLists.txt          one target per step, plus tests
  step-1/ …               each compiles alone, -Werror, with tests
  step-N/
  tests/                  or per step: step-N/tests/
```

External services (payment, bank, email, SMS, push) are interfaces
with in-memory stand-ins in the example; never real clients.
