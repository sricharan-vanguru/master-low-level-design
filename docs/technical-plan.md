# Technical Plan

Status: Phase 0 deliverable. Stack items reflect approved decisions
D-001 to D-010 (docs/decisions.md). Items marked "(proposed)" depend on
P-00x proposals awaiting approval.

## 1. Stack summary

| Concern | Choice | Decision |
|---|---|---|
| Framework | Astro + Starlight, MDX, TypeScript, static output | D-001 |
| Runtime | Node 22 LTS (>= 22.23.4; project-local `.tools/node`), npm | D-002 |
| C++ | C++20, GCC 11.4 + Clang 14, CMake 3.22, CTest | D-003 |
| C++ tests | Local assertion header + expected-output comparison | D-004 |
| Diagrams | Mermaid, client-side, self-hosted, lazy-loaded | D-005 |
| Search | Pagefind (Starlight built-in) | D-006 |
| Reader state | `localStorage` only, versioned, resettable | D-007 |
| Hosting | GitHub Pages target; deploy only with approval | D-008 |

Versions installed in Phase 1 (pinned in `package-lock.json`): astro 7.4,
@astrojs/starlight 0.43, TypeScript 6 (`@astrojs/check` does not yet
support TypeScript 7), Zod 4 (via `astro/zod`).

## 2. Dependencies policy

Planned runtime/build dependencies, each justified:
- `astro`, `@astrojs/starlight` — site generation, navigation, search.
- `mermaid` — diagram rendering (D-005).
- `typescript` — type checks for components and scripts.

Planned development dependencies:
- `prettier` (+ `prettier-plugin-astro`) — formatting of MDX/TS/Astro.
- `vitest` — unit tests for TypeScript utilities (schema helpers,
  storage, snippet extraction, coverage scripts).
- `@astrojs/check` — `astro check` type and schema diagnostics.
- `yaml` — frontmatter parsing in `scripts/check-content.ts`.
- `mermaid` was added in Phase 2 (P2-B3), version 11. `npm audit` reports two
  low-severity advisories in its transitive dependency `katex` (math
  rendering, not used by our diagrams; Mermaid runs with
  `securityLevel: 'strict'`).
- Phase 10 only, if feasible offline: `playwright` + `@axe-core/playwright`
  for automated accessibility and keyboard checks. If browser download is
  unavailable, record the limitation and rely on manual checks.

Not planned: UI frameworks, CSS frameworks, analytics, CDNs, backend,
database, authentication, paid or AI services.

C++ formatting/lint tools (`clang-format`, `clang-tidy`, `cppcheck`) are
not installed on this machine. A `.clang-format` file will be added for
consistency, but checks using it are optional and reported as "not run"
unless the tool is available.

## 3. Repository layout (target)

```
/
├─ CLAUDE.md, README.md, .nvmrc, package.json, astro.config.mjs
├─ docs/                  planning, decisions, progress, standards, audit
├─ prompts/               phase prompts (not published)
├─ src/
│  ├─ content/docs/       MDX pages, one folder per section
│  │  ├─ orientation/ cpp/ modeling/ requirements/ principles/
│  │  ├─ patterns/ architecture/ advanced/ testing/ practice/
│  │  ├─ case-studies/ glossary.mdx about.mdx
│  │  └─ dev/             development fixtures (draft, excluded)
│  ├─ content.config.ts   collection schemas (frontmatter validation)
│  ├─ components/         Diagram, Callout, Difficulty, Prereqs,
│  │                      CodeFromExample, Exercise, Quiz, Walkthrough,
│  │                      GlossaryTerm, Bookmark
│  ├─ data/               glossary entries, quiz banks, walkthrough data
│  ├─ scripts/ (client)   storage, diagram loader
│  └─ styles/             design tokens, overrides
├─ examples/              C++ sources (see section 6)
├─ scripts/               Node scripts: link check, coverage map,
│                         snippet check, validation report
└─ tests/                 Vitest tests, schema negative fixtures
```

