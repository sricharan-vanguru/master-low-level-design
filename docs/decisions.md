# Project Decisions

Only approved decisions belong in the "Approved decisions" section.
Proposals awaiting approval are listed separately at the end.

## Decision template

- ID:
- Date:
- Status: Proposed / Approved / Superseded
- Topic:
- Decision:
- Reason:
- Alternatives:
- Trade-offs:
- User approval:

## Approved decisions

### D-001 — Site stack

- Date: 2026-11-17
- Status: Approved
- Topic: Website framework
- Decision: Astro with the Starlight documentation theme, MDX content,
  TypeScript, fully static output. Interactive features are small
  vanilla-TypeScript islands; no UI framework (React/Vue) by default.
- Reason: Static generation for long-form content; built-in sidebar,
  table of contents, previous/next links, dark mode, accessible defaults,
  and Pagefind search; schema-validated content collections; minimal
  client JavaScript.
- Alternatives: Docusaurus (React-heavy, more client JS, search needs a
  plugin or Algolia); MkDocs Material (Python, harder custom interactivity).
- Trade-offs: Ties customization to Starlight's component-override model;
  Starlight upgrades may require small migrations.
- User approval: Approved 2026-11-17 (Phase 0 proposal, item 1).

### D-002 — Node.js runtime

- Date: 2026-11-17
- Status: Approved
- Topic: JavaScript toolchain
- Decision: Use Node.js 22 LTS (Astro 7 requires >= 22.23.4). On this
  machine it is unpacked project-locally in `.tools/node` and used via
  `scripts/with-local-node.sh`. Pinned with `.nvmrc` and `package.json`
  `engines`. npm is the package manager.
- Amended: 2026-11-17 during Phase 1 (Node 20 no longer sufficient for
  Astro 7; project-local install chosen to keep everything local).
- Reason: The machine's system Node is v12.22.9, which current Astro
  releases do not support.
- Alternatives: System-wide upgrade (needs admin); container build.
- Trade-offs: Each developer must install a user-level Node.
- User approval: Approved 2026-11-17 (item 2). Installation is a user action
  and is a prerequisite for Phase 1.

### D-003 — C++ language standard

- Date: 2026-11-17
- Status: Approved
- Topic: C++ standard and compilers
- Decision: C++20 baseline. Examples must compile with GCC 11.4 and
  Clang 14 (the installed toolchains) using
  `-std=c++20 -Wall -Wextra -Wpedantic -Werror`. Features needing C++23
  (for example `std::expected`, `std::print`) or library features missing
  from GCC 11's libstdc++ (for example `std::format`) are explained only
  as clearly labeled "later standard" notes and are not used in verified
  examples.
- Reason: Concepts, ranges, `std::span`, `std::jthread`/`std::stop_token`,
  and designated initializers support the advanced material while
  remaining compilable locally.
- Alternatives: C++17 (loses concepts and stop tokens); C++23 (not fully
  supported by installed compilers).
- Trade-offs: Output uses `<iostream>`; error-value examples use
  `std::optional`, `std::variant`, or a small local result type.
- User approval: Approved 2026-11-17 (item 3).

### D-004 — C++ test framework

- Date: 2026-11-17
- Status: Approved
- Topic: C++ testing
- Decision: A small dependency-free assertion harness (single local
  header) run through CTest, plus expected-output comparison for
  runnable examples. No downloaded or vendored third-party test framework.
- Reason: Works offline, no hidden dependencies, readers can read the
  whole harness.
- Alternatives: Vendored doctest single header.
- Trade-offs: Fewer conveniences (no rich matchers, fixtures, or reporters).
- User approval: Approved 2026-11-17 (item 4, recommended option).

### D-005 — Diagram rendering

- Date: 2026-11-17
- Status: Approved
- Topic: Diagrams
- Decision: Mermaid source stored with content, rendered client-side by a
  self-hosted (npm, not CDN) Mermaid bundle that is lazy-loaded only on
  pages containing diagrams. Caption and text equivalent are always
  present in static HTML.
- Reason: Maintainable text-based diagrams without a headless browser in
  the build.