## 4. Content model and validation

Each page's MDX frontmatter is the single source of truth for page
metadata. Navigation (sidebar order, previous/next) is derived from the
`section` field, `sidebar.order`, and the `pageId` number by Starlight route
middleware (`src/route-data.ts`); no separate hand-maintained nav list.
`docs/curriculum.md` is the planning record; a coverage script checks
that every curriculum page ID maps to exactly one content file and
vice versa (fixtures excepted).

Frontmatter schema (Zod, extending Starlight's docs schema):

| Field | Type | Notes |
|---|---|---|
| `title`, `description` | string | `description` = search summary |
| `pageId` | string, pattern `^[A-Z]{2,3}-\d{2}$` or `SUP-\d{2}` | unique |
| `section` | enum of 11 sections + `support` + `dev` | |
| `difficulty` | `beginner` / `intermediate` / `advanced` | |
| `prerequisites` | pageId[] | must resolve to existing pages |
| `concepts` | string[] | key concepts, indexed by search |
| `related` | pageId[] | must resolve |
| `contentStatus` | `not-started` / `draft` / `review` / `complete` | |
| `reviewStatus` | `not-reviewed` / `reviewed` / `needs-changes` | |
| `cppStatus` | `n/a` / `not-validated` / `validated` / `partial` | |
| `provenance` | `{ sources: {title, url?, note?}[], notes?: string }` | required; may be empty sources with a note |
| `fixture` | boolean, default false | dev fixtures only |
| `draft` | boolean | Starlight draft; excluded from production |

Cross-reference rules (prerequisites/related resolve, unique IDs, no
`complete` page with `cppStatus: not-validated` when it contains
examples) are enforced by a Node script run in `npm run check`, since
Zod validates one page at a time. Negative fixtures in `tests/` prove the
schema rejects invalid metadata.

## 5. Components (built in Phase 2 unless noted)

- `Diagram` — props: `id`, `caption`, `kind`; Mermaid source in a slot or
  file; required text-equivalent slot (build fails if empty). Renders a
  `<figure>` with `<figcaption>`, the text equivalent in visible
  collapsible form, and a `<noscript>` fallback showing source.
  Theme-aware re-render on light/dark switch; respects reduced motion.
- `CodeFromExample` — props: `path`, `region`, `lang`; reads a file under
  `examples/` at build time and extracts `// [snippet:<name>]` …
  `// [/snippet:<name>]`. Build fails if the file or region is missing.
  Shows the example's validation label (from the validation report).
- `Callout` — kinds: prerequisite, warning, trade-off, advanced,
  later-standard, flawed-example, and (D-014) bad-solution, good-solution,
  great-solution for comparing alternative designs.
- `ClassOutline` (D-014) — props: `id`, `caption`, `code`; one plain box
  per class with its data members and member functions as C++
  declarations. Parsed at build time (src/lib/class-outline.ts); a
  malformed outline fails the build. Pure HTML, so it is its own text
  equivalent and needs no script.
- `Difficulty`, `Prereqs` — rendered from frontmatter.
- `Exercise` — question plus `<details>` explained answer (Phase 2).
- `GlossaryTerm` — links to glossary anchor, with accessible label.
- `Bookmark`, progress toggle, "My progress" page (Phase 2, D-007).
- `Quiz`, `Walkthrough` — Phase 9; data-driven from `src/data/`,
  keyboard operable, feedback for every option, reset control.

Code blocks and copy buttons use Starlight's built-in Expressive Code.

## 6. C++ examples

### Layout

```
examples/
├─ CMakeLists.txt         top-level; one add_subdirectory per section
├─ CMakePresets.json      gcc-debug, clang-debug, asan-ubsan, tsan
├─ cmake/LldExample.cmake lld_add_example(), lld_add_test()
├─ support/lld_test.hpp   minimal assertion harness (D-004)
├─ <section>/<topic>/<example>/
│  ├─ main.cpp            runnable scenario (if meaningful)
│  ├─ *.hpp / *.cpp       design code
│  ├─ test_*.cpp          tests
│  ├─ expected_output.txt verified output (compared by CTest)
│  └─ example.json        id, pages using it, label, notes
└─ flawed/<topic>/        intentionally flawed code (isolated)
```

### Rules

- Namespaces `lld::<topic>`; no `using namespace std;` at namespace scope
  in headers.
- Naming: types `PascalCase`, functions/variables `snake_case`, private
  members trailing underscore.
- Every example compiles with both compilers and warnings as errors.
- Runnable examples: CTest runs the binary and compares stdout with
  `expected_output.txt`. Output shown in articles is included from that
  same file.
- Thread-related examples carry the CTest label `concurrency` and run
  under ThreadSanitizer; all others run under AddressSanitizer and
  UndefinedBehaviorSanitizer.
- Flawed examples: if they invoke UB they are compile-only or not built;
  never executed as tests; always labeled in articles.

### Labels shown to readers

- **Verified** — compiled with GCC and Clang, tests and output check
  passed in the recorded validation run.
- **Compiled** — compiles, but output is illustrative or untested.
- **Illustrative** — fragment, not compiled standalone.
- **Flawed (intentional)** — demonstrates a mistake.

`scripts/validation-report` runs the presets and writes
`examples/validation-report.json` (compiler versions, date, per-example
results). Labels are derived from this file; they are never typed by hand.
If a run is not performed, the label falls back to "not validated".

## 7. Diagram policy (summary; full rules in content-standard.md)

Every diagram: caption, text equivalent, names identical to code
identifiers, no colour-only meaning, source kept next to the page.
Kinds: workflow (flowchart), class, sequence, state, component/
dependency, before/after refactoring.

## 8. Search

- Pagefind indexes production HTML. Weighted fields: title (highest),
  `description`, `concepts` (rendered as a visible "Key concepts" list
  and Pagefind metadata), body text.
- Exclusions: `draft: true` and `fixture: true` pages are excluded from
  production builds and the index; site chrome marked
  `data-pagefind-ignore`.
- Filters: section and difficulty as Pagefind filters.
- Known risk: tokenization of terms such as `C++`, `unique_ptr`,
  `operator==`. Phase 2 tests these queries against the production
  index and adds metadata aliases if needed.
- Empty state: suggestions plus link to glossary and roadmap.

## 9. Testing strategy

| Command (planned) | Checks | Phase introduced |
|---|---|---|
| `npm run format:check` | Prettier | 1 |
| `npm run check` | `astro check` (types, schema) + cross-reference script | 1 |
| `npm test` | Vitest: schema negatives, snippet extraction, storage | 1–2 |
| `npm run build` | production build + Pagefind index | 1–2 |
| `npm run test:links` | internal links and anchors in `dist/` | 2 |
| `npm run test:coverage` | curriculum IDs ↔ content files | 2 |
| `npm run cpp:test` | CMake configure/build/CTest, GCC and Clang | 1 |
| `npm run cpp:sanitize` | ASan/UBSan and TSan presets | 1 |
| `npm run test:a11y` | Playwright + axe (if feasible) | 10 |

Targeted checks run per batch; the full suite runs at phase completion.
Results are recorded in docs/progress.md exactly as observed.

## 10. Accessibility and UX baseline

Target WCAG 2.2 AA (proposed P-006). Visible focus, skip link (Starlight),
keyboard-operable interactive components, `prefers-reduced-motion`,
`prefers-color-scheme` default with persisted override, sufficient
contrast in both themes, text labels on icon buttons, readable line
length (about 65–75 characters) and code font sizing.

## 11. Phase batch plan and acceptance criteria

Each batch ends with checks, a report, and a stop for approval. Page
IDs refer to docs/curriculum.md.

### Phase 1 — Foundation

- P1-B1: (no git, D-011) `.nvmrc`, Astro + Starlight scaffold, Prettier,
  README setup section, base `astro.config` with configurable `base`.
- P1-B2: Content schema, cross-reference script, one dev fixture page
  (`fixture: true`), negative schema tests.
- P1-B3: Design tokens (type scale, spacing, colours, focus ring) as CSS
  custom properties over Starlight.
- P1-B4: C++ infrastructure: CMake, presets, `lld_test.hpp`, output
  comparison, one smoke example, `cpp:*` npm scripts, validation report.
- P1-B5: withdrawn (no CI, D-011).

Acceptance: clean install and dev startup documented and executed;
build, format, check, test, and `cpp:test` run with results recorded;
schema rejects invalid metadata (tested); fixture route renders; smoke
example verified under both compilers; dependencies justified; no
backend.

### Phase 2 — Reader experience

- P2-B1: Section structure and sidebar from metadata; breadcrumbs;
  previous/next; Difficulty and Prereqs display.
- P2-B2: Typography, themes, focus, reduced motion; Callout and Exercise.
- P2-B3: Diagram component and Mermaid loader.
- P2-B4: `CodeFromExample` and validation labels.
- P2-B5: Search configuration, exclusions, filters, special-character
  query tests, empty state.
- P2-B6: Glossary (SUP-01) and GlossaryTerm; About/provenance (SUP-02).
- P2-B7: Bookmarks, progress, "My progress" page (SUP-03), reset.
- P2-B8: Link checker and curriculum coverage script.

Acceptance: navigation generated from metadata only; keyboard and mobile
navigation work; both themes meet contrast checks; diagrams render with
captions and text equivalents and degrade without JS; search finds
titles, summaries, concepts, and body text and excludes fixtures,
verified on production output; storage resettable and tolerant of
disabled storage; no public placeholder pages.

### Phase 3 — Orientation, C++ foundations, modeling (2–4 pages/batch)

- P3-B1: ORI-01, ORI-02, ORI-03
- P3-B2: ORI-04, ORI-05, CPP-01
- P3-B3: CPP-02, CPP-03, CPP-04
- P3-B4: CPP-05, CPP-06, CPP-07
- P3-B5: CPP-08, CPP-09
- P3-B6: CPP-10, CPP-11
- P3-B7: CPP-12, CPP-13
- P3-B8: CPP-14, CPP-15, CPP-16
- P3-B9: MOD-01, MOD-02, MOD-03
- P3-B10: MOD-04, MOD-05, MOD-06
- P3-B11: MOD-07, MOD-08
- P3-B12: MOD-09, MOD-10

Acceptance per batch: pages follow content-standard; ownership examples
state owner, observers, validity, and type rationale; examples verified
under both compilers and sanitizers; diagrams with text equivalents;
exercises with explained answers; statuses updated honestly.

### Phase 4 — Requirements and principles

- P4-B1: REQ-01, REQ-02, REQ-03
- P4-B2: REQ-04, REQ-05, REQ-06
- P4-B3: REQ-07, REQ-08
- P4-B4: REQ-09, REQ-10, REQ-11
- P4-B5: PRN-01, PRN-02, PRN-03
- P4-B6: PRN-04, PRN-05, PRN-06
- P4-B7: PRN-07, PRN-08
- P4-B8: PRN-09, PRN-10
- P4-B9: PRN-11, PRN-12
- P4-B10: PRN-13, PRN-14

Acceptance: one running example (P-002) threads through REQ pages and
shows how different answers change the design; each principle page has
problem, refactored C++ example, benefits, costs, harmful simplistic
reading, requirement change, and review exercise.

### Phase 5 — Patterns (2–3 patterns/batch)

- P5-B1: PAT-00, PAT-21 Strategy, PAT-22 Template Method
- P5-B2: PAT-20 State, PAT-14 Command
- P5-B3: PAT-19 Observer, PAT-17 Mediator
- P5-B4: PAT-01 Factory Method, PAT-02 Abstract Factory
- P5-B5: PAT-03 Builder, PAT-04 Prototype
- P5-B6: PAT-05 Singleton, PAT-34 When patterns hurt
- P5-B7: PAT-06 Adapter, PAT-07 Bridge, PAT-10 Facade
- P5-B8: PAT-08 Composite, PAT-09 Decorator
- P5-B9: PAT-12 Proxy, PAT-11 Flyweight
- P5-B10: PAT-13 Chain of Responsibility, PAT-16 Iterator
- P5-B11: PAT-18 Memento, PAT-15 Interpreter
- P5-B12: PAT-23 Visitor
- P5-B13: PAT-24, PAT-25, PAT-26
- P5-B14: PAT-27, PAT-28
- P5-B15: PAT-29, PAT-30
- P5-B16: PAT-31, PAT-32, PAT-33

Acceptance: every pattern page meets the pattern template; diagram
matches code; ownership/lifetime explicit (observer unsubscribe,
composite tree ownership); Singleton and shared mutable state critiqued;
no casual concurrency; idioms not misclassified as GoF.

### Phase 6 — Architecture

- P6-B1: ARC-01, ARC-02
- P6-B2: ARC-03, ARC-04
- P6-B3: ARC-05, ARC-13
- P6-B4: ARC-09, ARC-10
- P6-B5: ARC-11, ARC-12, ARC-14
- P6-B6: ARC-06, ARC-07
- P6-B7: ARC-08, ARC-15

Acceptance: one running application (P-002) compared across selected
styles without rebuilding it everywhere; module boundaries, dependency
direction, data/control flow, transaction ownership, testing seams, and
failure paths shown; microservices-not-default explained.

### Phase 7 — Advanced design, testing, evolution

- P7-B1: ADV-01, ADV-02
- P7-B2: ADV-03, ADV-04
- P7-B3: ADV-05, ADV-06
- P7-B4: ADV-07, ADV-08
- P7-B5: ADV-09, ADV-10
- P7-B6: ADV-11
- P7-B7: ADV-12, ADV-13
- P7-B8: ADV-14
- P7-B9: ADV-15, ADV-16
- P7-B10: TST-01, TST-02
- P7-B11: TST-03, TST-04
- P7-B12: TST-05, TST-06, TST-07

Acceptance: concurrency assumptions stated; TSan run for concurrency
examples; no data races or unsafe lifetimes presented as correct;
statement that passing tests do not prove concurrency correctness; no
fabricated performance figures.

### Phase 8 — Case studies (one study at a time)

- P8-B0: CS-00 and case-study scaffolding (template, traceability table).
- For each study CS-01 … CS-13, two batches:
  `a` design narrative (items 1–10 of the case-study template),
  `b` incremental implementation, tests, evolution, interview strategy,
  limitations, traceability (items 11–18).
  Batch IDs: P8-B1a/B1b (CS-01) … P8-B13a/B13b (CS-13).
- P8-B14: cross-study review of consistency and prerequisites.

Acceptance: all 18 elements present; simplest viable design first;
patterns justified with rejected alternatives; stubbed external services;
tests cover boundaries, failures, invariants; requirement → design →
code → test table complete; production limitations stated.

### Phase 9 — Practice and assessment

- P9-B1: Quiz component; PRC-01, PRC-02
- P9-B2: PRC-03, PRC-04
- P9-B3: Walkthrough component; PRC-09
- P9-B4: PRC-10, PRC-05
- P9-B5: PRC-06, PRC-07
- P9-B6: PRC-08, PRC-11
- P9-B7: CS-14 case-study extensions

Acceptance: every option explained; trade-off questions accept multiple
justified answers; feedback links to lessons; keyboard and screen-reader
operable; reset and persistence notice present.

### Phase 10 — Audit and release

- P10-B1: audit plan (approval required).
- P10-B2: run audits, write docs/quality-audit.md.
- P10-B3…n: bounded fix batches by severity.
- P10-Bfinal: README, maintenance and deployment docs; revise ORI-04
  roadmap; deployment only with explicit approval.

Acceptance: Definition of Done in the master prompt, with remaining
limitations documented.