- Alternatives: Build-time SVG rendering (requires Playwright/Chromium in
  the build).
- Trade-offs: Diagram pages ship Mermaid JavaScript; without JavaScript
  readers see the text equivalent and source instead of the drawing.
- User approval: Approved 2026-11-17 (item 5, recommended option).

### D-006 — Search

- Date: 2026-11-17
- Status: Approved
- Topic: Search
- Decision: Pagefind (bundled with Starlight), static index built from
  production HTML. Development fixtures and draft pages are excluded.
- Reason: No server, no API key, no cost; indexes full article text.
- Alternatives: Algolia DocSearch (external service); Lunr/Fuse custom index.
- Trade-offs: Index rebuilt only on production build; search UI is
  unavailable in the dev server.
- User approval: Approved 2026-11-17 (item 6).

### D-007 — Local progress and bookmarks

- Date: 2026-11-17
- Status: Approved
- Topic: Reader state
- Decision: Optional reading progress, bookmarks, and quiz state stored
  only in the browser's `localStorage`, versioned keys, with visible reset
  controls and a plain-language persistence notice. No accounts, no sync,
  no analytics.
- Reason: Useful study aid with no backend.
- Alternatives: No persistence.
- Trade-offs: State is per-browser and can be cleared by the user agent.
- User approval: Approved 2026-11-17 (item 7).

### D-008 — Deployment target

- Date: 2026-11-17
- Status: Approved
- Topic: Hosting
- Decision: GitHub Pages as the target static host. Output stays plain
  static files so other hosts remain possible. Actual deployment still
  requires separate explicit approval.
- Reason: Free, simple, fits a static site.
- Alternatives: Netlify, Cloudflare Pages.
- Trade-offs: Site may live under a sub-path, so the build must support a
  configurable `base`.
- User approval: Approved 2026-11-17 (item 8, recommended option).

### D-009 — Pattern page granularity

- Date: 2026-11-17
- Status: Approved
- Topic: Curriculum structure
- Decision: One focused page per GoF pattern (23 pages) using one shared
  pattern template, plus a small number of grouped idiom/architectural
  pattern pages and comparison pages.
- Reason: Clear navigation and search; avoids a separate framework per
  pattern.
- Alternatives: Grouped pages per pattern family.
- Trade-offs: Larger page count. The resulting curriculum (158 pages,
  see docs/curriculum.md) is larger than the rough 110–130 estimate given
  during planning; see proposal P-001.
- User approval: Approved 2026-11-17 (item 9).

### D-010 — Version control

- Date: 2026-11-17
- Status: Approved
- Topic: Repository
- Decision: Initialize a git repository at the start of Phase 1
  (batch P1-B1). Commits and pushes still require explicit approval.
- Reason: Reviewable diffs per batch.
- Alternatives: None considered.
- Trade-offs: None material.
- User approval: Approved 2026-11-17 (item 10).

### D-011 — No version control or CI
- Date: 2026-11-17
- Status: Approved
- Topic: Repository
- Decision: The project stays local. No git repository and no CI
  workflow. Proposal P-005 (GitHub Actions) is withdrawn.
- Reason: User instruction ("Git is not required, let's keep it local").
- Alternatives: git + GitHub Actions (D-010, P-005).
- Trade-offs: No diff-based review or history; checks run locally via
  `npm run validate` and `npm run cpp:report`. GitHub Pages deployment
  (D-008) would need revisiting before release.
- User approval: 2026-11-17.

### D-012 — Proposals P-001 to P-006 resolved

- Date: 2026-11-17
- Status: Approved
- Topic: Curriculum, examples, accessibility
- Decision: User instruction "I will approve everything" (after Phase 2).
  - P-001 approved: the curriculum in docs/curriculum.md is the page set.
  - P-002 approved: running examples as proposed (print-release service,
    course enrollment, coffee-shop kiosk, in-process rate limiter).
  - P-003 approved: Orientation written in Phase 3; ORI-04 revised in
    Phase 10.
  - P-004 approved: one route per case study, split per study if needed.
  - P-005 remains withdrawn (D-011: no CI).
  - P-006 approved: target WCAG 2.2 AA; report checks honestly, claim no
    formal conformance.
- User approval: 2026-11-17. The user also authorized continuing phase by
  phase without stopping between batches until they intervene.

### D-013 — Meaning of reviewStatus "reviewed"

- Date: 2026-11-17
- Status: Approved (follows from D-012's instruction to continue
  autonomously; the user may override)
- Topic: Content review
- Decision: A page is marked `reviewStatus: reviewed` after an independent
  review by a separate AI reviewer agent against content-standard §10, and
  after every must-fix and should-fix finding is resolved. It is not a
  human expert review. C++ pages get a second review pass when the first
  one found a must-fix C++ correctness issue.
- Reason: The standard requires a review before `complete`; no human
  reviewer is available during autonomous work.
- Trade-offs: An AI reviewer can miss errors a human expert would catch.
  The user can downgrade any page to `needs-changes`.

### D-014 — Reference-style diagrams, delivery framework, and curriculum additions

- Date: 2026-11-17
- Status: Approved (requested by the user, 2026-11-17)
- Topic: Diagram notation, lesson structure, curriculum scope
- Reference: the user asked that the site follow the way
  <https://www.hellointerview.com/learn/low-level-design/in-a-hurry/introduction>
  (and its Delivery Framework, Design Principles, OOP Concepts, Patterns,
  and problem-breakdown pages) documents and explains low-level design,
  consulted 2026-11-17. It is a **style and structure reference only**:
  no text, code, or figures are copied; all wording and examples here are
  original and in C++ only.
- Decision:
  1. **Diagrams.** UML class diagrams are replaced by (a) *class outlines*:
     one plain box per class listing its data members and member
     functions as C++ declarations (`- double target_;`,
     `+ bool heater_on() const;`), each with an optional short note,
     rendered by the `ClassOutline` component (a `namespace` box, added
     in P4-B7 for PRN-08, lists constants and free functions the same
     way); and (b) *entity sketches*: plain boxes
     joined by arrows labelled in words ("owns", "uses", "holds 0..*"),
     drawn as Mermaid flowcharts. Arrow styles: solid `-->` = owns (the
     target is held inside and destroyed with the source: value member,
     container of values, `unique_ptr`); dashed `-.->` = uses or knows
     without owning ("knows 1", "uses", "creates", "notifies"); thick
     `==>` = "is a" / "implements" (public inheritance). Multiplicity goes
     in the label ("owns 0..*"). Interactions are shown as numbered
     *traces* (one step per line, state changes after `→`); a sequence
     diagram is used only when three or more objects exchange messages.
     State machines stay as Mermaid state diagrams (states as nodes,
     labelled transitions). UML notation is taught once, in MOD-08, as
     "if someone asks for UML". The Diagram `kind="class"` is retired.
  2. **Class-design justification.** Wherever a class is designed, two
     tables justify it: *requirement → what the class must remember* (data
     members) and *need → member function* (behaviour).
  3. **Delivery framework.** Problems are approached in five steps:
     Requirements (numbered list + out of scope) → Entities and
     relationships → Class design → Implementation (happy path, edge
     cases, verification trace) → Extensibility. ORI-03 teaches it; case
     studies and practice walkthroughs follow it and add "what is expected
     at each level" (junior / mid-level / senior).
  4. **Bad / good / great comparisons.** Alternatives are shown with
     `Callout` kinds `bad-solution`, `good-solution`, `great-solution`,
     each stating the approach and its problems.
  5. **Curriculum additions** (docs/curriculum.md): MOD-11 *Finding
     classes, data members, and member functions*; MOD-12 *Designing
     member functions in C++*; PAT-00 gains pattern priority guidance;
     ADV-05 – ADV-08 are framed as concurrency *correctness*,
     *coordination*, and *scarcity*; new case studies CS-15 Tic-tac-toe /
     Connect Four, CS-16 Parcel locker, CS-17 In-memory file system, CS-18
     Inventory management (the rate limiter stays the PRC-10 walkthrough;
     parking lot, logging, booking, and elevator already exist as CS-01,
     CS-04, CS-10, CS-12). All 23 GoF patterns and the existing topics stay.
- Reason: the user finds the reference's plain boxes, class outlines, and
  step-by-step problem breakdowns clearer than UML diagrams.
- Trade-offs: readers who later meet formal UML get only one page on it;
  class outlines show less than UML: `-` marks a data member and `+` a
  member function (not UML's private/public), data members are private
  unless the outline says `public`, and multiplicity goes on the sketch's
  arrow labels rather than on the box. Reworking published pages delays Phase 4.

### D-015 — Resizable, collapsible sidebars

- Date: 2026-11-18
- Status: Approved (requested by the user, 2026-11-18)
- Topic: Reader layout on every page
- Decision: on screens wide enough to show them beside the content
  (navigation from 50em, "On this page" from 72em), each sidebar has a
  drag handle (a keyboard-operable separator: arrow keys, Home, End;
  double-click resets) and a hide/show button on its inner edge. The
  middle column takes the freed space, up to `--lld-content-max`
  (64rem) so prose lines stay readable. Widths and hidden state are kept
  in this browser's localStorage (`lld:layout:v1`) and applied by an
  inline head script before the first paint. Narrower screens keep
  Starlight's menu and mobile contents list unchanged.
- Implementation: `src/components/Header.astro` (wraps Starlight's
  header), `src/components/LayoutControls.astro`, `src/scripts/layout.ts`,
  `src/styles/layout.css`, `tests/layout.test.ts`.
- Trade-offs: overrides Starlight layout rules (0.43) by class name, so
  a Starlight upgrade must re-check them; without JavaScript the
  controls stay hidden and the default layout applies.

### D-016 — Explain all example code for beginners

- Date: 2026-11-19
- Status: Approved (requested by the user, 2026-11-19)
- Topic: Every page with code
- Decision: every example is explained well enough that a confused
  beginner can follow it, in three layers: detailed comments in the
  example source (purpose, inputs, results, and every hard line); a
  `Walkthrough` box on the page after dense code (step by step, with a
  worked example where useful); and one idiom reference on ORI-05
  ("C++ you will meet in almost every example"). Rules in
  `docs/code-explanation-guide.md`. Comment-only changes to C++; each
  batch is rebuilt, tested, validated, and independently reviewed.
- Implementation: `src/components/Walkthrough.astro`; batches E1 – E15
  in docs/progress.md, in reading order. CS-08 (P8-B8) is paused until
  they finish.
- Trade-offs: pages and source files get longer; trivial lines are left
  uncommented so the important comments stand out.

### D-017 — UML class diagrams allowed beyond MOD-08 (amends D-014 §1)

- Date: 2026-12-05
- Status: Approved (chosen by the user, 2026-12-05, after audit finding
  P10-C-02)
- Topic: Diagram notation
- Decision: a Mermaid `classDiagram` (`uml-class`) may be used on any page
  where it shows structure more clearly than a class outline or entity
  sketch, such as the participants of a pattern or a case study's class
  model. Each one keeps a text equivalent. Class outlines and entity
  sketches stay the default for new diagrams, and MOD-08 is still where UML
  notation is taught.
- Reason: 30 such diagrams on 28 pages (pattern pages, case studies,
  ADV-13, two walkthroughs) were already written and reviewed, and they
  read clearly. Converting them would add work without helping readers.
- Trade-offs: pages mix two notations, so a reader may meet UML before
  MOD-08. The arrow-style rules in D-014 §1 still apply to entity
  sketches.

### D-018 — Hosting on Cloudflare Pages (amends D-008)

- Date: 2026-12-05
- Status: Approved (the user hosted the site on Cloudflare Pages, 2026-12-05)
- Topic: Deployment target
- Decision: Cloudflare Pages is the host. It builds from the GitHub
  repository `sricharan-vanguru/master-low-level-design` with
  `npm run build` and output `dist`, served from `/`. The GitHub Pages
  workflow stays as a fallback that runs only by hand.
- Reason: the user's choice.
- Trade-offs: Cloudflare runs only the build, so the checks
  (`npm run validate`, `npm run cpp:sanitize`) must be run locally before a
  push.

## Proposed decisions

None open. P-001 – P-006 were resolved by D-012.
