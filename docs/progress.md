# Project Progress

## Current status

- Phase: 10 — Audit and release: complete except the user's manual publishing steps (started 2026-12-05). Phases 1–9 complete.
- Approved stack: Astro 7 + Starlight 0.43, MDX, TypeScript 6, static (D-001).
- Approved C++ standard: C++20, GCC 11.4 + Clang 14 (D-003).
- Approved curriculum: docs/curriculum.md (D-012).
- Working mode: the user approved continuing batch by batch without stopping
  for approval (D-012); still no commit, push, or deploy.
- Latest batch: P10-R (independent review and final acceptance) complete
  2026-12-05; Phase 10 is complete except the user's manual publishing
  steps (docs/deployment.md). Not deployed.
- Earlier: P10-B1a (technical audit) complete 2026-12-05; findings in docs/quality-audit.md (0 critical, 1 high, 2 medium, 10 low; none fixed yet). Next: P10-B1b (content audit). P9-B1 – P9-B7 complete and independently reviewed 2026-12-01.
  Phase 6 (P6-B1 – P6-B7) complete. Phase 5 (P5-B1 – P5-B16) complete; Phase 4 and rework R-B1 – R-B6 complete.
- Reviews: from 2026-11-18 the independent page reviews (D-013) use the
  Opus model, at the user's request.

## Completed work

- 2026-11-17 Phase 0: decisions D-001 – D-010; technical plan, content
  standard, page-level curriculum.
- 2026-11-17 Phase 1:
  - Node 22.23.5 unpacked in `.tools/node` (SHA-256 verified against
    nodejs.org SHASUMS256.txt); `scripts/with-local-node.sh` wrapper.
  - Astro + Starlight project: `package.json`, `astro.config.mjs`
    (configurable `SITE_URL`/`SITE_BASE`), `tsconfig.json`, Prettier config.
  - Content schema `src/schemas/page.ts` (merged into Starlight's schema),
    cross-page rules `src/schemas/cross-check.ts`, `scripts/check-content.ts`.
  - Pages: home `index.mdx` (SUP-00, draft-status notice) and dev fixture
    `dev/pipeline-fixture.mdx` (DEV-01, draft, excluded from production).
  - Design tokens `src/styles/tokens.css` (type, spacing, accent colours,
    difficulty colours, focus ring, reduced motion).
  - C++: `examples/` CMake project, presets (gcc-debug, clang-debug,
    asan-ubsan, tsan), `lld_add_example`/`lld_add_test`, output comparison,
    harness `support/lld_test.hpp`, smoke example `orientation/hello-design`,
    `scripts/cpp-report.ts` → `examples/validation-report.json`.
  - README with setup, commands, metadata format.
  - Decisions: D-002 amended (Node 22, project-local); D-011 (no git/CI).

- 2026-11-17 Phase 2 (user instruction: "completely implement phase 2"):
  - B1 Navigation from metadata: `src/data/sections.ts` (order, labels),
    `src/lib/navigation.ts`, route middleware `src/route-data.ts` (sidebar,
    previous/next), `PageTitle` override with breadcrumbs, `Difficulty`
    (text + marker), prerequisite links, "Key concepts" list. Empty sections
    are hidden; drafts and the dev section show only in the dev server.
  - B2 `src/styles/reader.css` (code/table overflow, underlined links,
    focus inside code and search, print); `Callout` (6 kinds), `Exercise`
    (`<details>` answer, build fails without one). Theme persistence is
    Starlight's built-in (localStorage).
  - B3 `Diagram` + `src/scripts/diagrams.ts`: Mermaid 11 self-hosted,
    imported only when a diagram nears the viewport; redraws on theme
    change; caption, text description (open until the drawing succeeds), and
    source are in static HTML.
  - B4 `CodeFromExample`, `ExampleOutput`, `CodeLabel`,
    `src/lib/snippets.ts`; labels computed from
    `examples/validation-report.json` and each `example.json` (`kind`,
    `tests`).
  - B5 Pagefind `includeCharacters: '+_=:<>'`; section and difficulty
    filters; weighted concepts; `Search` override adds empty-state
    suggestions; `src/content/i18n/en.json` UI strings;
    `scripts/check-search.ts` queries the production index from Node.
  - B6 Glossary (SUP-01, 38 entries in `src/data/glossary.ts`),
    `GlossaryList`, `GlossaryTerm`; About (SUP-02) with validation labels,
    a pipeline diagram, provenance policy, limitations.
  - B7 `src/scripts/storage.ts` (one versioned key, tolerant of blocked,
    full, or corrupted storage), `ReaderControls` (Mark as read / Bookmark,
    `aria-pressed`, status messages), My progress (SUP-03) with per-section
    counts, bookmarks, reset (confirm), and a storage notice.
  - B8 `scripts/check-links.ts` (links + anchors in `dist/`, base-aware),
    `scripts/check-coverage.ts` (curriculum IDs/routes ↔ files).
  - Also: `public/favicon.svg` (the link checker found the default favicon
    missing); dev fixture `dev/navigation-fixture.mdx` (DEV-02) exercising
    every component; home page links to glossary and about.

## Phase 3 batches

- P3-B1 (ORI-01 – ORI-03): complete, reviewed (D-013 independent reviewer
  pass; all findings applied). Infrastructure added in this batch:
  `RelatedPages` component (planned pages shown as "coming later"),
  `src/lib/curriculum.ts`, cross-check allows `related` to planned pages,
  `scripts/check-diagrams.ts` (Mermaid parse of every built diagram; part of
  `validate`), gray-3 contrast test. Fixed a Phase 2 defect: Pagefind
  filters were a comma list (one value); now one attribute per filter, and
  `check-search` rejects comma/colon values.
- P3-B2 (ORI-04, ORI-05, CPP-01): complete, reviewed. Added the examples
  download `/downloads/lld-examples.tar` (`src/lib/tar.ts`, tested against
  system `tar`; extracted archive verified to build and pass with plain
  CMake), `examples/README.md`, glossary `access-control`, examples
  `cpp/classes/book` and `flawed/classes/public-book`.
- P3-B3 (CPP-02 – CPP-04): complete, reviewed. Examples
  `cpp/lifetime/trace-lifetime` (incl. a verified exercise program),
  `cpp/semantics/value-vs-reference`, `cpp/const/catalog`,
  `flawed/const/cast-away-const`; `ExampleOutput` gained an optional
  `file` prop; glossary `value-semantics`.
- P3-B4 (CPP-05 – CPP-07): complete, reviewed (reviewer: 0 must-fix,
  16 should-fix; all applied except one already-verified compiler-warning
  claim). Examples `cpp/ownership/signatures`, `cpp/raii/file-handle`,
  `cpp/smart-pointers/loan-registry`, `cpp/smart-pointers/cycle`; flawed
  `ownership/dangling-reference`, `raii/manual-close`,
  `smart-pointers/cycle`. Search check: the "RAII" query now expects
  `/cpp/raii/` (the lesson correctly outranks the glossary).
- Checks after P3-B4 (all run): check 0 errors, 18 pages; Vitest 69
  passed; coverage OK; build OK; links 17 pages, 0 broken; diagrams 11
  parsed; search OK; C++ 18 tests on gcc-debug, clang-debug, asan-ubsan
  (tsan: 0 tests registered for it yet).
- P3-B5 (CPP-08, CPP-09): complete, reviewed (reviewer: 1 must-fix, a
  wrong claim that a deleted copy constructor causes a double free; ~15
  should-fix; all applied). Examples `cpp/copy-move/buffer` (incl. a
  verified predict-the-output exercise), `cpp/rule-of-five/handle` (fake C
  API, Rule-of-Five handle, Rule-of-Zero `Session`/`UniqueConnection`,
  exercise answer `roster.hpp`); flawed `rule-of-five/double-free`. Search
  check: "invariant" now expects `/cpp/classes-and-access/`; the nonsense
  query is `qjzvwk` (Pagefind prefix-matched the word "x" in `xqzvwk`).
- P3-B6 (CPP-10, CPP-11): complete, reviewed (reviewer: 0 must-fix, 8
  should-fix, 7 nits; all applied except one list-formatting nit that
  matches earlier pages). Notable fixes: moved-from `Report` state now
  documented; NVI hiding caveat; `noexcept` mismatch example removed (it is
  a hard error, not a silent new function). Examples
  `cpp/inheritance/notifier-interface`, `cpp/composition/report-formatter`
  (test proves the before hierarchy and the after composition render
  identically); flawed `inheritance/no-virtual-destructor`,
  `inheritance/slicing`. Checks (all run): check 0 errors, 22 pages;
  Vitest 69 passed; coverage OK; build OK; links 21 pages, 0 broken;
  diagrams 15 parsed; search OK; C++ 27 tests on gcc-debug, clang-debug,
  asan-ubsan. Same checks rerun after the review fixes: all passed.
- P3-B7 (CPP-12, CPP-13): complete, reviewed (reviewer: 0 must-fix, 9
  should-fix, 6 nits; all applied except the deque `end()` wording, which
  the reviewer judged acceptable). Examples `cpp/containers/member-index`
  (vector + unordered_map + multimap index storing positions; deque + set
  waitlist), `cpp/templates/pricing` (virtual `PricingRule` vs
  `PricingRuleLike` concept, function and class templates); flawed
  `containers/dangling-after-growth`. Compiler behaviour cited on the CPP-13
  page was observed with GCC 11.4 / Clang 14 (an unconstrained template
  silently accepts a `double`-returning rule). Checks (all run): check 0
  errors, 24 pages; Vitest 69; coverage OK; build OK; links 23 pages, 0
  broken; diagrams 15; search OK; C++ 31 tests on gcc-debug, clang-debug,
  asan-ubsan. Same checks rerun after the review fixes: all passed.

- P3-B8 (CPP-14, CPP-15, CPP-16): complete, reviewed (reviewer: 6 must-fix,
  10 should-fix, all applied; no factual errors found against the verified
  build facts). Examples `cpp/errors/parse-member-id` (variant/optional and
  exception styles over one noexcept parser), `cpp/building/two-file-library`
  (plain self-contained CMakeLists.txt; renamed from `cpp/build/…` because the
  download archive skips directories named `build`; curriculum entry updated),
  `cpp/testing/loan-rules` (boundaries, failure paths, exercise answer, CTest
  label `loan-rules`). New CMake helper `lld_add_output_test` registers an
  output comparison for a target defined in a plain CMakeLists.txt. All
  compiler, linker, UBSan, ASan, and CTest messages quoted on the pages were
  produced on the build machine. UBSan found a real signed overflow in
  `late_fee_cents(INT_MAX)`; the limit is now a documented precondition in
  `fines.hpp`. ASan did not report the flawed CPP-12 example (the read
  happens inside libstdc++; explanation stated as unconfirmed on the page).
  ORI-05's C++23 callout now names `std::variant`. Checks (all run after the
  review fixes unless noted): check 0 errors, 27 pages; Vitest 69;
  coverage OK; build OK; links 26 pages, 0 broken; diagrams 17;
  search OK; C++ 36 tests on gcc-debug, clang-debug, asan-ubsan.
  Known gap: `example.json` `kind` values are not validated (a wrong kind,
  `test-only`, passed every check before it was corrected by hand).

- P3-B9 (MOD-01, MOD-02, MOD-03): complete, reviewed (reviewer: 3 must-fix,
  9 should-fix, all applied). Examples
  `modeling/responsibilities/library-loans` (Catalog, MemberAccount,
  LoanLedger, LoanDesk coordinator; 6 tests, a `not_on_shelf` refusal test
  added after review), `modeling/kinds/money-and-member` (Money and
  EmailAddress values, Member entity with a balance invariant,
  LateFeeService), `modeling/identity/member-id` (strong IDs, `std::hash`,
  identity vs details, compile-time checks of the type design), and flawed
  `flawed/modeling/entity-equality` (defaulted `==` on an entity duplicates
  a member on save; run once by hand, returned 2; not run as a test).
  Section `modeling` now in search filters. Checks (all run after the
  review fixes): check 0 errors, 30 pages; Vitest 69; coverage OK; build
  OK, 29 pages; links 29 pages, 0 broken; diagrams 19; search OK; C++ 44
  tests on gcc-debug, clang-debug, asan-ubsan (includes the MOD-04 example
  started for P3-B10).

- P3-B10 (MOD-04, MOD-05, MOD-06): complete, reviewed (reviewer: 5 must-fix,
  8 should-fix, all applied; where prose overstated test coverage, the tests
  were strengthened to match). Examples
  `modeling/relationships/course-catalog` (all five relationship kinds;
  `Course` deletes its copy operations because
  `std::is_copy_constructible_v` reported `true` for a class with a
  `vector<unique_ptr<…>>` member on both compilers),
  `modeling/lifecycle/order-lines` (multiplicities as types, state-dependent
  1..* rule, draft/placed/shipped/cancelled lifecycle),
  `modeling/invariants/bank-free-account` (five numbered invariants,
  `invariants_hold()` under `assert`; the curriculum name was read as "a
  basic, fee-free account with no overdraft"), and flawed
  `flawed/modeling/public-setters` (run once by hand: exit 1, negative
  balance; not run as a test). Sanitizer and compiler finds during the batch:
  Clang `-Wdangling-gsl` and ASan stack-use-after-scope both caught
  `LLD_CHECK_EQ` binding a reference into a temporary (fixed in the tests).
  Checks (all run after the review fixes): check 0 errors, 33 pages; Vitest
  69; coverage OK; build OK, 32 pages; links 32 pages, 0 broken; diagrams 22;
  search OK; C++ 50 tests on gcc-debug, clang-debug, asan-ubsan (includes the
  MOD-07 example started for P3-B11).

- P3-B11 (MOD-07, MOD-08): complete, reviewed (reviewer: 7 must-fix,
  10 should-fix, all applied). Example `modeling/concepts/event-tickets`
  (first iteration of nine noun classes, compiled as an OBJECT library and
  never run; second iteration `Event` + `BoxOffice` with IDs and values; six
  tests). Review fixes changed code: `Event::reserve` now refuses a count
  below 1 and `release_one` does nothing at zero sold, with a new test, so
  the page's "guards the seat count" claim is true. ASan caught a test that
  read through `office.summary(show)->` inside `LLD_CHECK_EQ`; fixed with a
  `summary_of` helper. MOD-08 reuses course-catalog and library-loans; its
  notation diagram follows Mermaid's rules (`*`/`$` classifiers go at the
  end of a member; pointer types are written in words, since `*` is a
  classifier). Stereotype `<<value object>>` is now used consistently.
  Checks (all run after the review fixes): check 0 errors, 35 pages; Vitest
  69; coverage OK; build OK; links 34 pages, 0 broken; diagrams 28; search
  OK; C++ 52 tests on gcc-debug, clang-debug, asan-ubsan (includes the MOD-09
  example started for P3-B12). Mermaid rendering (as opposed to parsing) of
  the classifiers was not inspected visually.

- P3-B12 (MOD-09, MOD-10): complete, reviewed (reviewer: 3 must-fix,
  12 should-fix; 14 applied, 1 checked and needed no change: the
  cross-lesson references to `HoldQueue` and the order's `logic_error`
  exist). Examples `modeling/sequence/checkout-book` (kiosk with four
  collaborators; happy path, three refusals, and a printer failure after
  the loan is recorded; 5 tests, one per path) and `modeling/state/loan-status`
  (`enum class` + one `switch` per event, no `default:`; event functions
  `[[nodiscard]]`; tests cover all 16 state/event cells and check that
  refusals change nothing; `flags.hpp` shows the three-`bool` alternative).
  The `-Wswitch` claim was checked by hand with a three-line file on GCC 11.4
  and Clang 14 (both warned). The search check's `unique_ptr` and
  `std::unique_ptr` expectations were changed from `/glossary/` to
  `/cpp/smart-pointers/`: the glossary fell to 6th for `std::unique_ptr`
  as lessons were added; tokenisation still works.

## Phase 4 batches

- P4-B1 (REQ-01 workflow, REQ-02 clarification questions, REQ-03 scope):
  complete, reviewed (reviewer: 3 must-fix, 12 should-fix; 14 applied; one
  was not needed: it asked to soften "The Modeling section covered", but
  that section is already published). No C++ examples. The facts of the
  running example are now fixed in docs/running-example-print-release.md
  (question log Q1–Q17, goals G1–G3, scope S1–S6 and X1–X8, provisional
  class names). Later batches must follow it. Added 6 glossary terms:
  assumption, clarification-question, context-diagram, scope, scope-creep,
  stakeholder. Diagrams: workflow-with-artifacts,
  question-category-map, print-release-context. Checks (run after the
  fixes): `npm run validate` exit 0; 40 pages; Vitest 69; links 39 pages,
  0 broken; 37 diagrams parsed; search OK; C++ 54/54.
- P4-B2 (REQ-04 functional/non-functional, REQ-05 assumptions, REQ-06 use
  cases): complete, reviewed (reviewer: 10 numbered findings plus 5 small
  points; all applied except table spacing, which prettier already accepts).
  New example `requirements/acceptance/print-release` (HeldJobs,
  QuotaAccount/Quotas, ReleaseStation behind BadgeDirectory/PrintServer;
  11 tests named AC-1.1 – AC-4.2; `Office` fixture copy deleted). Known
  gaps kept on purpose for REQ-10: UC-5/FR-6 (set quota) not implemented;
  NFR-5 values are constants (stated on REQ-04 and REQ-06). Canon doc gained
  Q18–Q22 and the UC/AC list. Glossary: constraint, user-story (49 terms).
  Diagrams: print-release-use-cases, release-held-jobs-sequence. Checks
  (after fixes): example builds without warnings and passes on gcc-debug,
  clang-debug, asan-ubsan; `npm run validate` exit 0; 43 pages; Vitest 69;
  links 42 pages, 0 broken; 39 diagrams parsed; search OK; C++ 56/56.
- P4-B3 (REQ-07 quality constraints, REQ-08 invariants and failures):
  complete, reviewed (reviewer: 10 findings, all applied; its suggested
  output figure 494 was corrected to 492). New example
  `requirements/failures/printer-offline` (PrintJob first_page/pages,
  HeldJobs::keep_unprinted with strong guarantee, QuotaAccount refund and
  validated grant, BadgeSystemUnavailable / PrintServerUnavailable boundary
  contract, release stops after a printer problem; 11 tests named F-x / I-x,
  including F-7 through the station). Clang's -Wdangling-gsl caught a real
  dangling reference in two test lines (reference into a temporary vector
  inside LLD_CHECK_EQ); fixed. Glossary: failure-scenario, idempotency
  (definedIn ADV-09), order-of-magnitude-estimate (52 terms). Diagram:
  held-job-failure-states. Canon doc: I/F lists, REQ-09 decisions.
  Checks (after fixes): example builds without warnings and passes on
  gcc-debug, clang-debug, asan-ubsan; `npm run validate` exit 0; 46 pages
  (includes REQ-09 draft); Vitest 69; links 45 pages, 0 broken; 40
  diagrams parsed; search OK; C++ 58/58.
- P4-B5 (PRN-01 encapsulation and abstraction, PRN-02 cohesion and
  coupling, PRN-03 separation of concerns): complete, reviewed (three
  independent Sonnet reviews; all must-fix findings and nearly all
  suggestions applied). New `principles` section and examples
  `principles/encapsulation/thermostat` (plus `with_rest` minimum-rest
  change), `principles/coupling/invoice` (global VAT table before; TaxRates,
  Invoice with its own rate, Invoicing with deleted rvalue constructor,
  render_text after), `principles/soc/report-generator` (one tangled
  function before; parse/rule/format/orchestration after, text and CSV).
  Pages use bad/good/great callouts, ClassOutlines, and one flowchart or
  component diagram each. Writing PRN-03 found that the old report function
  accepts negative times, empty names, and empty weeks (checked by
  compiling it); the new parser refuses them and a test keeps it so.
  Sketches on the pages (PRN-02 tax_exempt, PRN-03 "split by step" and the
  late-fee exercise) were syntax-checked with g++ and clang++ only.
  Glossary: information-hiding, leaky-abstraction, separation-of-concerns.
  Checks: all principles examples build without warnings and pass on
  gcc-debug, clang-debug, asan-ubsan; `npm run validate` exit 0; 53 pages;
  Vitest 72; links 52 pages, 0 broken; 46 diagrams parsed; C++ 72/72.
- P4-B6 (PRN-04 composition and interfaces, PRN-05 DRY/KISS/YAGNI, PRN-06
  Law of Demeter): complete, reviewed (three independent Sonnet reviews;
  all must-fix findings and nearly all suggestions applied). Examples
  `principles/interfaces/shipping-cost` (Order subclass per combination
  before; ShippingRate interface, final rates, FreeAbove decorator with
  deleted moves, ShippingOptions after), `principles/dry/discount-rules`
  (till/receipt rounding disagreement and a flag-driven merged discount
  before; percent_of plus separate rules after; the new rounding moves
  some staff and student prices by a cent, stated on the page),
  `principles/demeter/order-shipping` (train-wreck dispatcher that sends
  gifts to the buyer and awards points on every call, both pinned by
  tests; tell-don't-ask Order/Customer/Membership after). Sketches
  (shipping LockerRate, rule engine, late fees, library desk exercise,
  December points) syntax-checked with g++ and clang++ only. Glossary:
  composition, variation-point, dry, wrong-abstraction, kiss, yagni,
  law-of-demeter. Checks: principles examples build without warnings and
  pass on gcc-debug, clang-debug, asan-ubsan; `npm run validate` exit 0;
  56 pages; Vitest 72; links 55 pages, 0 broken; 49 diagrams parsed; C++
  80/80.
- P4-B7 (PRN-07 dependency injection, PRN-08 SRP): complete, reviewed (two
  independent Sonnet reviews; all must-fix findings and nearly all
  suggestions applied). Examples `principles/di/alarm-clock` (hidden
  system_clock and buzzer before, compiled only; Clock and Bell
  interfaces, SystemClock/TerminalBell devices, FakeClock/RecordingBell
  fakes, deleted rvalue-clock constructor checked by static_assert after;
  stop() skips today's alarm) and `principles/srp/payroll` (one Employee
  class whose shared overtime helper made finance's Sunday rule change
  operations' workload report, pinned by a test; Timesheet facts plus
  pay, workload, and bank_export after). ClassOutline gained a
  `namespace` box kind (constants and free functions; Vitest test added;
  D-014 note). Sketches (BothBells, weekend wake time, Till exercise, bank
  v2 format) checked with g++ and clang++ only. Glossary: test-double,
  composition-root, single-responsibility. Checks: principles examples
  build without warnings and pass on gcc-debug, clang-debug, asan-ubsan;
  `npm run validate` exit 0; 58 pages; Vitest 73; links 57 pages, 0
  broken; 50 diagrams parsed; C++ 82/82.
- P4-B8 (PRN-09 open/closed, PRN-10 Liskov substitution): complete,
  reviewed (two independent Sonnet reviews; all must-fix findings and
  nearly all suggestions applied). Examples `principles/ocp/tax-rules`
  (Region enum and switch before; Rates data, TaxRule interface with
  RateRule and ExemptBelowRule, TaxCalculator closed against new regions
  after; a test checks that adding a region leaves others unchanged) and
  `principles/lsp/read-only-collection` (Chart derived from Playlist with
  throwing overrides before, pinned by a test; read-only SongList
  interface, Playlist and Chart implementations, one contract test run
  against both, static_asserts after). Sketches (regions-as-data,
  MinimumPerLineRule, Rectangle/Square) compiled and run with g++ and
  clang++ only. Recorded: GCC 11 warns on a missing designated-initializer
  field with -Wextra, Clang 14 does not. Glossary: open-closed,
  liskov-substitution, contract. Checks: principles examples build without
  warnings and pass on gcc-debug, clang-debug, asan-ubsan; `npm run
  validate` exit 0; 60 pages; Vitest 73; links 59 pages, 0 broken; 52
  diagrams parsed; C++ 88/88 (includes the PRN-11 example, written
  ahead).
- P4-B9 (PRN-11 interface segregation, PRN-12 dependency inversion):
  complete, reviewed (two independent Sonnet reviews; all must-fix
  findings and nearly all suggestions applied). Examples
  `principles/isp/device-driver` (fat Device interface with a probe that
  throws from three functions before, pinned by a test; Thermometer,
  Hygrometer, Updatable role interfaces, ClimateBoard implementing all
  three with one id() override, static_asserts that a probe cannot reach
  the roll-out) and `principles/dip/order-repository` (four modules, each
  its own static library with its own include directory: kv_store,
  orders with the OrderRepository interface it owns, kv_orders adapter,
  and before; the rules' tests link only the orders library; a test
  checks the old and new designs store identical rows). The claim that
  orders/ cannot include kv_store.hpp was checked by hand with g++ only.
  ISP concept sketch compiled with g++ and clang++ only. The ISP and DIP
  statements are now paraphrased, not quoted. Glossary:
  interface-segregation. Checks: principles examples build without
  warnings and pass on gcc-debug, clang-debug, asan-ubsan; `npm run
  validate` exit 0; 62 pages; Vitest 73; links 61 pages, 0 broken; 54
  diagrams parsed; C++ 93/93 (includes the PRN-13 example, written
  ahead).
- P4-B10 (PRN-13 cost of unnecessary abstraction, PRN-14 refactoring
  toward principles): complete, reviewed (two independent Sonnet
  reviews; all must-fix findings and nearly all suggestions applied).
  Examples `principles/overengineering/greeting` (one welcome-message
  requirement built twice: 9 types and 148 lines through interfaces, a
  config, a one-kind factory, and a service, versus a struct and one
  function in 28 lines; a test checks both give the same text;
  MessageSender is the one interface that earns its place) and
  `principles/refactoring/rental-statement` (v1 monolithic statement, v2
  extracted rules and money format, v3 Statement value split from text
  plus a quote feature; a characterization test pins the exact text for
  all three versions with LLD_CHECK_EQ; unit tests per rule). The
  Spanish-greeting sketch and the library-fines exercise code were
  compiled and run with g++ and clang++ only, not as examples. Glossary:
  speculative-generality, refactoring, characterization-test. PRN-13 now
  links to PRN-14. Checks: principles examples build without warnings
  and pass on gcc-debug, clang-debug, asan-ubsan; `npm run validate`
  exit 0; 64 pages; Vitest 73; links 63 pages, 0 broken; 58 diagrams
  parsed; C++ 95/95.

## Phase 5 batches

- P5-B1 (PAT-00 how to study design patterns, PAT-21 Strategy, PAT-22
  Template Method): complete, reviewed (three independent Sonnet
  reviews; all must-fix findings and most suggestions applied).
  PAT-00 at `/patterns/`: problem/forces/solution/consequences, a
  taxonomy diagram (architectural, classic families, C++ idioms), a
  requirement-wording table with a "try first" column, frequency
  groups stated as our judgement, zero-to-two patterns with
  bad/good/great callouts, the pattern-page layout, a catalogue that
  links only written pages, two exercises. Examples
  `patterns/strategy/ticket-assignment` (renamed from shipping-pricing,
  recorded in curriculum.md: enum+switch desk, AssignmentRule interface
  with RoundRobin/LeastBusy/SkillMatch, std::function and concept-based
  template forms; tests compare every rule with the old switch
  branches) and `patterns/template-method/data-import` (two copied
  import functions whose checks drifted, pinned by tests; NVI Importer
  with private virtual steps and a hook; CSV and key-value formats).
  The pure-virtual-call-from-constructor claim was tested with g++ and
  clang++ in /tmp only. Glossary: strategy-pattern,
  template-method-pattern, non-virtual-interface, fragile-base-class.
  Checks: patterns examples build without warnings and pass on
  gcc-debug, clang-debug, asan-ubsan; `npm run validate` exit 0; 67
  pages; Vitest 73; links 66 pages, 0 broken; 62 diagrams parsed; C++
  99/99.

- P5-B2 (PAT-20 State, PAT-14 Command): complete, reviewed (Sonnet
  reviews; all must-fix findings and most suggestions applied). Examples
  `patterns/state/document-workflow` (status enum + switches before;
  state classes owned through unique_ptr, transitions return the next
  state; approve allocates before recording the last approval, so a
  failed allocation changes nothing; std::variant form discussed) and
  `patterns/command/text-editor-undo` (snapshot undo before; Command
  interface with Insert/Erase/Group, Editor history as std::deque;
  all-or-nothing groups; std::function form compared). Glossary:
  state-pattern, command-pattern. PAT-00 catalogue and requirement table
  link both pages.
- P5-B3 (PAT-19 Observer, PAT-17 Mediator): Observer complete and
  reviewed (Opus review; all six must-fix findings applied, including a
  new test, a_nested_round_does_not_remove_entries_under_the_outer_one,
  which was checked to fail when the sweep ignores the depth: it printed
  `third:ACME third:ACME`). Example `patterns/observer/stock-ticker`
  (direct-call Ticker before; RAII move-only Subscription holding a
  weak_ptr to the feed's list; cancel marks, sweep at outermost round;
  10 tests) and flawed `flawed/observer/dangling-observer` (ASan
  stack-use-after-scope with g++ and clang++; detach-during-notify
  skips one listener and calls another twice, container-overflow only
  with `-D_GLIBCXX_SANITIZE_VECTOR`). Mediator: example
  `patterns/mediator/chat-room` (pairwise-linked members before;
  ChatRoom owns participants through unique_ptr, all delivery rules in
  `wants`, posts during a delivery queued, join/leave refused during a
  delivery; 9 tests); queue claim checked by a scratch mutation
  (immediate delivery made 3 tests fail); exercise answers (Archive,
  MessageLog, deferred leave) compiled and run under ASan/UBSan in
  /tmp only. Mediator complete and reviewed (Opus review: fixed a
  heap-use-after-free when `leave` was given the leaving participant's
  own `name()` (now by value; regression test added and confirmed to
  fail under ASan with the old signature); corrected the exercise-3
  deferred-leave sketch (one name at a time, `from` filter, clear on
  exception), rechecked with g++ and clang++ under ASan/UBSan; wording
  fixes on join exceptions, muting, stored-room costs, Observer vs
  Mediator). Glossary:
  observer-pattern, mediator-pattern. Checks: patterns examples build
  without warnings and pass on gcc-debug, clang-debug, asan-ubsan (12
  patterns tests); `npm run validate` exit 0; 72 pages (incl. the PAT-01
  draft); Vitest 73; links 71 pages, 0 broken; 77 diagrams parsed; C++
  109/109.
- P5-B4 (PAT-01 Factory Method, PAT-02 Abstract Factory): complete.
  Example `patterns/factory-method/document-export` (two drifted
  if-chains before; factory function, registry of std::function makers
  owned by the app, classic ReportWriter with a private virtual
  create_exporter; 11 tests, all presets). Factory Method complete and
  reviewed (Opus review: corrected the registry's error-timing claim,
  the "formats need options" change, the Q3 snippet (add returns void),
  the AsciiDoc answer's "nothing else changes", requirement-failure
  list (adds NFR-1), sequence diagram (export_as participant); free
  functions moved to a `namespace global` outline box). Template Method
  outline fixed too: its private member functions were marked `-`
  (data members); now `+` with a "private" note. Example
  `patterns/abstract-factory/ui-theme-widgets` (before: screens branch on
  the UI and the HTML login screen draws a text checkbox; after:
  WidgetFactory with make_button/make_checkbox, TextWidgets and
  HtmlWidgets, widgets_for chooser, Screen owns unique_ptr<Widget>,
  non-copyable widgets, a fake family in tests; 8 tests, all presets).
  Exercise answers (Field kind, Markdown family) and the "missing pure
  virtual is rejected where an object is created" claim compiled in
  /tmp only. Abstract Factory complete and reviewed (Opus review: fixed
  "only way to get a widget" overclaims (concrete classes are public;
  now explained, with the private-header option), the one-kind misuse
  bullet (contradicted the Factory Method page), "no existing test
  changes" (expected output does), the trade-off table cells, a wrong
  screens.hpp comment; Screen added to the outline). Glossary:
  factory-function, factory-method-pattern, abstract-factory-pattern.
  Catalogue and requirement rows added in PAT-00; Factory Method linked
  from Strategy and Template Method. Checks: 16 patterns tests on all
  three presets; `npm run validate` exit 0; 73 pages; Vitest 73; links
  72 pages, 0 broken; 80 diagrams; C++ 113/113.
- P5-B5 (PAT-03 Builder, PAT-04 Prototype): complete. Builder: example
  `patterns/builder/http-request` (RequestBuilder with required method
  and URL in the constructor, chained steps, `build() const` that
  collects every problem; HttpRequest with a private constructor;
  designated-initializer `get()`; 11 tests). Opus review fixed: URL
  header injection (spaces, control characters, `#`, user info now
  refused; `?` without a path handled), "safe" replaced by
  "idempotent", the false "designated initializer cannot force a
  field" claim, moved-from and "cannot change" wording, locale-free
  ASCII checks, missing rule tests. Prototype: example
  `patterns/prototype/shape-palette` (Shape with virtual
  `clone()` returning unique_ptr, protected copy, deleted assignment;
  final Circle/Label; deep-copying Group; Palette of prototypes;
  dynamic_cast before; std::variant alternative; 10 tests). Opus review
  fixed: the false recursive-variant claim, a static_assert that proved
  nothing, AnyShape's shallow const and moved-from copy, the sequence
  diagram (new Group participant), allocation wording. Scratch-only
  checks: covariant unique_ptr rejected, missing clone override slices
  silently, shared_ptr exercise and fix, AnyShape, recursive variant.
  Glossary: builder-pattern, prototype-pattern, deep-copy. Catalogue and
  requirement rows in PAT-00; Builder/Prototype linked from Factory
  Method, Abstract Factory, Builder. Checks: 20 patterns tests on all
  three presets; `npm run validate` exit 0; 75 pages; Vitest 73; links
  74 pages, 0 broken; 84 diagrams; C++ 117/117.
- P5-B6 (PAT-05 Singleton, PAT-34 When patterns hurt): complete.
  Singleton: example `patterns/singleton/config` (before::Config
  function-local-static singleton read inside total_cents; after:
  ShopSettings plain data, parse_settings naming the line, Checkout
  taking settings by value; 7 tests). Opus review fixed: restore-line
  overclaim, "mutex in every getter", destruction-order wording,
  init-order note (constexpr/constinit, ASan option), retry after a
  throwing constructor, dangling `const&` example, signal-handler
  wording, exercise `Checkout(const Clock&&) = delete` (scratch
  compiled), FR-1 wording, int-overflow comment in `price`, duplicate
  keys documented. When patterns hurt: example
  `patterns/overuse/pattern-soup` (singleton service, one-strategy
  Strategy, two-string Builder, Factory, one-listener Observer, shared
  `shared_ptr<ReminderContext>`; after: pure `reminders_due` and
  `send_reminders` through MailSender; 6 tests; 188 vs 39 lines). Opus
  review fixed: diagram arrow style and four sharers, atomic-counter
  overclaim (shared sender still races), protected-copy wording,
  `make_shared<const T>`, text-message change overclaim, thread hand-off,
  exercise Observer verdict. Scratch-only: Clang TSan race on
  `++context_->sent` (none for the after version), ASan
  stack-use-after-return for a missing reset(), Alerter exercise answer.
  Glossary: singleton-pattern, shared-mutable-state. Links: Singleton
  from PAT-00, Abstract Factory, dependency injection; PAT-34 from
  PAT-00 and Singleton. Checks: 24 patterns tests on all three presets;
  `npm run validate` exit 0; 77 pages; Vitest 73; links 76 pages, 0
  broken; 87 diagrams; C++ 121/121 (includes the new Adapter example,
  built early for P5-B7).
- P5-B7 (PAT-06 Adapter, PAT-07 Bridge, PAT-10 Facade): complete.
  Adapter: example `patterns/adapter/legacy-payment-gateway` (stub
  vendor oldpay::Terminal, OldPayGateway object adapter, checkout with
  a fake gateway; 6 tests). Opus review fixed: diagram attribute,
  `?:` chains replaced by a switch (display_amount now throws for
  negative cents), copy-assign static_assert, idempotency and
  unknown-outcome note, standard library adaptors section, smaller
  wording fixes. Bridge: example `patterns/bridge/shape-renderer`
  (6 one-per-combination classes before; Shape and Canvas hierarchies
  after; RecordingCanvas tests; 8 tests). Page includes per-call vs
  stored implementor and a PImpl section (scratch-verified incomplete
  type error and suppressed moves). Opus review fixed: class counts
  (concrete only; no saving at 3×2), degenerate-Bridge wording for
  PImpl, SVG default stroke/text-anchor limits, moved-from PImpl,
  thread wording. Facade: example `patterns/facade/home-theater`
  (five devices enforcing their own rules; before: two clients, one
  forgetting the amplifier input; HomeTheater borrowing the devices,
  settings checked in the constructor, title checked before any
  change; 10 tests). Opus review fixed: exception kinds, "callers know
  only the facade", ownership overclaim, data-race wording, scope
  questions, outline. Glossary: adapter-pattern, bridge-pattern,
  facade-pattern. Links added from PAT-00 (both tables), Abstract
  Factory, Singleton, Mediator, DIP, and between the three pages.
  Checks: 30 patterns tests on all three presets; `npm run validate`
  exit 0; 80 pages; Vitest 73; links 79 pages, 0 broken; 92 diagrams;
  C++ 125/125.
- P5-B8 (PAT-08 Composite, PAT-09 Decorator): complete; both pages
  complete and reviewed (Opus). Composite: example
  `patterns/composite/file-tree` (before: value struct with a vector per
  kind; after: Node/File/Folder, `add(unique_ptr<Node>&&)` with null,
  duplicate, and cycle checks; observer parent pointers; non-copyable,
  non-movable nodes; 8 tests). Scratch-only (not kept): by-value add
  leaves a dangling folder (ASan heap-use-after-free, GCC and Clang),
  variant value tree, size() exercise answer with overflow check.
  Review fixed: variant incomplete-type conformance callout, "compared"
  overclaim, before-usage now shows the lost order, use-after-move
  explanation, docs size timing, uniformity/safety wording, recursion
  and cycle wording. Decorator: example `patterns/decorator/data-stream`
  (before: RecordWriter with options; after: Sink, MemorySink,
  SinkDecorator owning the next sink, RleSink, XorSink (not secure),
  CountingSink; 6 vs 48 bytes by order; 8 tests). Scratch-only:
  wrong-order read-back 271 bytes, inner count 6. Review fixed: chain
  diagram borrow arrow, virtual destructor, slicing wording, security
  caveats (compress-then-encrypt, checksum vs MAC), Chain of
  Responsibility and streambuf wording, std::function and template
  forms, finish forwarding for buffering decorators. Also fixed a
  ClassOutline bug on Bridge, Facade, Composite, and Decorator: the
  pages passed `title=` (ignored) instead of `caption=`. Glossary:
  composite-pattern, decorator-pattern. Links: PAT-00 rows, Bridge,
  Prototype, Adapter, Composite. Checks: 34 patterns tests on all
  three presets; `npm run validate` exit 0; 82 pages; Vitest 73; links
  81 pages, 0 broken; 96 diagrams; C++ 129/129.
- P5-B9 (PAT-12 Proxy, PAT-11 Flyweight): complete; both pages
  complete and reviewed (Opus). Proxy: example `patterns/proxy/lazy-image`
  (before: load every image; after: LazyImage virtual proxy with mutable
  unique_ptr, null and size checks, unload; 9 tests). Scratch-only:
  ProtectedImage exercise answer (0 loads refused, 1 allowed). Review
  fixed: thread-safety list, strong guarantee, virtual destructor,
  unique_ptr vs optional, shared_ptr interface change, error types.
  Flyweight: example `patterns/flyweight/glyph-cache` (before: every
  Character holds its own mask; after: immutable non-copyable Glyph,
  GlyphCache in a std::map, PlacedGlyph observer plus x, y, colour;
  1107 characters, 16 glyphs, 6016 vs 285632 mask bytes; 7 tests).
  Scratch-only: sizeof Character 88, PlacedGlyph 24 (GCC 11, Clang 14,
  x86-64 libstdc++). No memory or speed measured. Review fixed: object
  diagram caption counts, std::string sharing claim (now SSO), vector
  of non-movable Glyph, lock scope, FR-3 wording, bold/italic change
  scope, exercise sizes and landmark ids. Glossary: proxy-pattern,
  flyweight-pattern. Links: PAT-00 rows, Proxy -> Flyweight. Checks:
  38 patterns tests on all three presets; `npm run validate` exit 0;
  84 pages; Vitest 73; links 83 pages, 0 broken; 100 diagrams; C++
  133/133.
- P5-B10 (PAT-13 Chain of Responsibility, PAT-16 Iterator): complete;
  both pages complete and reviewed (Opus). Chain: example
  `patterns/chain/support-escalation` (before: one route() with level
  flags; after: Handler base with non-virtual `[[nodiscard]] handle()`
  looping over `unique_ptr` links and protected virtual `try_handle`,
  four handlers, SupportDesk with triage fallback and count; RuleDesk as
  a vector of std::function rules checked against the chain; 7 tests).
  Scratch-only: classic forwarding handler that forgets to forward
  (prints "nobody", no warnings); exercise FinanceQueue and
  GuaranteedDesk. Review fixed: RoutingRule wording, flawed-example
  base made explicit, FR-3 claim, list-vs-linked table, thread claim,
  exercise threshold coupling, Manager no longer "refunds $0.00" (all
  three versions). Iterator: example `patterns/iterator/ring-buffer`
  (before: exposed storage plus oldest index; after: RingBuffer<T> with
  a const forward iterator over logical positions, static_asserts for
  std::forward_iterator and forward_range, generic average(), push()
  invalidates all; 6 tests). Scratch-only: stale iterator reads 22
  (ASan/UBSan clean); Inventory and Playlist exercise answers (GCC
  only; Clang 14 with libstdc++ 12 rejects std::views). Review fixed:
  find_if demo now distinguishes orders, category tags needed for
  bidirectional/random access, ITER_CONCEPT wording, C++23 range-for
  temporary caveat, invalidation wording. Glossary:
  chain-of-responsibility-pattern, iterator-pattern. Links: PAT-00
  rows, Decorator -> Chain, Composite -> Iterator. Checks: 42 patterns
  tests on all three presets (44 with the P5-B11 Memento example);
  `npm run validate` exit 0; 86 pages; Vitest 73; links 85 pages, 0
  broken; 102 diagrams; C++ 139/139.
- P5-B11 (PAT-18 Memento, PAT-15 Interpreter): complete; both pages
  complete and reviewed (Opus). Memento: example
  `patterns/memento/editor-snapshots` (before: Canvas with public
  shapes()/set_shapes(), History saves shapes only, so a background
  added later is not undone; after: Canvas groups undoable state in a
  private Document, nested Canvas::Snapshot with private contents and
  Canvas as friend, restore copies then moves (static_assert nothrow
  move-assign), view state (zoom, selection) not undone but selection
  repaired; History with undo/redo via one step() that keeps the strong
  guarantee, growing by doubling; 7 tests). Scratch-only: deque-limited
  History exercise answer (ASan/UBSan clean). Review fixed: Snapshot
  placement and nested-class access, failed-change checkpoint cost,
  id-reuse wording, dangling-pointer misuse, label row in the
  Memento/Command table, reserve growth, diagram/outline omissions.
  Interpreter: example `patterns/interpreter/boolean-rules` (before: a
  table of all_of/none_of rows, 4 rows for one nested rule; after:
  Expression tree Fact/Not/And/Or with evaluate and describe,
  recursive-descent parser with known-fact check, positions,
  max_depth 50 and max_length 1000, RuleSet now explicitly move-only;
  8 tests). Scratch-only: xor exercise answer (ASan/UBSan clean).
  Review fixed: table-change wording, short-circuit walk-through, C++
  `^` precedence, RuleSet copy, describe round-trip limit, limit
  wording, depth tests for `(`. Glossary: memento-pattern,
  interpreter-pattern. Links: PAT-00 rows, Command -> Memento (2),
  State -> Memento. Checks: 48 patterns tests on all three presets
  (including the P5-B12 Visitor example); `npm run validate` exit 0;
  88 pages; Vitest 73; links 87 pages, 0 broken; 106 diagrams; C++
  143/143.
- P5-B12 (PAT-23 Visitor): complete and reviewed (Opus). Example
  `patterns/visitor/expression-tree` (before: plain nodes and
  dynamic_cast-chain functions; Negate added later, variables() not
  updated, silently misses y; classic: Visitor with one visit per node,
  accept on each node, Evaluator/Printer/VariableCollector hidden
  behind free functions; variant: plain structs in std::variant,
  std::visit with overloaded lambdas and deduction guide; 5 tests incl.
  both forms agree). Scratch-only: Subtract added without updating
  operations (GCC errors quoted), count_nodes answer (GCC and Clang,
  also std::visit<R>), aggregate CTAD check (Clang 14 refuses without
  the guide). Review fixed: double-dispatch compile-time vs run-time
  wording, std::visit cost wording, Node struct vs alias, expression
  problem definition, slicing wording, exact GCC message. Glossary:
  visitor-pattern, double-dispatch. Links: PAT-00 rows, Composite (2),
  Iterator, Interpreter (3) -> Visitor. Checks: 48 patterns tests on
  all three presets; `npm run validate` exit 0; 90 pages (with the
  PAT-26 draft); links 89 pages, 0 broken; 109 diagrams; C++ 143/143.
- P5-B13 (PAT-24 – PAT-26 comparison pages): complete and reviewed
  (Opus, one review per page). No new examples; each page reuses
  regions of earlier compiled examples. PAT-26 Decorator vs Proxy
  (purpose, decision flowchart, who creates, ownership, blurred cases,
  classify three wrappers); PAT-25 Adapter vs Bridge (retrofit vs
  designed separation, who designs the interface, both class
  structures in one diagram, where they meet, classify three designs);
  PAT-24 Factory Method vs Abstract Factory vs Builder (which class /
  which family / how to assemble, comparison table, decision
  flowchart, how they combine, four scenarios). Review fixes included
  Q1 wording (extra functions do not make an adapter), lifetime reason
  for borrowing (stored pointer, not the reference), "bridge pays off
  when both sides vary", builder "built again" over-claim (also fixed
  in builder.mdx and the request_builder.hpp comment). Links: PAT-00
  lists the comparison pages under the catalogue; Decorator, Proxy,
  Adapter, Bridge, Factory Method, Abstract Factory, Builder now link
  their comparison page.
- Site-wide fix: `Exercise`'s `level` prop is a heading level (2–4),
  but 22 pattern pages passed `level="intermediate"` and similar
  (rendering invalid `<hintermediate>` elements) and 5 exercises passed
  `level={1}` (a second h1). String levels were removed (default h3,
  under `## Exercise`); `level={1}` became 2, or the default under
  PAT-00's `## Exercises`. Exercise.astro now throws at build time for
  any other level. Checks: `npm run validate` exit 0; 92 pages; links
  91 pages, 0 broken; 111 diagrams; C++ 143/143; no invalid exercise
  headings in dist.
- P5-B16 (PAT-31, PAT-32, PAT-33): complete and reviewed (Opus, one
  review per page). PAT-32 Null Object and Object Pool uses the
  examples `patterns/null-object/logger` and `patterns/object-pool/buffers`;
  review fixes covered the virtual-destructor reason, protected copies,
  optional-unwrapping UB, lease lifetime ("a pool destroyed before its
  leases"), unique_ptr deleter differences, and ASan blindness unless
  pooled buffers are poisoned (no benchmark numbers given). PAT-31 C++
  idioms has a new example `patterns/idioms/overview` (RAII `TempFile`,
  PImpl `TableFormatter`, type-erased `Cell`, policy-based
  `RowWriter<CsvFormat|PlainFormat>`; 5 tests). Review hardening: `write`
  seeks to the end (C requires a seek between reading and writing),
  `add_row` is strongly exception-safe; prose fixes on inlining (only
  header-defined policies, or LTO), when destructors do not run
  (uncaught exception, `std::exit`, `std::abort`), degenerate Bridge,
  and the later-standard callout. Found while writing: with
  `std::copy_constructible<T>` checked before `to_text` in `CellValue`,
  Clang 14 rejects the `Cell` copy with a recursive constraint error
  (GCC 11.4 accepts it); the page explains the order. PAT-33
  Architectural patterns (no example; uncompiled outlines, component
  diagram) places DI, Repository, and Unit of Work at the architecture
  level; review fixes: the open-transaction versus Unit of Work wording
  (optimistic locking), a unit of work passed to each `run` call
  (diagram and outline now agree), two exercise items made unambiguous,
  table data gateway wording. PAT-00 lists all three.
  `scripts/check-search.ts`: the `C++` query now expects
  `/orientation/reading-examples/`; `/about/` fell out of the top five
  as pages were added (the token itself still matches).
  Base-path fix: the `SITE_BASE=/lld/` build had 447 broken links,
  because pages since Phase 4 use root-relative Markdown links and
  nothing added the base. New `src/lib/markdown-base-links.ts`, an
  mdast plugin for Astro's Sätteri processor (`markdown.processor` in
  astro.config.mjs), prefixes the base; 3 Vitest tests. Starlight's
  own Markdown plugins still run (heading anchors checked in the
  built HTML).
- P5-B15 (PAT-29, PAT-30): complete and reviewed (Opus, one review per
  page). PAT-29 Composition-based alternatives has a new example
  `patterns/alternatives/plugin-hooks` (an inheritance-heavy editor
  plug-in hierarchy, then std::function hooks, a std::variant of
  cleanup values, a function template, and delegation; 8 tests,
  including that both designs save the same text). Review fixes:
  `apply` now refuses a zero tab width even for an empty document,
  `before::SavedVersions{0}` throws (it was UB on first add), the
  std::function heap-allocation and re-entrancy explanations, the
  skeleton and "costs nothing" wording, and a Notifier class for
  filters that must not be bypassed in the exercise. PAT-30 Pattern
  or not has a new example `patterns/alternatives/simple-first` (six
  pairs in one shop program: Strategy/comparison, Iterator/range-for,
  Builder/aggregate, State/enum + optional, hierarchy/variant,
  Observer/return value; 6 tests). Review fixes: the switch/UB and
  `-Wreturn-type` note (Clang 14 does not warn), Strategy and Builder
  "earns its place" wording, variant allocation wording, exercise
  ownership (stored lambdas, plug-in unloading). Found while writing:
  Clang 14 with GCC 12's libstdc++ cannot compile `std::views::filter`;
  GCC 11 `-Wextra` warns on designated initializers that omit a member
  without a default member initializer. PAT-00 lists both pages.
  Checks: `npm run validate` exit 0; 96 pages; links 95 pages, 0
  broken; 115 diagrams; C++ 153/153; 58 pattern tests on gcc-debug,
  clang-debug, asan-ubsan with no warnings. P5-B16 examples
  `patterns/null-object/logger` and `patterns/object-pool/buffers`
  are already written and pass (included in the counts above).
- P5-B14 (PAT-27, PAT-28 comparison pages): complete and reviewed
  (Opus, one review per page). PAT-27 Strategy vs State vs Template
  Method has a new example `patterns/compare/billing-modes` (one
  billing problem: the plan formula as a Template Method and as a
  Strategy, the account stage as a State returning its next state;
  7 tests, including that both plan forms agree). PAT-28 Observer vs
  Mediator reuses stock-ticker and chat-room (paired sequence
  diagrams, who decides who reacts, ownership, re-entrancy in both,
  how they combine, event-bus pitfalls, three UIs exercise). Review
  fixes included: Strategy "chosen at construction or later", the
  State outline's Overdue/Active comment, the Suspended change written
  in the return-the-next-state style, "never null unless moved from"
  comments, tax rounding comment and test name; for PAT-28 "a listener
  need not know the feed", the mediator diagram now checks `wants` per
  reader during delivery, exercise ownership and the seek round trip.
  mediator.mdx's Related patterns sentence was clarified (a mediator
  subscribing vs a mediator as subject). PAT-00 lists both pages;
  Observer, Mediator, Strategy, State, Template Method link them.
  Checks: `npm run validate` exit 0; 94 pages; links 93 pages, 0
  broken; 114 diagrams; C++ 145/145; 50 pattern tests on gcc-debug,
  clang-debug, asan-ubsan with no warnings.
- `.vscode` added to `.prettierignore` (the VS Code CMake extension
  created `.vscode/settings.json` on 2026-11-18, which failed the
  Prettier check).

## Phase 6 batches

- P6-B1 (ARC-01, ARC-02): complete and reviewed (Opus, one review per
  page). New running example documented in
  docs/running-example-course-enrollment.md (requirements E1–E8, scale
  assumptions, console commands, planned changes). Examples
  `architecture/enrollment/v0-single-module` (one `Registrar` class, 3
  tests) and `architecture/enrollment/layered` (domain, infrastructure,
  application, presentation as separate libraries with per-layer
  include directories; anemic counter-example; domain, application,
  console, and anemic tests). Test `arch_enrollment_same_output`
  compares both expected outputs. Include enforcement actually checked:
  the presentation target's include flags are only its own and the
  application's, and a scratch include of `memory_store.hpp` with them
  fails with "No such file or directory". Review fixes: waitlist
  promotion now moves the id into `seated` before popping it (no
  student lost if the push throws), in both examples; ARC-01 DIP
  wording (only partly in place), module vs component for libraries
  made only to enforce dependencies, two-phase commit vs saga, save
  step in the drop sequence; ARC-02 exercise answers 3–4, `std::cout`
  borrow, duplicate-id failure row (store enforces, application
  reports), strictness-cost example, `PRIVATE` vs linking, Clang
  `-Wreturn-type` note, `std::ssize` in the anemic sample. PAT-33 and
  PAT-00 now link the architecture section.
  Checks: `npm run validate` exit 0; 101 pages; Vitest 76; links 100
  pages, 0 broken; 123 diagrams; C++ 163/163; `arch_` tests 8/8 on
  gcc-debug, clang-debug, asan-ubsan with no warnings.
- P6-B2 (ARC-03, ARC-04): complete and reviewed (Opus, one review per
  page). Examples `architecture/enrollment/modules` (students,
  enrollment, notifications, console as libraries with public
  `include/` and private `src/`; `Enrollment` uses PImpl and publishes
  in-process events through `std::variant`; `subscribe` refuses an
  empty listener) and `architecture/enrollment/hexagonal` (core with
  domain, driving port `EnrollmentUseCases`, driven ports
  `CourseStore`/`StudentRegister`/`Notifier`, `EnrollmentService`;
  adapters memory, stream, console, cli; one CMake library per port).
  Boundary tests: an include check rejecting `..` and absolute includes
  plus a fixture proving it fails; builds of a private-header include
  (modules) and a domain include from a driving adapter (hexagonal),
  both expected to fail with a missing header. Both examples' outputs
  are compared with version 0's. A dangling reference into a temporary
  `std::optional` in the contract test was caught by ASan
  (stack-use-after-scope) and fixed; the ARC-04 page teaches the trap.
  ARC-04 review fixes: exercise Q5 (CLI has no report command),
  who prints the reply, copy count, include-path limits, uncaught `save`
  exception, data race before lost update, contract-test limits,
  value type vs identity, outline completeness, `ExitStatus` cast,
  `notify` throwing after `save`. Not applied: a claim about newer
  GCC's `-Wdangling-reference` (not verifiable here). ARC-01, ARC-02,
  and ARC-03 now link the new pages.
  Checks: `npm run validate` exit 0; 103 pages; Vitest 76; links 102
  pages, 0 broken; 127 diagrams; C++ 177/177; `arch_` tests 22/22 on
  gcc-debug, clang-debug, asan-ubsan with no warnings.
- P6-B3 (ARC-05, ARC-13): complete and reviewed (Opus, one review per
  page). New examples `architecture/enrollment/clean` (entities,
  use-case boundary with request/response models and five input
  boundaries, gateways, five interactors with per-use-case
  constructors, console controller and stateless presenter functions,
  memory gateways, stream notifier; an output-boundary variant used by
  a test; check that console code linked with the console library
  cannot include an entity header) and
  `architecture/enrollment/composition-root` (links the hexagonal
  libraries unchanged; `Config` parsed from argv before building;
  `make_notifier` factory returning `unique_ptr`, throwing on an
  unknown choice; `SilentNotifier` null object; `App` owning the graph
  in dependency order with deleted copy operations; wiring tests;
  CTest test that an unknown argument fails). Both outputs compared
  with version 0's. Measured with a separate file: a member declared
  in the wrong order with the initializer list reordered to match is
  silent on GCC 11.4 and warns (-Wuninitialized) on Clang 14; ARC-13
  teaches this. ARC-05 review fixes: controller is tied to its
  presenter, standard library is the platform not a ring, dependency
  rule no longer set as a quotation, check target links the console
  library, smaller wording fixes. ARC-13 review fixes: the real danger
  is the implicit move (unique_ptr already blocks copying), exception
  unwinding only when caught, references received but stored as
  pointers, heap notifier object added to the ownership graph, smaller
  wording fixes. The search fixture "application architecture" now
  ranks architecture pages first, so it was changed to "high-level
  design" (still expects `/orientation/what-is-lld/`). ARC-04, ARC-05,
  the architecture index, and PAT-33 link the new pages.
  Checks: `npm run validate` exit 0; 105 pages; Vitest 76; links 104
  pages, 0 broken; 131 diagrams; C++ 189/189; `arch_` tests 34/34 on
  gcc-debug, clang-debug, asan-ubsan with no warnings.
- P6-B4 (ARC-09, ARC-10): complete and reviewed (Opus, one review per
  page). New examples `architecture/enrollment/aggregate` (new rule: at
  most three courses per student counting waitlists; value objects
  `StudentId`/`CourseCode` made only by `parse`; aggregates `Course`
  (seats, waitlist, recorded events) and `StudentLoad`; domain service
  `domain::enroll`/`drop`; `Registry` works on copies and commits with
  two moves checked by `static_assert(is_nothrow_move_assignable)`, then
  publishes events via `std::visit`) and
  `architecture/enrollment/repository` (reuses the aggregate domain
  library unchanged; `CourseRepository`/`LoadRepository`/`UnitOfWork`/
  `Storage` ports; shared `StagedUnitOfWork`; `MemoryStorage` merges
  into a copy and moves it in; `FileStorage` writes a temporary file and
  renames it, and rebuilds aggregates by replaying through the roots;
  one contract test for both; failing-storage wrapper test). Neither
  output is compared with version 0's (new scripts). ARC-09 review
  fixes: not every change records an event, `Course::enroll` is still
  public (the service is the obvious path, not enforced), moved-from ids,
  variant-vs-virtual claim narrowed, outbox note, `Course::drop`
  promotion now moves the id (cannot throw), registrar test also checks
  the course. ARC-10 review fixes: lost update across processes loses
  every intervening commit and threads are a data race; rename is
  atomic but not crash-safe (fsync order stated); both stores would keep
  events; new round-trip file test and domain-refusal test. ARC-09,
  ARC-10, the architecture index, and PAT-33 link each other.
  Checks: `npm run validate` exit 0; 107 pages; Vitest 76; links 106
  pages, 0 broken; 135 diagrams; C++ 202/202; `arch_` tests on
  gcc-debug, clang-debug, asan-ubsan with no warnings. The ARC-11
  example `architecture/enrollment/mapping` (P6-B5) is already built and
  passing (47/47 `arch_` tests on all three presets before the ARC-10
  test additions).

- P6-B5 (ARC-11, ARC-12, ARC-14): complete and reviewed (Opus, one
  review per page). Examples `architecture/enrollment/mapping` (request/
  reply/view DTOs, versioned `CourseRecord` rows, `to_domain` replays
  through the roots, `to_reply`), `architecture/enrollment/validation`
  (api contract with one status per outcome and stable codes; boundary
  turns request text into commands of domain values, reports every field
  problem; service checks stored data; `answer` turns any exception into
  internal_error and logs it), and `architecture/enrollment/transactions`
  (header-only `store::Store<Tables>`/`Transaction<Tables>`: RAII copy,
  `Conflict` on version change, `Refused` on forced failure, commit by
  `static_assert`ed nothrow move; `app::in_transaction` reruns the whole
  work on `Conflict`; `Registrar` enroll/drop write course, load and a
  `ChargeMessage` with amount to an outbox in one transaction;
  `BillingRelay` delivers at least once to `billing::Account`, which
  ignores repeated charge ids). The app files are `enrollment_app.hpp/
  .cpp`, because the domain library already has `registrar.hpp`.
  ARC-11 review: 14 fixes (to_reply, capacity check in to_domain, full
  round-trip checks, replay limits, record format limits). ARC-12
  review: 11 fixes (400 vs 409 semantics, field-values snippet,
  `catch (...)`, bytes not characters, out_of_range). ARC-14 review: 15
  fixes (database caveats: isolation level, unknown commit outcome; the
  relay's outside read explained; email idempotency limit; order of two
  aggregate transactions; fee stored in the message; overloaded visitor
  with a handler per event; `Refused` exception and a give-up test;
  `Store` non-copyable; dead-letter cost; non-refundable fee stated).
  ARC-14 is linked from the architecture index, ARC-12 (exercise answer
  5, related), and ARC-02 (sending-fails bullet).
  Checks: `npm run validate` exit 0; 110 pages; Vitest 76; links 109
  pages, 0 broken; 139 diagrams; C++ 210/210; `arch_` tests 55/55 on
  gcc-debug, clang-debug, asan-ubsan with no warnings.

- P6-B6 (ARC-06, ARC-07): complete and reviewed (Opus, one review per
  page). Example `architecture/ui/terminal-mvp`: one terminal screen for
  a roster built as MVC, MVP (passive view), and MVVM over a shared
  `model::Roster` (wraps `domain::Course`, announces changes through a
  move-only `ui::Subscription`/`ui::Signal` with weak slots) and shared
  `text` functions; main types one script into all three and checks the
  transcripts are identical. Example `architecture/enrollment/events`:
  closed `events::Event` variant (course events plus
  `billing::FeeCharged`), named typed `Subscribers` wired once in
  `app::wire`, `SyncDispatcher` (depth-first, exceptions escape after
  the change is kept) and `QueuedDispatcher` (FIFO, records any thrown
  failure per subscription index, trace with causes,
  `retry_failures(max_attempts)` reruns only failed subscriptions and
  moves exhausted ones to `given_up()`). ARC-06 review: 16 fixes (why
  copy/move are deleted, MVC formatting split, translation at build
  time, view-rules and roster-rules snippets, Signal reentrancy rule
  incl. destroying a subscription, unknown_command in diagrams, outline
  completeness, softened toolkit claims). ARC-07 review: 18 fixes
  (deque reference validity, `catch (...)` recording, retry by
  subscription index, attempt limit and `given_up`, idempotency key,
  partial-handler retries, queued diagram alt, threading shared state,
  closed-variant coupling, event cycles). Linked from the architecture
  index, PAT-19 (ARC-06), ARC-02 (two mentions), PAT-28 and
  architectural-patterns (ARC-07).
  Checks: `npm run validate` exit 0; 112 pages; Vitest 76; links 111
  pages, 0 broken; 144 diagrams; C++ 222/222; `arch_` tests 67/67 on
  gcc-debug, clang-debug, asan-ubsan with no warnings (67 includes the
  P6-B7 ARC-08 example `architecture/plugins/report-plugins`, built and
  passing, page not yet written).

- P6-B7 (ARC-08, ARC-15): complete and reviewed (Opus, one review per
  page). Example `architecture/plugins/report-plugins`: header-only
  `report_api` (plain `Roster` data, `ReportPlugin` with a public
  virtual destructor, optional `HasFileExtension` added in version 2
  with a protected destructor, `PluginInfo{name, api_version,
  create}`), three plugins hidden in anonymous namespaces (text and csv
  at version 2, markdown at version 1), `host::Registry` (checks name,
  duplicate, version range before `create`, refuses any throwing
  factory, owns instances), one explicit list `add_builtin_plugins`,
  and `export_roster` (copies the course, `dynamic_cast` for the
  extension, turns any exception from plugin code into a message).
  ARC-08 review: 14 fixes (default member initializer needed for new
  struct members under `-Wextra -Werror`, checked with a separate test
  file on GCC 11.4 and Clang 14; adding a member is undefined for
  not-rebuilt plugins; version read through a C function before any C++
  type with dynamic loading; registry owns library handles; extension
  lookup moved inside the `try`; `sheets` reasoning; trust and crash
  limits; pointer validity reason; version literal vs
  `report_api::version`; self-registration duplicate order and deferred
  initialization; exercise answer tests that change; diagram edge
  main→Registry; two CMake edits per plugin; export visibility;
  `string_view` lifetime contract; CSV quotes `\r`). ARC-15 (no
  example, `cppStatus: n/a`): requirement signals, two decision tables
  (inside the program; edges and beyond), an eight-question flowchart,
  the justification test, cheap vs expensive to add later, the
  enrollment decisions traced to E1–E8 and the planned changes, ADRs
  (format plus two enrollment records), exercise with three systems.
  ARC-15 review: 17 fixes (flawed-plan argument now about E2/E8/E6
  calls, not seats; "more than one way in" mapped to use cases only;
  plugin-for-reports wording matches ARC-08's assumption; composition
  root and hexagonal rows; question dependencies made concrete;
  untrusted code can force a process boundary early; ADR-1 build
  enforcement wording matches ARC-03; ADR-4 publishing without storage;
  clinic reminders as a daily job, not an outbox, plus clock port,
  per-doctor conflict boundary, two-doctor move; ADR numbering and
  "superseded"; web form replaces the console, per the running example;
  tables split for width). Links: architecture index (ARC-08, ARC-15,
  planned list removed), ARC-07 (ARC-08).
  Checks: see Phase 6 validation.

## Phase 7 batches

### P7-B1 — ADV-01, ADV-02 (complete, 2026-11-18)

- ADV-01 Ownership graphs and lifetime design
  (`/advanced/ownership-graphs/`): owning, pointing, and id edges;
  parent/child with back-pointers; moving a child; an index kept in
  step; borrowing rule; choosing the kind of reference; a central store
  for real graphs; ownership-graph diagram; exercise "find a lifetime
  bug" (snippets A–D, ASan behaviour as actually observed).
  Example `advanced/ownership/document-model` (8 tests).
  Opus review: 12 fixes (borrowing rule vs. the address comparison in
  main and tests; diagram edges by label, id edges drawn with circles;
  answer A reports SEGV, not use-after-free, and why; borrowing comment
  covers derived references and moves; "last step that can fail";
  lifetimebound scope; "central store" defined; ids are per-document;
  why copy/move are deleted; exercise setup; shared_ptr row and
  weak_ptr dangling back-pointer; lookup cost; `<utility>` include).
- ADV-02 Exception safety and failure atomicity
  (`/advanced/exception-safety/`): three guarantees; throw table; basic
  (line by line), copy-and-swap, prepare/record/commit with the
  ordering rule; scope guards; where `noexcept` belongs; testing every
  allocation failure point with a replaced `operator new`;
  before/after diagram; exercise "upgrade to the strong guarantee".
  Example `advanced/exception-safety/inventory-transfer` (strong,
  basic, and fault-injection tests).
  Opus review: 14 fixes (one irreversible step rule wording; reserve
  capacity; copy-and-swap conditions; audit sink all-or-nothing and
  non-mutating assumptions; compensation stored and retried;
  scope_exit vs scope_fail; noexcept table split, move ctor defaulted
  and checked by static_assert; fault-test limits; answer notes).
- Links added to ADV-02 from errors-and-contracts, raii,
  invariants-and-failures, quality-constraints, transaction-boundaries;
  to ADV-01 from composition-root.
- Checks (actually run): gcc-debug, clang-debug, asan-ubsan build with
  0 warnings, adv_ tests 5/5 each; full `npm run validate` exit 0
  (116 pages, 0 broken links in 115, 148 diagrams, C++ 227/227).

### P7-B2 — ADV-03, ADV-04 (complete, 2026-11-18)

- ADV-03 Strong types and API contracts (`/advanced/strong-types/`):
  flawed `invoice_total` with swappable ids and floating-point money;
  `Id<Tag>` template; `Money` in minor units with deleted
  floating-point overloads, non-member checked operations, throwing
  `<=>` on currency mismatch, `allocate`; validated `Quantity` and
  `Discount`; wide/narrow contracts and where to enforce them
  (C++23 `std::expected` and C++26 contracts only in later-standard
  callouts); booleans; compile-time misuse checks with concepts.
  Example `advanced/strong-types/money-and-ids` (tests, compile
  checks). Exercise "eliminate a parameter-swap bug" (answer compiled).
  Opus review: 13 fixes (learning goal and prerequisite wording;
  size_t/bool conversions; ordering trade-off and partial_ordering;
  remainder wording; add_line strong guarantee; assert/pre snippets;
  concept-test limits; currency code case; tag "only declared";
  answer label; provenance; allocate and add-line comments).
- ADV-04 State machines and invalid-state prevention
  (`/advanced/state-machines/`): flag-based flawed class (64 shapes,
  6 meaningful); states, events, and commands as `std::variant`s;
  pure `transition` with `on()` overloads (non-template, more
  specialized template, catch-all); state diagram; full 5 × 6 table;
  catch-all trade-off with the verified `Ping` experiment; late
  events and the assumptions that make attempt numbers enough;
  applying a step with the strong guarantee; exhaustive table tests
  (mutation result "state 4, event 5") and random-walk properties;
  constexpr table alternative; exercise "remove an impossible state"
  (answer compiled).
  Example `advanced/state/connection-lifecycle` (table, detail,
  property tests). Opus review: 15 fixes (script's second
  `RetryTimerFired{1}` removed and expected output regenerated from a
  real run; "retry now" needs a timer cancel or unique ids, since a
  stale timer can match after a reconnect; callout rewritten around
  "one dial and one timer outstanding"; `handle` made `[[nodiscard]]`;
  timer lifetime after close; C array table can silently miss a cell;
  58 not 59; deduction-guide why; variant assignment wording; others).
- Links added: identity-and-equality → ADV-03 (`Id<Tag>`).
- Checks (actually run): gcc-debug, clang-debug, asan-ubsan build with
  0 warnings, adv_ tests 10/10 each; full `npm run validate` exit 0
  (118 pages, 0 broken links, 149 diagrams, C++ 232/232).

### P7-B3 — ADV-05, ADV-06 (complete, 2026-11-18)

- ADV-05 Thread safety (`/advanced/thread-safety/`): data race vs race
  condition, classify shared state, `HitCounter` (one atomic) and
  `RequestStats` (one mutex per invariant, snapshot copy, condition
  variable with a predicate), thread-safety contracts table, check then
  act. Example `advanced/concurrency/counter`; flawed example
  `flawed/concurrency/racy-counter` (racy counts and TSan report from
  real hand runs; an -O2 build printed the exact 4,000,000, which the
  page now says). Exercise answer compiled and TSan-clean.
- ADV-06 Deadlocks (`/advanced/deadlocks/`): four conditions,
  `std::scoped_lock` for locks taken together, written lock order for
  nested locks, no unknown code under a lock. Example
  `advanced/concurrency/account-transfer`; flawed example
  `flawed/concurrency/lock-order-deadlock` (hang 3/3 with `--together`;
  TSan lock-order-inversion on the sequential run). Exercise answer
  compiled and TSan-clean.
- New `tsan` preset in use; `adv_inventory_fault_tests` is skipped under
  TSan (its operator new replacement clashes with TSan's runtime).
- Every CTest test now has a 120 s `TIMEOUT` (examples/cmake/
  LldExample.cmake), so a deadlocked test fails instead of hanging.
- Glossary: `deadlock`, `race-condition`. REQ-07's concurrency callout
  now links to both pages.
- Opus reviews: ADV-05 15 findings, ADV-06 14 findings, all applied.
  Notable: the snapshot test failed when pinned to one CPU (reader never
  ran) — fixed with a `std::latch` and do-while, and the same fix was
  applied to the bank auditor test; the wait test never exercised the
  wakeup — a 20 ms sleep added; Bank's strong guarantee now excludes a
  throwing listener and the listener's threading contract is documented;
  "one mutex cannot deadlock" reworded; Fix 2's reason corrected;
  scoped_lock wording no longer assumes one algorithm; the
  `shared_ptr<const Snapshot>` suggestion now says the pointer is shared
  state; the contracts table no longer lists Invoice/Connection.
- Checks: all four presets build with 0 warnings; gcc-debug,
  clang-debug, asan-ubsan 236/236, tsan 235/235; both fixed tests pass
  10/10 under `taskset -c 0`; validate exit 0 (120 pages, 0 broken
  links, 151 diagrams, 76 unit tests, C++ 236/236).

### P7-B4 — ADV-07, ADV-08 (complete, 2026-11-18)

- ADV-07 Asynchronous work, cancellation, and shutdown
  (`/advanced/async-cancellation-shutdown/`): joinable vs detached,
  `std::jthread` and `std::stop_token`, futures carrying results and
  exceptions, a written shutdown contract (drain or discard), shutdown
  order. Example `advanced/concurrency/worker-pool`; flawed example of a
  detached autosaver. Exercise: fix a shutdown race (answer compiled).
- ADV-08 Backpressure and bounded queues (`/advanced/backpressure/`):
  block / reject / drop-oldest policies, producer and consumer
  contracts, two condition variables, close as the shutdown signal,
  `CloseOnExit`, `Slots` (RAII permits over `std::counting_semaphore`),
  stats and high-water mark. Example `advanced/concurrency/bounded-queue`;
  sequence and component diagrams; exercise "choose a policy per
  scenario".
- Glossary: `backpressure`. Plain-text mentions of these pages in
  ADV-04, ADV-05, ADV-06 and state-machines are now links.
- Clang `-Wdangling-gsl` caught `LLD_CHECK_EQ(queue.pop().value(), 1)`
  in the queue tests (GCC accepted it); fixed, and the page explains it.
- Opus reviews, all findings applied. Notable: discard-mode shutdown
  could hang when a running job waited on a dropped job's future
  (reproduced 3/3; fixed by destroying the dropped jobs before the
  joins, with a regression test); the job-capture lifetime rule
  rewritten; `Slots` now refuses counts outside 1..max(); the concurrent
  queue test now checks every item arrived exactly once; the demo closes
  its queue on every path through `CloseOnExit`; the one-cv hang claim
  verified (5/5 hangs).
- Checks: all four presets build with 0 warnings and pass; the
  worker-pool and bounded-queue tests passed 30× under TSan and 30×
  under `taskset -c 0`.

### P7-B5 — ADV-09, ADV-10 (complete)

- ADV-09 Idempotency and retries (`/advanced/idempotency-and-retries/`)
  complete and reviewed: an unknown outcome after a timeout,
  idempotency keys (caller and service halves), exponential backoff with
  full jitter, retry in one layer, de-duplicating notifications with a
  bounded `RecentIds`. Example `advanced/reliability/idempotent-payments`
  (stub provider with scripted faults, injected sleeper and random
  source, 14 tests). Exercise answer (`LoyaltyLedger`) compiled with GCC
  and Clang (`-Wshadow` too) and run under ASan/UBSan. Glossary:
  `exponential-backoff`. The idempotency mentions in exception-safety,
  state-machines and transaction-boundaries now link to it.
- Opus review: 14 findings, all applied. Notable: UBSan showed that
  `backoff_limit` could overflow and the jitter cast could go out of
  range (or take a NaN) for absurd policies; fixed with a halving guard,
  a one-day cap on `max_delay`, and NaN handling, plus a test. The
  layered-retry arithmetic now counts attempts; "naturally idempotent"
  now warns about late repeats; `charge` is `[[nodiscard]]`; the demo
  counts attempts instead of hard-coding them.
- Checks: all four presets build with 0 warnings; gcc-debug,
  clang-debug, asan-ubsan 242/242, tsan 241/241; validate exit 0 (123
  pages, 0 broken links, 155 diagrams, 76 unit tests, C++ 242/242).
- ADV-10 Cache policies and invalidation (`/advanced/caching/`)
  complete and reviewed: cache-aside vs read-through, write-through /
  invalidate-on-write / write-behind, TTL with an injected steady clock,
  FIFO/LRU/LFU, invalidation strategies, the load-overlaps-save race.
  Example `advanced/caching/ttl-cache` (`TtlCache`, `CachedProducts`
  caching proxy, `ManualClock`; 13 tests). Glossary: `time-to-live`,
  `cache-invalidation`. Proxy page's two "planned" mentions now link.
- Opus review: 11 findings, all applied. Blocking: `TtlCache` was
  implicitly copyable and a copy kept iterators into the original's list
  (ASan heap-use-after-free); copy is now deleted. The strong-guarantee
  test now also catches a missing rollback of a failed new key (verified
  by mutation: crash with and without ASan). Thread-safe reasoning,
  exercise staleness bound, clock comment, eviction stats comment, and
  outline gaps fixed.

### P7-B6 — ADV-11 (complete)

- ADV-11 Performance (`/advanced/performance/`) drafted: measure-first
  loop, allocation costs and counting, locality, AoS vs SoA vs one
  allocation per particle, `std::pmr` arena for a per-frame query. No
  timings published. Example `advanced/performance/particles`:
  three layouts with identical results (5 layout tests, all presets),
  `counting_new.cpp` replacing plain and aligned `operator new` (7
  allocation tests + demo, skipped under TSan), `bench.cpp` with a
  smoke test only. Release build of the bench checked to build and run;
  numbers not recorded. The counter first missed the aligned form that
  libstdc++'s default pmr resource uses; the arena fallback test caught
  it. Mutation: removing the reserve-first loop in `StructOfArrays::add`
  fails 21 checks. Exercise (allocation hotspots) compiled with GCC and
  Clang: 2408 vs 101 allocations. Glossary: `cache-locality`,
  `struct-of-arrays`. Flyweight and object-pool pages now link to it.
- Checks: all four presets build with 0 warnings; gcc-debug,
  clang-debug, asan-ubsan 248/248, tsan 245/245; validate exit 0 (125
  pages, 0 broken links, 159 diagrams, 76 unit tests, C++ 248/248).
- Opus review applied (1 blocking, 6 medium, 11 low): the SoA
  removal now starts at the first dead particle (it had rewritten every
  column of every survivor each frame, contradicting the hot/cold
  claim); mutation result corrected (first failure: size 5 where 4);
  allocation-elision caveat; TSan link failure is Clang-only; pmr
  assignment rule; query count explained; `static_assert` on the
  32-byte particle; aligned-new overflow check; bench checksum at 17
  digits. ADV-11 complete/reviewed.

### P7-B7 — ADV-12, ADV-13 (complete, 2026-11-18)

- ADV-12 Generic programming (`/advanced/generic-programming/`):
  concepts per policy with positive and negative `static_assert`
  tests, three orthogonal policies plus a level, `if constexpr`
  filtering, `log_with` for lazy messages, optional `flush` via a
  requires-expression, `[[no_unique_address]]`, observed compiler
  messages (GCC 23/7, Clang 10/11 lines, constrained/unconstrained),
  `nm` instantiation observation, templates-vs-interfaces table.
  Example `advanced/generic/policy-logger` (9 tests, demo; all
  presets). Exercise (LogClock + Timestamped) compiled with GCC and
  Clang under ASan/UBSan. Glossary: `policy-based-design`. cpp-idioms
  now links to it. Opus review applied (12 findings, none high):
  `LogFormat` no longer requires a void return; `write` called with
  exactly `string_view`; `log_with` constrained on `invocable<F&>`;
  caveats on formatting outside the lock, silent flush detection (now
  a `static_assert`), explicit instantiation, empty debug bodies.
  ADV-12 complete/reviewed.
- Checks: all presets 250/250 (tsan 247/247), 0 warnings; validate
  exit 0 (126 pages, 0 broken links, 159 diagrams, 76 unit tests).
- ADV-13 Type erasure (`/advanced/type-erasure/`): `Drawable`
  (concept/model, deep copy, strong copy assignment), `std::function`
  and `std::any`, `SmallDrawable` (32-byte buffer, table of functions,
  `std::launder`, nothrow-move rule), `DrawableRef` view with a
  flawed dangling example (observed: no debug warning; GCC -O2 only
  "may be used uninitialized"; ASan stack-use-after-scope), counted
  allocations, choice table. Example `advanced/type-erasure/drawable`.
  Glossary: `type-erasure`; performance, cpp-idioms, and strategy link
  to it. Opus review applied (23 findings): same_as/recursive-constraint
  explanation and the under-constrained wrap (both verified in scratch:
  2 allocations vs 1), R4 narrowed to one shape with the vector
  strong-assignment idiom, noexcept rule tied to erasure, table vs
  in-buffer model as a choice, launder and pointer-interconvertibility,
  missing launder undetected (verified: all tests pass with it removed,
  GCC/Clang -O0/-O2, ASan/UBSan), mutation count corrected to "two too
  high", move-only change conflicts with R3, exercise slicing answer.
  ADV-13 complete/reviewed.
- Correction found during review: Clang 14 here uses GCC 12's
  libstdc++, not GCC 11's. Provenance fixed in type-erasure and
  performance; dependency-injection's zoned_time note now names
  libstdc++ 11 and 12 (neither header declares `zoned_time`; checked).
- Checks: all presets 258/258 (tsan 253/253), 0 warnings; validate
  exit 0 (127 pages, 0 broken links, 160 diagrams, 83 unit tests).

### P7-B8 — ADV-14 (complete, 2026-11-18)

- ADV-14 PImpl, ABI, versioning, and compatibility
  (`/advanced/pimpl-abi-versioning/`): source / binary / behavioural
  compatibility; what a compiled program copies from a header; flawed
  inline-layout `Meter` (observed in scratch: sizeof 8 vs 40, GCC
  "stack smashing detected", Clang segfault, ASan stack-buffer-overflow
  with both); PImpl `ProgressBar` 1.0 and 1.1; SONAME, hidden
  visibility, `nm -D` and `readelf -d` output; old client with both
  releases; new client with 1.0 (GCC: BIND_NOW, load-time undefined
  symbol, exit 127; Clang 14 links lazily here, so its builds reach the
  version check, exit 1); classification table; silent return-type
  break (observed); inline namespaces (mangled names observed);
  `[[deprecated]]` becomes an error under `-Werror` (observed);
  exercise classifying seven changes. Example
  `advanced/abi/pimpl-widget` (example.json added; 5 tests; all
  presets). Glossary: `abi`, `pimpl`. Links added from cpp-idioms,
  generic-programming, type-erasure, plugins, bridge,
  cost-of-abstraction, and ocp.
- Opus review applied: exercise answer 4 (inline `done()` does not
  compile; defining `Impl` in the header breaks both kinds of
  compatibility), libstdc++ `std::` symbols stay visible, lazy vs
  immediate binding wording throughout, frozen `Version` layout,
  const propagation and exported exception types, the
  `VISIBILITY_INLINES_HIDDEN` setting, `__cxx11` scope, Windows
  export macro / C4251, heading "Three kinds of compatibility".
  ADV-14 complete / reviewed.
- Checks: validate exit 0 (128 pages, 0 broken links, 161 diagrams,
  83 unit tests).

### P7-B9 — ADV-15, ADV-16 (complete)

- ADV-15 Observability (`/advanced/observability/`), draft: logs,
  metrics, traces; flawed logging-driven coupling (scratch-compiled);
  `QuoteEvents` noexcept port and `Clock` port; key=value `EventLog`
  with escaping (log injection shown in the demo); counters and a
  fixed-bucket histogram, cardinality; bounded `SpanRecorder`;
  `TelemetryEvents` guards each sink and counts drops; alternatives
  table; exercise "Add a metric seam" (answer scratch-compiled).
  Example `advanced/observability/instrumented-service` (2 tests:
  demo output + 13 unit tests incl. a broken stream and 4-thread
  test; all presets incl. tsan). Clang's -Wdangling-gsl caught a
  dangling reference in a first draft of one test; fixed. Glossary:
  `observability`, `cardinality`. Link added from
  separation-of-concerns.
- Opus review applied: histogram compares full-precision durations
  with the bounds (50.9 ms no longer counted as <= 50; new test), one
  guard per record, `outcome_name` uses `get_if`, `whole_ms`
  noexcept; prose on what `noexcept` does and does not check
  (override rule observed with both compilers), Unicode caveat for
  escaping, EventLog lock scope, cardinality retention, Decorator
  row, lock count, exercise 4(a) and the cache answer (hit reported
  after unlocking; re-compiled). ADV-15 complete / reviewed.
- Checks: all presets 260/260 (tsan 255/255), 0 warnings; validate
  exit 0 (129 pages, 0 broken links, 162 diagrams, 83 unit tests).
- ADV-16 Security-sensitive boundaries (`/advanced/security-boundaries/`),
  draft: trust boundaries (diagram), invented meter wire format;
  flawed parser with real scratch observations (uint16 wrap segfaults
  with both compilers, ASan heap-buffer-overflow; 200-char ID silently
  corrupts and only UBSan reports it); bounds-checked `ByteReader`;
  `parse_packet` (size first, limit before multiply, exact length,
  allow-list); move-only `Secret` (no early-exit compare, volatile
  wipe, caveats); least-privilege ports; `Gateway::receive` noexcept,
  fails closed, same reply for unknown/wrong; escaped audit; tests
  incl. every truncation and a mutation sweep; scratch libFuzzer run
  (17.5M inputs, 60 s, no crash; the flawed parser crashed in under a
  second on an unlisted token-length read); other layers table;
  exercise "Find the boundary flaws" (pseudocode, labelled not
  compiled). Example `advanced/security/input-boundary` (demo output +
  19 unit tests; all presets incl. tsan). Glossary: `trust-boundary`.
  Links from observability and api-contracts. Search check
  `operator==` retargeted to /modeling/identity-and-equality/ (the
  growing glossary page fell out of the top five).
- Checks: all presets 262/262 (tsan 257/257), 0 warnings; validate:
  130 pages, 0 broken links, 163 diagrams, 83 unit tests, search
  passed after the retarget.
- Opus review applied (the first review attempt stopped on an API cost
  limit; the retry completed): least-privilege prose corrected
  (`append` takes any device ID; an `AuthenticatedDevice` design
  named, not built; interfaces are not a sandbox against memory
  corruption); `ReadingSink` contract now all-or-nothing and
  `MemorySink` builds its batch first; fail-closed scope narrowed to
  exceptions; `optional`/`*` caveat; allow-list does not replace
  parameterised queries; hashed token storage; duplicates across
  packets; rate limiting vs. guessing; fuzz entry point shown
  (re-compiled and run 10 s here, no findings); `-Wconversion` does
  not flag the wrap (checked with both compilers); copy-assignment
  `static_assert`; exercise answer 1. ADV-16 complete / reviewed.
- Checks: all presets 268/268 (tsan 263/263, including TST-01's
  example), 0 warnings; validate exit 0 (131 pages, 0 broken links,
  164 diagrams, 83 unit tests, search passed).

### P7-B10 — TST-01, TST-02 (complete, 2026-11-19)

- TST-01 Testing strategy (`/testing/strategy/`), draft: parcel-locker
  drop-off with AC1–AC4; levels table (unit, acceptance, contract,
  integration, end-to-end) and test-level map diagram
  `tst-strategy-levels`; unit tests of pure rules; acceptance tests
  named per criterion with a fixture, `ManualClock`, `ListCodes`;
  `check_store_contract(factory)` run against `MemoryStore` and
  `FileStore`; real failure output from a scratch `LazyStore`
  (compartment check and ordering caught); file-store-only tests
  (reopen, malformed file, failed save leaves everything unchanged);
  restart integration test; demo as smoke test; ctest labels per level
  (runs shown, real); pyramid as tendency; determinism; exercise "Plan
  tests for a feature" (no code). Example
  `testing/strategy/repository-contract` (demo output + 5 test
  executables labelled unit/contract/acceptance/integration; all
  presets). New `examples/testing/` directory registered. Glossary:
  `contract-test`. Validate exit 0.
- TST-01 Opus review: 1 must-fix, 6 should-fix, 7 nits; all applied.
  The FileStore comment and page now say a rename survives a program
  crash, not a power cut (no fsync; standard C++ cannot); `save` closes
  and checks before renaming. Contract gains two blocks (refused
  compartment leaves the holder unchanged; code and compartment reusable
  after remove) and a promise that codes are non-empty with no
  whitespace (`std::invalid_argument`, in `MemoryStore::add`, so both
  stores agree); scratch broken-store output rerun (5 failures, new line
  numbers). `CodeSource` comment points at `RandomCodes`; adapters and
  file-store regions embedded; `release_expired` caller note; caption,
  acceptance-as-purpose, consumer-driven, LSP sample, flaky "can be",
  UB/unordered causes, table cells, AC1 row, static_assert reason,
  label notes, exercise additions. TST-01 complete/reviewed.
- TST-02 Test doubles and seams (`/testing/test-doubles-and-seams/`),
  draft: clinic appointment reminders R1–R4; seams table (interface,
  function, template, link; preprocessor mentioned); component diagram
  `tst-doubles-seams`; pure `reminder_text` tested without doubles;
  dummy/fake/stub/spy/mock table and one test per kind; template seam
  (`deliver_with_retry<Sleep>` with lambdas) vs function seam
  (`std::function` Sleeper); link seam for the vendor's free function
  (adapter library leaves `vendor::sms_send` undefined; demo links a
  console stand-in, test links a fake with global state) with its
  costs; "do not mock what you do not own"; over-mocking shown by real
  scratch output (strict ordered mock fails against a refactored
  service that sorts by start time, spy passes); designing for
  testability and its limits; exercise "Introduce a seam" (audit log,
  `std::ostream&` + time-point parameter; compiled with both compilers,
  test run). Example `testing/doubles/notification-fake` (demo + 3 test
  executables, 13 tests; all presets 272/272, tsan 267/267, 0
  warnings). Glossary: `seam`. TST-01 now links TST-02. Validate exit 0
  (132 pages, 0 broken links, 165 diagrams, 83 unit tests, search
  passed).
- TST-02 Opus review: should-fix and nit findings, all applied. Only
  the wait avoids a virtual call (sending still uses `Notifier`);
  `std::function` may allocate when stored, never when called; mocks
  described as strict and ordered by choice, GoogleMock callout
  rewritten (`MOCK_METHOD`, order not enforced unless asked, strict vs
  lenient); link-seam note on archives and link order; `SpyNotifier`
  gains sorted `phones()` and `text_sent_to`, so the spy test no longer
  depends on sending order; new lower-boundary appointment (the run
  minute is sent); `RecordedWaits` lifetime comment; ownership sentence
  for the service's ports; `attempts_` in the outline; diagram caption
  and node; over-mocking output rerun (now `doubles.hpp:124`) and the
  harness's failed-checks count explained. All presets 275/275, tsan
  270/270 (includes the TST-03 example below), 0 warnings; validate
  exit 0 (132 pages, 0 broken links, 165 diagrams, 83 unit tests,
  search passed). TST-02 complete/reviewed.

### P7-B11 — TST-03, TST-04 (complete)

- TST-03 Property-based and table-driven tests
  (`/testing/property-and-table-tests/`), draft: bill splitting S1–S4
  (largest remainder, ties to the earliest); value table with reasons
  and error table; real failure output from a scratch naive split
  (round-to-nearest, last gets the rest: negative part, wrong tie);
  four properties (add up, within a cent, monotonic, scale-invariant
  metamorphic) on 2,000 inputs from fixed seed 20261119; `prop::pick`
  maps raw `mt19937` output (distributions not portable; two `rng()`
  calls now separate statements, as their order in one expression is
  unspecified; outputs unchanged); biased generator; greedy shrinker,
  with real output of an earlier shrinker (stuck at 999,208; smaller
  total for monotonic) and a false reversal property shrunk to a
  local minimum `{5, 5}`; oracle warning; fixed-seed trade-off;
  libraries callout; exercise "State a property for an algorithm"
  (`unique_sorted`; answer compiled with both compilers, run correct
  and with the sort removed). Example `testing/properties/split-money`
  (demo + table + property tests, labels unit/property; all presets
  275/275, tsan 270/270, 0 warnings). Glossary: `property-based-test`.
  ADV-03 and ADV-04 planned-page mentions now link TST-03. Validate
  exit 0 (133 pages, 0 broken links, 165 diagrams, 83 unit tests,
  search passed).
- TST-03 Opus review applied: S2 wording (an exact share is not
  rounded), GCC 11.4 accepts / Clang 14 rejects a late operator<< note,
  scratch split guards division by zero (rerun under ASan+UBSan,
  outputs unchanged), shrinking wording, test-oracle definition, tie-rule
  reasoning, generator-limits caveat. TST-03 complete/reviewed. All
  presets 279/279, tsan 274/274, 0 warnings.
- TST-04 Testing concurrent code and its limits
  (`/testing/concurrency-testing/`), draft: log-shipper bounded queue
  Q1–Q4; CondVar template seam plus waiting counts (trade-off callout);
  `ScriptedCondVar`/`Script` scripted tests (blocking, stolen item,
  spurious wakeup, close); real-thread tests with `eventually`; stress
  test (latch, 4×3 threads, 20 rounds); TSan section; comparison table;
  limits of passing tests; exercise "Make a concurrent test
  deterministic" (heartbeat; start and answer compiled with both
  compilers, answer TSan-clean). Scratch evidence, all real: `if`-wait
  queue fails scripted tests at :55/:63 identically with both compilers;
  stress hung 30/30 (correct queue 30/30 pass); watchdog copy showed all
  three consumers stopped early with the queue full (5/5 runs); TSan
  build gave 4 `stopped_early == 0` failures (actual 2) then hung, no
  TSan report; thread tests pass against it (30/30, TSan 10/10).
  Unlocked `stats()`: thread tests pass 100/100 normally, TSan reports 2
  data races, exit 66; the stress test does not call stats(), passes.
  gdb attach is blocked here (ptrace_scope), so no backtraces.
- Found and fixed: the `tsan` *test* preset filters on label
  `concurrency`, but no test had it, so `ctest --preset tsan` ran
  nothing (earlier TSan totals came from plain `ctest` in build/tsan,
  which runs everything). Labelled adv_bank, adv_bounded_queue,
  adv_counter, adv_worker_pool and the TST-04 thread and stress tests
  `concurrency`; `ctest --preset tsan` now runs 6, all pass.
- Glossary: `flaky-test`, `stress-test`. TST-01 strategy and ADV-05
  thread-safety "later/planned page" mentions now link TST-04.
  Validate exit 0 (134 pages, 0 broken links, 165 diagrams, 83 unit
  tests, search passed).
- TST-04 Opus review applied; complete/reviewed. Fixes: stress-test
  story (6 of 10 later GCC runs printed stopped_early failures before
  hanging; watchdog excerpt now marked as cut), scripted coverage limits
  (one waiter; a notify_one-in-close mutant passes scripted and thread
  tests and hangs stress 5/5, added as a third table row), data race
  definition, TSan misses, run commands, a lower-bound exercise test
  (verified; a predicate-true mutant fails it), ScriptedCondVar now
  relocks on every exit via an RAII Relock (scripted tests rerun with
  both compilers, ifq copy still fails at :55/:63).
- `npm run cpp:report` regenerated examples/validation-report.json
  (2026-11-19; 282 tests in gcc/clang/asan, 6 in tsan, all passed).

### P7-B12 — TST-05, TST-06, TST-07 (complete, 2026-11-19)

- TST-05 Safe refactoring of legacy code (`/testing/refactoring/`):
  complete/reviewed. Opus review applied (mutation row relabelled
  `zone >= 3` after checking the mutant; NaN and De Morgan wording;
  weekday seam paragraph, verified 7.50 v1 / 9.50 v2; exercise moved to
  a tool-hire shop and recompiled with both compilers).
- TST-06 Incremental design evolution (`/testing/design-evolution/`):
  car park fee through three changes; example
  `testing/evolution/parking-fee-v1-v3` (start, v1, v2-prep, v2, v3;
  demo + compat + rule tests). Measured: 99 of 378 stays change in
  change 2, all up; mutant counts 63/84/42 and 114. Opus review applied:
  added a capped-first-day v2 test (an uncapped-first-day mutant had
  passed every rule test and the scope test) and a motorcycle cap test;
  header comments now state the rules and the daylight-saving limit;
  claims on default arguments, structured bindings, overload addresses,
  thread-safe statics, rounding, strangler fig vs parallel run
  corrected. Complete/reviewed.
- TST-07 Anti-patterns, design smells, and design debt
  (`/testing/anti-patterns-and-debt/`): six smells with flawed/fixed
  pairs, example `testing/smells/catalog` (tested, 7 tests); god class
  declaration; smells-covered-elsewhere table; debt metaphor, kinds,
  register, priority, repayment, when not to pay; exercise "Name the
  smell" (6 snippets, compiled). Glossary: `design-debt`,
  `design-smell`. Opus review applied: the two order totals disagree
  for every member total not a multiple of 10 cents (not "a few");
  problem story now the voucher refund bug (the old courier story could
  not come from the flawed code); `Cents`/`Metres` given explicit
  constructors (bare-brace swap compiled before, rejected now, both
  compilers); positional `PaymentRules` does not catch swapped bools,
  designated-initializer trade-off measured (GCC 11 warns on a missing
  member, Clang 14 does not); Clang qualified-call error quoted;
  several overstatements fixed. Complete/reviewed. The curriculum asked
  for a god class "with C++ examples": a compiled declaration is shown;
  no full implementation (deliberate).
- `npm run cpp:report`: 286 tests in gcc/clang/asan, 6 in tsan, all
  passed (2026-11-19).

## Phase 7 validation (2026-11-19, all actually run)

- `npm run validate` exit 0: 138 pages, 0 broken links, 172 diagrams,
  83 unit tests, search checks passed (includes CS-00 draft).
- `npm run cpp:report`: gcc-debug, clang-debug, asan-ubsan 286/286,
  tsan 6/6, all passed.
- All Phase 7 pages (ADV-01 – ADV-16, TST-01 – TST-07) are
  complete/reviewed after independent Opus reviews.

## Rework batches (D-014, requested 2026-11-17)

The user asked that the site follow how hellointerview.com's low-level
design guide documents and explains problems (style reference only; no
content copied): plain class outlines and box-and-arrow sketches instead
of UML, the five-step delivery framework, requirement-driven tables for
data members and member functions, bad/good/great comparisons, and its
extra topics. Plan:

- R-B1 — standards and components: complete (see record below).
- R-B2 — Orientation: complete (see record below).
- R-B3 — Modeling notation: complete (see record below).
- R-B4 — New MOD-11 and MOD-12: complete (see record below).
- R-B5 — C++ section: complete (see record below).
- R-B6 — Requirements: complete (see record below).
- Then P4-B5 onward (principles) in the new style; the thermostat example
  for PRN-01 exists and passes (gcc-debug; 4 tests), page not written.

### R-B6 record (also closes P4-B4)

- REQ-11: two class diagrams replaced by entity sketches plus outlines
  (`variant-a-*`, `variant-b-*`). REQ-01: "five kinds of work" section
  rewritten as the five framework steps, mapping matching ORI-03; feedback
  arrows solid with labels.
- `class` removed from the Diagram `kind` union (no page used it).
- Independent Sonnet review of REQ-01 (changed section), REQ-09 – REQ-11
  and the R-B5 C++ changes: 11 findings, all applied (std::function
  copyability in CPP-11, NFR-2 missing from MoSCoW, REQ-09/REQ-10
  configuration-file and FR-6 contradictions, option C defined, outline
  constructors and lifetimes, vtable "typically", REQ-01 step-number
  collision).
- REQ-09, REQ-10, REQ-11 complete/reviewed. Validate exit 0 (50 pages
  before PRN-01).

### R-B5 record

- CPP-01 `book-outline` (Diagram removed; prose explains `-`/`+` are data
  and functions, not UML visibility). CPP-10 `notifier-hierarchy` sketch
  plus outline. CPP-11 before/after sketches plus outlines.
- Validate exit 0 (50 pages, Vitest 72/72, 0 broken links, 43 diagrams,
  C++ 68/68). These C++ page changes get their Sonnet review together with
  R-B6.

### R-B4 record

- New MOD-11 `/modeling/finding-classes/` (7 steps from statement to
  outline: nouns, five questions, kinds, data members, types, member
  functions from needs, rules placement; bad/good/great with ask_style,
  getter_style, tell; traced check; library exercise).
- New MOD-12 `/modeling/member-functions/` (signature parts, commands and
  queries, names, parameters, return types, keywords, static/free
  functions, family check-in change, six-signature exercise).
- Example `modeling/class-design/gym-check-in` extended: `getter_style.hpp`,
  snippets `member-ctor`, `enrol`, `getter-style`; `find` lifetime comment;
  10 tests. Builds and passes on gcc-debug, clang-debug, asan-ubsan
  (ctest gym 2/2 each).
- Glossary: `command-query-separation`, `god-class`, `tell-dont-ask`.
- Independent Sonnet review: 17 findings (Day is only an alias,
  overclaims, step-2 question order, missing getters in step 6, library
  answer simplified to `std::deque<MemberId>` plus `ReserveResult`, find
  lifetime, noexcept/move_if_noexcept, CQS wording, family check-in
  consistency, const-member effects, output explanation, minor). All
  applied. Validate exit 0 afterwards. Both pages complete/reviewed.

### R-B3 record

- MOD-08 rewritten as "Drawing class designs: outlines and entity
  sketches": two-drawings table, arrow table, course-catalog sketch and
  outline, reading ownership from C++ types (value, vector, unique_ptr,
  optional, shared_ptr, weak_ptr, pointer, reference, ID, parameter),
  sketch/outline agreement table, level of detail, UML kept only as a
  reference (`kind="uml-class"`) with a symbol → sketch → C++ table,
  exercise (library loans). complete / reviewed.
- MOD-09 retitled "Traces and sequence diagrams": numbered trace first,
  sequence diagram only for 3+ objects, exercise answer as a trace.
  complete / reviewed.
- Converted to flowchart sketches + ClassOutlines: MOD-02
  (`kinds-class-diagram`, `kinds-outline`), MOD-03 relationships, MOD-05
  (`order-multiplicities`, `order-outline`), MOD-07 (`event-tickets-*`).
  No `kind="class"` diagrams remain in the modeling section.
- New verified example `modeling/class-design/gym-check-in` (for R-B4;
  9 tests + output check; gcc-debug, clang-debug, asan-ubsan pass).
- Sonnet review: 14 findings (box counts, missing IssuedTicket → Event
  ID arrow, FeeSchedule's grace_days and Money arrow, trace wording,
  "every arrow is a member" overclaim, UML style notes, missing
  optional/shared_ptr/weak_ptr rows, others low); all applied. REQ-11's
  "class diagram" wording changed now; its diagrams follow in R-B6.
- Found and fixed: Prettier rewrites `+ ` lines inside a ClassOutline's
  `code` template as Markdown bullets (`* `) and `_x_` as emphasis.
  Every `<ClassOutline>` now has `{/* prettier-ignore */}` before it;
  new outlines must too.
- Checks: `npm run validate` exit 0 (48 pages, Vitest 72/72, 0 broken
  links, 42 diagrams, C++ 68/68 on both presets).

### R-B2 record

- ORI-03 rewritten as "The delivery framework: approaching a design
  problem" (route unchanged): five-step table with time budget, flowchart,
  tic-tac-toe through all five steps (question groups, noun filter table,
  entity sketch, requirement → data-member and need → member-function
  tables, ClassOutline, where rules live, bad/good state representation,
  play/has_line code, trace, output, tests, extensibility), mapping to the
  12-step workflow, two exercises. complete / reviewed / validated.
- New example `orientation/delivery/tic-tac-toe` (7 tests + output check;
  gcc-debug, clang-debug, asan-ubsan pass).
- ORI-01 (index) and ORI-04 (roadmap) aligned: five-step short form,
  new MOD-11/MOD-12 in the interview path. ORI-02 needed no change.
- Glossary: `delivery-framework`. Search check retargeted
  ("clarification questions" → REQ lesson) and a "delivery framework"
  query added.
- D-014 now fixes the arrow styles: solid = owns, dashed = uses/knows,
  thick = is a. Diagram kind union gains `uml-class` (for MOD-08's UML
  reference); `class` is removed after R-B5.
- Sonnet review: 12 findings (Step 5 overstated how little `Game`
  changes; "user interface" vs out of scope; exercise ordering; missing
  `MoveResult` justification; exception vs result; sketch arrow style;
  others low); all applied.
- Checks: `npm run validate` exit 0 (48 pages, Vitest 72/72, 0 broken
  links, 43 diagrams, search OK, C++ 66/66 on both presets).

### R-B1 record

- D-014 added (docs/decisions.md). content-standard §2a (class-design
  steps), §3, §4, §6 (notation) updated; technical-plan component list
  updated; master prompt diagram line updated; curriculum: ORI-03, MOD-08,
  MOD-09 reframed, MOD-11, MOD-12, CS-15 – CS-18 added (161 pages),
  PAT-00 priority guidance, concurrency framing for ADV-05 – ADV-08,
  diagram-notation convention.
- New `ClassOutline` component and parser (src/lib/class-outline.ts, 3
  Vitest tests); Callout kinds bad-solution, good-solution,
  great-solution.
- Checks: `npm run validate` exit 0 — 48 pages, Vitest 72/72, coverage
  OK, 0 broken links, 42 diagrams parsed, search OK, C++ 62/62. The
  thermostat example was built and run on gcc-debug only so far.

## Phase 6 validation (2026-11-18, all actually run)

- `npm run validate` exit 0: Prettier clean; `astro check` 0 errors;
  content check 114 pages; Vitest 76/76; build OK; links 113 pages, 0
  broken; diagrams 146 parsed; search checks passed; C++ 222/222 under
  GCC and Clang.
- All C++ tests on gcc-debug, clang-debug, asan-ubsan: 222/222 each,
  builds with 0 warnings (-Wall -Wextra -Wpedantic -Werror). The tsan
  preset was not run in this phase (no Phase 6 example uses threads).
- `SITE_BASE=/lld/` build: 113 pages, 0 broken links; `dist/` was
  rebuilt with the default base afterwards.
- Phase 6 pages ARC-01 – ARC-15 are `complete` / `reviewed` (AI
  reviewer, Opus, per D-013, not a human expert).
- Phase 6 acceptance (prompt): choices are tied to requirements (each
  page's Step 1 and ARC-15's tables); the domain depends on no
  infrastructure (CMake-enforced in ARC-03/04/05/11); component
  diagrams (dependencies) are separate from sequence diagrams (run-time
  interactions); alternatives and limits on every page.
- Not verified: Mermaid drawing in a browser, visual layout,
  screen-reader output; no browser on this machine.
  (Superseded: headless Chromium checks were run in P10-B1a and P10-F1;
  see "Phase 10 batches". Screen-reader output is still untested.)

## Phase 5 validation (2026-11-18, all actually run)

- `npm run validate` exit 0: Prettier clean; `astro check` 0 errors;
  content check 99 pages; Vitest 76/76; build OK; links 98 pages, 0
  broken; diagrams 119 parsed; search checks passed; C++ 155/155 under
  GCC and Clang.
- All C++ tests on gcc-debug, clang-debug, asan-ubsan: 155/155 each,
  builds with no warnings (-Wall -Wextra -Wpedantic -Werror).
- `SITE_BASE=/lld/` build: 98 pages, 0 broken links (447 before the
  base-path fix in P5-B16).
- Phase 5 pages PAT-00 – PAT-33 are `complete` / `reviewed` (AI
  reviewer, Opus from 2026-11-18, per D-013, not a human expert).
- Not verified: Mermaid drawing in a browser, visual layout,
  screen-reader output; no browser on this machine.
  (Superseded: headless Chromium checks were run in P10-B1a and P10-F1;
  see "Phase 10 batches". Screen-reader output is still untested.)

## Phase 3 validation (2026-11-17, all actually run)

- `npm run validate` exit 0: Prettier clean; `astro check` 0 errors,
  0 warnings; content check 37 pages; Vitest 69/69; coverage no
  mismatches; build OK; links 36 pages, 0 broken; diagrams 34 parsed;
  search checks all passed; C++ 54/54 under GCC and Clang.
- `cpp:report`: 54 tests each on gcc-debug, clang-debug, asan-ubsan; tsan
  preset has 0 tests (no concurrency examples yet).
- `SITE_BASE=/lld/` build: 36 pages, 0 broken links.
- Published content: ORI, CPP, and MOD-01 – MOD-10 pages, all
  `complete` / `reviewed` (AI reviewer, per D-013, not a human expert).
- Not verified: Mermaid drawing in a browser (only parsing is checked),
  visual layout, screen-reader output; no browser on this machine.
  (Superseded: headless Chromium checks were run in P10-B1a and P10-F1;
  see "Phase 10 batches". Screen-reader output is still untested.)

## Phase 2 validation (2026-11-17, all actually run)

- `npm run validate` exit 0: Prettier clean; `astro check` 0 errors /
  0 warnings / 0 hints (44 files); content check 6 pages; Vitest 65/65
  (7 files: schema, navigation, storage, snippets/labels, links,
  coverage/glossary, colour contrast); coverage 4/159 published, no
  mismatches; build 5 pages + Pagefind; links 0 broken; search checks all
  passed; C++ 2/2 under GCC and Clang.
- Search on the production index: `Glossary`, `provenance`,
  `validation labels`, `C++`, `unique_ptr`, `std::unique_ptr`,
  `operator==`, `RAII`, `invariant` each return the expected page in the
  top 5; nonsense query returns none; fixture/home/progress pages never
  appear; `section` filter present and filtering works.
- Base path: `SITE_BASE=/lld/` build has 0 broken links (first run exposed
  a checker bug, fixed).
- Contrast (unit test, WCAG formula): difficulty colours ≥ 4.5:1 and focus
  ring ≥ 3:1 on content and sidebar backgrounds in both themes; link
  colours ≥ 4.5:1.
- Dev server: `/`, `/about/`, `/glossary/`, `/my-progress/`, both fixtures
  → 200; unknown → 404. Fixture HTML contains breadcrumbs, difficulty,
  prerequisite link, concepts, 6 callouts, Verified labels with compiler
  versions, Flawed label, expected output, diagram caption with open text
  description, exercise, previous link.
- Not verified (no browser on this machine): Mermaid drawing, theme
  redraw, button clicks/localStorage in a real browser, mobile menu,
  visual layout at narrow widths, screen-reader output. Storage logic is
  unit-tested with fake and throwing storage.
  (Superseded: headless Chromium checks were run in P10-B1a and P10-F1;
  see "Phase 10 batches". Screen-reader output is still untested.)

## Phase 1 validation (2026-11-17, all actually run)

- `npm run validate`: Prettier check passed; `astro check` 0 errors,
  0 warnings, 0 hints; content check passed (2 pages); Vitest 18/18
  passed; production build passed (2 pages: `/`, `/404`; Pagefind index
  built); C++ tests 2/2 passed under GCC 11.4.0 and Clang 14.0.0.
- `npm run cpp:sanitize`: ASan/UBSan 2/2 passed; TSan preset ran with no
  `concurrency`-labeled tests (none exist yet).
- `npm run cpp:report`: report written; all recorded tests passed.
- Negative checks: an invalid `difficulty` value made `astro sync` fail
  with a schema error (temporary file removed); an altered
  `expected_output.txt` made the CTest output test fail (file restored).
- Dev server: `/` → 200, `/dev/pipeline-fixture/` → 200 (fixture content
  rendered), unknown route → 404.

## Open decisions (proposals in docs/decisions.md)

- None. P-001 – P-006 resolved by D-012.

## Known issues

- Build warnings (harmless): sitemap skipped because `SITE_URL` is not
  set; "Entry docs → 404 was not found" (Starlight uses its default 404);
  the Vite chunk-size warning for the Mermaid chunk is silenced by
  `chunkSizeWarningLimit: 700` (P10-F1; documented in SETUP.md §8).
- `npm audit`: 2 low-severity advisories (GHSA-238p-pmpm-9mq7 in `katex`,
  reported for `katex` and `mermaid`). Accepted in P10-F1: the fix needs
  Mermaid 12 (breaking), and the diagrams use no math. Revisit with a
  Mermaid 12 decision; record in docs/maintenance.md when it is written.
- Client-side features: headless Chromium checks were run in P10-B1a and
  P10-F1 (165 pages, 25/25 keyboard interactions) and are kept as
  `npm run test:browser:pages` / `test:browser:interact`. Not covered:
  other browsers, screen readers.
- The user environment sets `NODE_TLS_REJECT_UNAUTHORIZED=0`, which
  disables TLS certificate verification for npm/Node; every command prints
  a warning. Not changed by the project.
- Home directory is over its disk quota (npm failed with EDQUOT in
  `~/.npm`); npm cache redirected to `.tools/npm-cache`.
- `clang-format`, `clang-tidy`, `cppcheck` not installed; not run.
- `prompts/phase-01-foundation` lacks the `.md` extension.
- Without git, GitHub Pages deployment (D-008) needs revisiting. P10-F4
  prepared `.github/workflows/deploy.yml` and docs/deployment.md; the owner
  must create the repository, push, and enable Pages. Not deployed.
- `LLD_CHECK_EQ` binds `const auto&` to its arguments, so
  `LLD_CHECK_EQ(f().member, x)` refers into a destroyed temporary. Caught
  twice in P3-B10/B11 (Clang `-Wdangling-gsl`, ASan); tests now copy into
  locals first. Possible fix (not made; harness is approved): copy the
  values inside the macro.
- `example.json` `kind` values are not validated by any check.
- Resolved in P10-F1: `@astrojs/markdown-satteri` is now declared in
  package.json (`^0.4.10`).

### P8-B2 — CS-02 vending machine (complete, 2026-11-19)

- `/case-studies/vending-machine/` complete/reviewed/validated: request,
  clarifying questions, FR-1–FR-8, NFR-1–NFR-4, UC-1–UC-3 with
  acceptance criteria, INV-1–INV-5, entities, class outlines, state
  representation compared (enum + fields, State pattern, variant),
  change-making (greedy fails with a limited box; backing-off search),
  plan/drop/commit ordering, step-by-step build with a flawed enum
  version, three diagrams plus a card-sale state and sequence diagram,
  tests, concurrency and power loss, the card-payment change (FR-9 –
  FR-11, UC-4, the five compile errors, a flawed `get_if` chain),
  interview tables, limitations, traceability, exercise (card timeout).
- examples/case-studies/vending-machine: step-1 (coins, 18 tests) and
  step-2 (card payment through a `CardPayments` stand-in, 12 tests),
  each with a demo and expected output.
- Verified while writing: adding only `AwaitingCard` to the step-1
  `State` stops GCC 11 at exactly the five visits; ten hand mutations
  of step 1, the nine behaviour-changing ones each caught.
- Opus review: 2 MUST-FIX (trace coin counts, "what did not move"
  claims), 6 SHOULD-FIX, 4 NITs; all applied. Code changes: the
  invariant test now restocks after a jam and checks that it really
  sells and jams (18 and 5); `choose` during a card sale returns
  `present_card` with that sale's price instead of `no_credit`.
- Also fixed: a `: ` in CS-01's provenance note broke YAML parsing
  (the CS-01 review-sentence edit); a `\x27` escape in the CS-02
  example.json.
- Checks: `npm run validate` exit 0 (140 pages, 88 unit tests, 0 broken
  links, 180 diagrams). `npm run cpp:report` exit 0: 296 tests on each
  of gcc-debug, clang-debug, asan-ubsan (6 tsan).

### P8-B1 — CS-01 parking lot (complete, 2026-11-19)

- `/case-studies/parking-lot/` complete/reviewed/validated: request,
  clarifying questions, FR-1–FR-11, UC-1–UC-5 with acceptance criteria,
  INV-1–INV-4, entities, class outlines, pattern choices (enums over a
  vehicle hierarchy, a shared `const` fee rule held by each ticket),
  step-by-step build, scenarios, tests, concurrency sketch, two changes
  (floors, EV chargers), interview time-box, limitations, traceability,
  exercise (capped daily rule).
- examples/case-studies/parking-lot: four steps, each with its own tests;
  demos for steps 2 and 4.
- Opus review: 5 MUST-FIX (reversed mutation wording, step-4 charger
  explanation, `ev_car` cost claim, FR-2 traceability tests, the
  concurrency sketch's scope), 9 SHOULD-FIX, 13 NITs; all applied,
  including a throw path in the concurrency sketch, `Prices` designated
  initializer wording (page and `fees.hpp`), and a forward-in-time test
  entry. Home page NITs from the same review applied (`const` wording,
  `resume.ts` comment).
- Checks: `npm run validate` exit 0 (139 pages, 88 unit tests, 0 broken
  links, 175 diagrams). `npm run cpp:report` exit 0: 292 tests on each of
  gcc-debug, clang-debug, asan-ubsan (6 tsan), including the six
  `cs_parking_*` targets. The eleven hand mutations were run while writing;
  the reviewer repeated only one (window boundary), which was caught.

### P8-B0 — CS-00 and case-study scaffolding (complete, 2026-11-19)

- CS-00 `/case-studies/` complete/reviewed. Opus review: no MUST-FIX;
  all SHOULD-FIX and most NITs applied (template element, traceability
  format with a Code column, payment stand-in wording, concurrency
  example, senior row, table labels).
- docs/case-study-template.md: authoring skeleton (batches a/b, page
  order, example layout, stubbed external services).
- ORI-04 roadmap wording aligned with CS-00.
- examples/CMakeLists.txt adds `case-studies`.
- Checks: `npm run validate` exit 0 (138 pages, 0 broken links, 172
  diagrams, 83 unit tests).

### Home page rebuild (SUP-00, user request, 2026-11-19)

- `index.mdx`: lead sentence and three buttons (Start reading, Choose a
  study path, See a complete case study); a "welcome back" strip; "One
  request, start to finish" (seven steps taken from CS-01); three path
  cards linking to ORI-04's path anchors; section overview; how lessons
  are written; reader tools. No hero banner (master prompt: no
  oversized landing sections); sidebar kept.
- `src/components/HomeSections.astro`: one card per curriculum section,
  counted from frontmatter at build time (lessons, difficulty mix, link
  to the first lesson; "Planned" when none is published).
  `src/data/sections.ts` gains a `summary` per section.
- `src/components/HomeResume.astro` + `src/lib/resume.ts`: reads the
  browser-local reader state; shows the read count and the next unread
  lesson; hidden for new readers or blocked storage.
  `tests/resume.test.ts` (5 tests).
- `src/styles/reader.css`: home lead and button row.
- Checks: `npm run validate` exit 0 (139 pages, 88 unit tests, 0 broken
  links, 175 diagrams). Headless Chromium (`.tools/pw/check-home.mjs`,
  browsers in `.tools/ms-playwright`) on the built site, dark 1440px,
  light 1440px, light 390px: the strip is hidden for a fresh reader and
  shown after two read marks ("2 of 133", next unread
  `/orientation/design-workflow/`); no console errors; screenshots
  inspected; button spacing on narrow screens fixed. Not tested: screen
  readers, Firefox/Safari.
- Noted, not changed: about.mdx "Limitations" still says most sections
  are unpublished (stale; for the Phase 10 audit).

### P8-B3 — CS-03 library management (complete, 2026-11-19)

- Page `src/content/docs/case-studies/library-management.mdx` (CS-03):
  clarifying questions (titles vs copies, no loan history, the city's
  database), FR-1 – FR-9, NFR-1 – NFR-4, AC-1.1 – AC-5.1, INV-1 – INV-5,
  entity sketch, ClassOutline, "where each rule lives", trace, copy-status
  state diagram, check-in sequence, callouts (Book with a count; Loan
  entity vs status; flags vs variant; repository boundary), concurrency
  (lost update, cross-record loan limit, morning job, INV-3 race), the
  change (hold queue, FR-10/FR-11, AC-6.1 – AC-6.5), interview tables,
  limitations, traceability, exercise (five holds per member).
- Example `examples/case-studies/library-management` (step-1, step-2):
  23 and 30 tests; demos match expected output.
- Independent Opus review: rebuilt both steps, confirmed the ten compile
  errors in five functions and the thirteen mutations; found four
  surviving mutations (copy checked before member, renew ignoring fines,
  hold with own set-aside copy, cancel of a set-aside hold skipping
  route), an untested and unspecified renewal rule, INV-2 unreachable in
  the sixty-day test, a missing INV-3 race, a wrong exercise answer, one
  gendered pronoun, and small wording issues. All applied: tests added
  in both steps, FR-3/AC-2.2 updated, traceability corrected, limitations
  added. Twenty-two mutations now all caught.
- Search check fix: a one-letter variable `q` in a step-2 test made
  Pagefind match the nonsense query; renamed `queue`.
- Checks: `npm run validate` exit 0 (141 content pages, 88 unit tests,
  0 broken links, 183 diagrams, search checks pass, 300 C++ tests);
  `npm run cpp:report` exit 0 (300 per preset, tsan 6).

### P8-B4 — CS-04 logging framework (complete, 2026-11-19)

- Page `src/content/docs/case-studies/logging-framework.mdx` (CS-04):
  FR-1 – FR-7, NFR-1 – NFR-5, AC-1.1 – AC-8.2, INV-1 – INV-7, class and
  sequence diagrams, callouts (global logger flawed + corrected; Chain of
  Responsibility or not; formatter as function; block or drop; lazy
  messages; noexcept and where failures go), step 1 and step 2 code,
  shutdown, tests, concurrency, the change (fields, JSON lines, rotating
  file, AC-9.1 – AC-10.5), interview, limitations, traceability,
  exercise (a "records dropped" notice).
- Example `examples/case-studies/logging-framework` (step-1, step-2):
  22 and 33 tests; demos match expected output; tsan preset runs both
  test suites.
- Independent Opus review: found buffered file writes reporting a full
  disk late (or never), the clock's thread safety undocumented, visit
  lambdas accepting converted types, the global-logger block not
  labelled flawed, an inexact queue bound and flush invariant, a wrong
  shutdown explanation, and the block-or-drop overtaking case. All
  applied: per-line flush with close-and-reopen in FileSink and
  RotatingFileSink, exact-type visit lambdas (a double or a const char*
  added to Value now fails both visits on both compilers), new tests
  ac_8_2 (FileSink on /dev/full) and ac_10_5 (rotation after a failed
  write).
- Mutation: 34 hand-written mutants applied by script
  (/tmp/soc/cs04_mutate.py, not in the repo); all fail at least one
  step 2 test, two by hanging. A first run was invalid because two runs
  shared one work directory; rerun alone. The run also exposed a test
  that hung (ac_10_5 reading /dev/full); fixed.
- Checks: all four presets pass for cs_logging; tsan ×10 clean;
  `npm run validate` exit 0 (142 pages, 88 unit tests, 0 broken links,
  188 diagrams, search checks pass); `npm run cpp:report` exit 0 (308
  per preset, tsan 10; the count includes the CS-05 example).

### P8-B5 — CS-05 cache with eviction policies (complete, 2026-11-19)

- Page `src/content/docs/case-studies/cache-eviction.mdx` (CS-05):
  FR-1 – FR-10, NFR-1 – NFR-5, AC-1.1 – AC-8.5, INV-1 – INV-5, class
  diagram, LRU/LFU/deadline structure diagrams, callouts (insert then
  evict flawed + corrected; switch in the cache flawed + Strategy; run
  time vs template policy; a dedicated LRU; LFU aging; shared_lock in
  get flawed + plain mutex; load under the lock flawed), verification
  trace, demos, tests, mutation results with the surviving mutant
  explained, interview, limitations, traceability, exercise
  (single-flight get_or_load).
- Example `examples/case-studies/cache-eviction` (step-1, step-2) with
  example.json: 21 and 34 tests; demos match; tsan preset runs both.
- ADV-10 caching.mdx now links CS-05 (the advanced callout and the
  "ordered by expiry time" sentence).
- Independent Opus review: no high-severity issues. Applied: const on
  contains does not reach the policy; the surviving-mutant argument
  completed (on_access never leaves an empty first bucket; the reviewer
  fuzzed the mutant against the real policy with no difference); the
  exercise answer reworked (promise only on the loading path, only the
  load inside the try, ttl checked first, broken-promise cases stated,
  load cycles deadlock) and re-verified (35 tests, plain, ASan/UBSan,
  TSan ×10); multimap erase cost, narrowed strong guarantee (also in
  cache.hpp), V move constructor reason, INV numbering in cache.hpp,
  "advance" not "move" for the clock, and several wordings.
- Checks: `npm run validate` exit 0 (143 pages, 88 unit tests, 0
  broken links, 192 diagrams, search checks pass); `npm run cpp:report`
  exit 0 (308 per preset, tsan 10).

### P8-B6 — CS-06 notification service (complete, 2026-11-19)

- Page `src/content/docs/case-studies/notification-service.mdx` (CS-06):
  FR-1 – FR-9, NFR-1 – NFR-4, AC-1.1 – AC-8.8, INV-1 – INV-4, class,
  state, sequence, and component diagrams, callouts (notifier calls the
  SDKs flawed + Adapter; sleeping retry flawed + scheduled run_due;
  send as you render flawed + decide then act; idempotency per (id,
  channel) and at-least-once SMS), an Observer sketch ("Who calls
  notify?"), verification trace, demos, tests, mutation results,
  quiet hours and a sliding-window rate limiter as the change,
  interview, limitations, traceability, exercise (on_final listeners).
- Example `examples/case-studies/notification-service` (step-1, step-2)
  with example.json: 29 and 44 tests; demos match; single-threaded, so
  tsan builds it but runs none of its tests.
- Mutation (scratch): step 1 16/17 killed, step 2 18/20 after two
  added tests; survivors explained on the page as equivalent.
- Independent Opus review: no code defects in the example. Applied:
  step 2 UC-7/UC-8 and AC lists added; the exercise now limits a
  nested notify to another id and explains the same-id double attempt
  the reviewer reproduced; run_due erase-first reason corrected; the
  flawed render loop no longer dereferences a null contact; wording on
  the contact pointer, random-test checks, AC-8.6, std::function
  captures, and scratch-only verification.
- Checks: `npm run validate` exit 0 (144 content pages, 88 unit tests,
  0 broken links, 196 diagrams, search checks pass); `npm run
  cpp:report` exit 0 (312 per preset, tsan 10).

### P8-B7 — CS-07 ATM workflow (complete, 2026-11-19)

- Page `src/content/docs/case-studies/atm.mdx` (CS-07): FR-1 – FR-9,
  NFR-1 – NFR-5, UC-1 – UC-7, INV-1 – INV-7, class, state (ATM, journal
  stages, deposit stages), and sequence diagrams; six flawed and
  corrected pairs (charge first, no journal, ATM counts PINs, PIN as a
  string, bool flags, counter ids); the case against the State
  pattern; verification trace; demos; tests; daily limit and deposit
  flow as the change; interview; limitations; traceability; exercise
  (partial jam count).
- Example `examples/case-studies/atm` (step-1, step-2) with
  example.json: 29 and 44 tests; demos match; single-threaded, so tsan
  builds it but runs none of its tests.
- Mutation (scratch): step 1 8/8, step 2 11/11 killed.
- Independent Opus review: no code defects, no must-fix. Applied:
  ac_7_6 now covers a credit applied with the reply lost and one never
  applied; ac_1_2 and ac_2_1 give the second ATM its own machine id;
  wording on the journal's order checks, test checks, the step 1
  restart and step 2 demo, what moved, the deposit order, unknown vs
  conflict, bank-side session expiry after a power cut (FR-6, INV-5,
  limitations), escrowed notes after a crash at expecting; state
  diagrams gained the empty-cassette start and operator paths.
- Checks: `npm run validate` exit 0 (145 content pages, 88 unit tests,
  0 broken links, 201 diagrams, search checks pass); cs_atm presets
  pass on gcc-debug, clang-debug, asan-ubsan.

### P8-B8 — CS-08 shopping cart (complete, 2026-11-27)

- Page `src/content/docs/case-studies/shopping-cart.mdx` (CS-08): FR-1 –
  FR-9, NFR-1 – NFR-5, UC-1 – UC-6, INV-1 – INV-8, entity, class, order
  state, and checkout sequence diagrams; seven flawed and corrected
  pairs (money as double, price kept in cart, a new order per press,
  reserve line by line, coupons in typed order, coupon used before
  payment, a flag-per-rule coupon); an honest verdict on Strategy for
  promotions; verification trace; demos; tests; coupon stacking rules
  as the change (each rule, where it lives, why; a pass 2 refusal does
  not free its place); interview; limitations; traceability; exercise
  (a total use limit, answer illustrative and not compiled).
- Example `examples/case-studies/shopping-cart` (step-1, step-2): 29
  and 45 tests; demos match expected output. Added the missing
  `// [/snippet:world]` closing marker in both test files (marker
  lines only); prettier reformatted `example.json`.
- Mutation (scratch): 18/18 killed across the two steps.
- Checks: `npm run validate` exit 0 (146 content pages, 88 unit tests,
  0 broken links, 205 diagrams, search checks pass); cs_cart presets
  pass on gcc-debug, clang-debug, asan-ubsan.
- Independent Opus review (2026-11-27): no must-fix in behaviour; the
  coupon rules, holds, payment paths, traces, and numbers check out
  against the code and expected output. Applied (page only): the
  traceability rows (FR-5 names `commit`, not `sell`; FR-4 is steps 2
  and 3 of `submit` and lists `ac_3_3`); the stacking table and summary
  no longer claim the total never depends on typed order (only once the
  coupons are accepted); the step 1 demo table says `k-2` was not found
  rather than "new key"; the flawed per-press sketch says two charges,
  not two reservations; provenance and review status updated. Then applied
  (2026-11-27, main session): `CouponBook` built a `UseKey` copy inside `reserve`'s catch block and
  in `commit` and `release`, so lack of memory there can leave a hold
  half settled, and the comment "erase cannot throw" overstates it; a
  fix now stores the `UseKey`s in `holds_`, so the undo, `commit` and
  `release` copy nothing; a new test checks that a pass 2 refusal keeps
  its place and pass 1 refusals are listed first.
- Checks after review: `npm run validate` exit 0 (146 content pages,
  88 unit tests, 0 broken links, 205 diagrams, search checks pass; its
  example build ran 320 of 320 CTest tests on gcc-debug and clang-debug,
  cs_cart included, after the code fix). Later the same day `presets.sh cs_cart` ran:
  gcc-debug, clang-debug and asan-ubsan each pass 4 of 4.

### P8-B9 — CS-09 expense sharing (complete, 2026-11-28)

- Page `src/content/docs/case-studies/expense-sharing.mdx` (CS-09,
  `contentStatus: complete`, `reviewStatus: reviewed`): FR-1 – FR-8,
  NFR-1 – NFR-5, UC-1 – UC-8, INV-1 – INV-5; class diagrams for step 1
  and step 2 and an add-expense sequence diagram, each with a text
  equivalent; walkthroughs (allocate on the groceries, checking an
  expense, settle-up, the random invariant test, `to_base` cent by
  cent, three step 2 expenses); five flawed and corrected pairs (money
  as double, remainder dropped, a string split type, pairwise debts
  with no invariant, converting each share) plus an illustrative
  `SplitRule` Strategy sketch and why the variant fits; greedy
  settle-up's 4-versus-3 case; verification trace; both demos; tests
  with the real mutation list; fixed-rate currencies as the change,
  with honest limits (100 minor units, rate floor and cap, fixed rates);
  interview; limitations (concurrency not handled, no history);
  traceability; exercise (a `ByShares` split, answer illustrative,
  checked in a scratch copy of step 1: 27 tests pass on GCC, Clang,
  ASan+UBSan).
- Example `examples/case-studies/expense-sharing`: unchanged; every
  region shown already had markers (no markers added). 25 and 34
  tests; mutation 19/19 killed (scratch copy of step 2).
- Sidebar: automatic from frontmatter, as for the ATM and cart pages.
- Checks: prettier + `check-content` pass (147 pages); `npm run
  validate` exit 0 (147 content pages, 88 unit tests, 0 broken links,
  208 diagrams parsed, search checks pass). Presets not rerun (no code
  or marker changes).
- Independent Opus review (2026-11-28): no must-fix in behaviour; splits,
  rejection reasons, `allocate`, 0% members, caps, the zero-sum and
  refusal tests, greedy settle-up, `to_base`, and every trace and demo
  number check out against the code and expected output. Applied: the
  page's `max_amount` paragraph and step 1 `money.hpp` comment no longer
  say step 1 uses exact parts as weights (that is step 2; step 1's
  largest product is 10^11); interview answer 3 no longer says the
  compiler checks every kind (only `std::visit` would; the code uses
  `get_if`); the `split.hpp` comment (both steps), Strategy point 4 and
  the `RuleExpense` sketch comment no longer claim an `Expense` compares
  or uses no heap; the string-split callout says exactly where reading
  cents as percents goes wrong; half up versus half to even is a stated
  choice, not a consequence of non-negative amounts; the verification
  trace cites steps 1 to 3 of the walkthrough; the step 2 hotel
  walkthrough mentions the payer and name checks; step 2 `split.cpp`
  comments clarified (exact parts equal the shares only in the base
  currency; "part 3 below"); a test comment reflowed. Comment-only code
  changes. Provenance and review status updated.
- Checks after review: `presets.sh cs_split`: gcc-debug, clang-debug,
  asan-ubsan each pass 4 of 4 (tsan builds, runs none); `npm run
  validate` exit 0 (147 content pages, 88 unit tests, 0 broken links,
  208 diagrams, search checks pass, 324 of 324 CTest tests).

### P8-B10 — CS-10 ticket reservation (complete, 2026-11-28)

- Page `src/content/docs/case-studies/ticket-reservation.mdx` (CS-10,
  `contentStatus: complete`, `reviewStatus: reviewed`): FR-1 – FR-8,
  NFR-1 – NFR-5, UC-1 – UC-8, INV-1 – INV-6; a class diagram, seat and
  hold-status state diagrams, and a sequence diagram of a hold expiring
  during payment (with the refund), each with a text equivalent;
  walkthroughs (two holds in the demo, every way out of `confirm`, the
  latch in AC-6.1, `first_block` on the step 2 demo); six flawed and
  corrected pairs (check-then-act across two lock scopes, charging under
  the lock, two bools for a seat, holding seats one by one, a timer
  thread or a clock read before the lock, confirm keyed by nothing);
  one mutex per show and when finer locks pay; three-part confirm,
  idempotency and the condition-variable wait, the re-check and refund,
  `abandon_confirm`; the `during_charge` hook; what the thread tests
  prove and cannot; group bookings as the change; interview with
  questions; limitations (records never deleted, a refund that throws is
  lost, one process, no fairness); traceability; exercise (cancel a
  booking, answer illustrative, checked in a scratch copy of step 1: 34
  tests pass on GCC and Clang with ASan+UBSan, and GCC TSan in three
  runs).
- Example `examples/case-studies/ticket-reservation`: markers added
  (`demo` in both `main.cpp`; `lock-thread-tests`,
  `confirm-thread-tests`, `random-thread-test`, `payment-failure-tests`
  in step 1 tests; `abandon-confirm` in step 1 `show.cpp`); comment-only
  changes to the `expire` and `abandon_confirm` comments in both
  `show.cpp` files. 31 and 45 tests; mutation 14/14 as reported with the
  example (not rerun).
- Sidebar: automatic from frontmatter, as for the ATM and cart pages.
- Checks: prettier + `check-content` pass (148 pages); presets
  `gcc-debug`, `clang-debug`, `asan-ubsan` 4/4 tests pass, `tsan` 2/2
  with `--repeat until-fail:10`; `npm run validate` exit 0 (148 content
  pages, 88 unit tests, 0 broken links, 212 diagrams parsed, search
  checks pass).
- Independent Opus review (2026-11-28): seat moves, lazy expiry, the
  three-part confirm (wait, re-check, refunds, `abandon_confirm`),
  group selection, every trace, and both demos check out against the
  code and expected output. Applied: code fix, `Show::hold` (step 1) and
  `place_hold` (step 2) now make the hold record before marking seats,
  so an allocation failure can no longer leave seats held by a hold with
  no record (no test: out of memory cannot be injected without a custom
  allocator); test fix, AC-6.6 never reached the wait (a no-wait mutant
  passed it 50 of 50 in a scratch copy), now keeps the payment in
  flight 200 ms and checks the repeat has not answered (mutant fails it
  20 of 20); page no longer says the hook may send the same confirm
  again on its own thread (it would wait for itself; fake's comment
  says so too), "pass 2 cannot fail" made exact, locked-step cost
  claim qualified (expire_due walks every record), the AC-6.7 clock
  thread "can" expire holds mid-payment, the confirm table covers a
  waiter after a thrown charge, the exercise sketch's `CancelError`
  is declared where it is used, the exercise run claim marked as
  reported and not rerun, an out-of-memory limitation in
  `finish_confirm` added, and the checks paragraph dated. Comments
  fixed in `show.hpp`, `booking_service.hpp`, `seat.hpp`,
  `payment.hpp` (both steps), step 1 `main.cpp` (they/them), and the
  stress-test comment. Demos unchanged. Provenance and review status
  updated.
- Checks after review: `presets.sh cs_ticket`: gcc-debug, clang-debug,
  asan-ubsan each pass 4 of 4; tsan 2 of 2 with `--repeat
  until-fail:10`; the six flawed sketches recompiled syntax-only with
  g++ and clang++; `npm run validate` exit 0 (148 content pages, 88
  unit tests, 0 broken links, 212 diagrams, search checks pass, 328 of
  328 CTest tests).

### P8-B11 — CS-11 task scheduler (complete, 2026-11-28)

- Page `src/content/docs/case-studies/task-scheduler.mdx` (CS-11,
  `contentStatus: review`, `reviewStatus: not-reviewed`,
  `cppStatus: validated`, until the review): FR-1 – FR-7, NFR-1 – NFR-5,
  UC-1 – UC-6 with AC-7/AC-8 thread checks, INV-1 – INV-7; an entity sketch, a class diagram, task
  state diagrams for step 1 and step 2, and a sequence diagram of the
  heartbeat at 35 s on a manual clock, each with a text equivalent;
  walkthroughs (`run_front` and `next_slot` on the demo heartbeat,
  `shutdown(drain)` in the demo, AC-8.3, `backoff` on fetch and AC-9.3,
  `schedule_all` on the demo pipeline, `cancel_dependents` on AC-10.4,
  the two forced-order tests), plus a lost wake-up table; six flawed and
  corrected pairs (task run under the lock, polling with `sleep_for`,
  waker notifying without the lock, detached threads, next run from the
  finish, one `try` around the loop), compiled syntax-only with g++ and
  clang++ against a stand-in class; retries and dependencies as the
  change (FR-8, FR-9, UC-9 – UC-12); interview with questions;
  limitations (no overflow guard on `now + delay`, one process, no
  persistence, no fairness, records never erased, step 1 lacks the
  AC-12 tests); traceability; exercise (fixed gap, answer illustrative,
  checked in a scratch copy of step 1: 2 new tests pass on GCC and Clang
  with no warnings, 38 + 2 pass under GCC TSan).
- Example `examples/case-studies/task-scheduler`: markers only (`idle`
  in step 1 `scheduler.cpp`; `demo` in both `main.cpp`; `blocker`,
  `timing-tests`, `cancel-tests`, `callable-test`, `shutdown-tests`,
  `wake-test`, `race-test` in step 1 tests; `retry-tests`,
  `dependency-tests`, `cycle-test`, `chain-test`, `hook-clock`,
  `forced-race-tests` in step 2 tests). 38 and 73 tests; mutation 16/16
  for step 2 as reported with the example (not rerun).
- Mutants run for this page (scratch copies, g++ `-O1`): step 1, four of
  six caught; not caught: callable destroyed under the lock (AC-4.7
  holds its own `shared_ptr` copy, so it cannot see the lock; its
  comment overstates it) and `time_moved` without the lock (5 runs).
  Step 2 with the same `time_moved` mutant hung in 3 of 3 runs. Open:
  strengthen AC-4.7 and fix its comment (not done: code was out of scope
  for this batch).
- Sidebar: automatic from frontmatter, as for the ATM and ticket pages.
- Checks: prettier + `check-content` pass (149 pages); presets
  `gcc-debug`, `clang-debug`, `asan-ubsan` 4/4 tests pass, `tsan` 2/2
  with `--repeat until-fail:10` (run after the markers were added);
  `npm run validate` exit 0 (149 content pages, 88 unit tests, 0 broken
  links, 217 diagrams parsed, search checks pass, C++ 332/332).
- Independent Opus review (2026-11-28): the queue, node handles,
  run-unlocked, periodic planning, cancel, shutdown, waker, retries,
  `schedule_all`, the cascades, every trace, and both demos check out
  against the code and expected output; no scheduler defect found.
  Applied: test fixes, AC-4.7 (both steps) now gives the scheduler the
  only reference to the callback object (it kept a copy, so destroying
  the callable under the lock went unseen); step 1 now has group 12
  (AC-12.1, AC-12.2), 40 tests. Mutation in scratch copies: 7 step 1
  mutants and 2 step 2 mutants, all caught (lock mutants by hanging in
  AC-4.7 or AC-12.1). Page: mutation table and run claims replaced with
  the review's runs; lock-granularity claim softened (shutdown sweeps
  and cascades under the lock); new limits (callables cancelled by
  shutdown or dependency destroyed in `~Scheduler`, so they must not
  call back); NFR-2 now Tested; exercise recheck 42/42 incl. tsan;
  `contentStatus: complete`, `reviewStatus: reviewed`. Checks:
  presets gcc-debug, clang-debug, asan-ubsan 4/4, tsan 2/2 with
  `--repeat until-fail:10`; `npm run validate` exit 0 (149 content
  pages, 88 unit tests, 0 broken links, 217 diagrams, search pass).

### P8-B12 — CS-12 elevator (complete, 2026-11-28)

- Page `src/content/docs/case-studies/elevator.mdx` (CS-12,
  `contentStatus: review`, `reviewStatus: not-reviewed`,
  `cppStatus: validated`, until the review): FR-1 – FR-7, NFR-1 – NFR-5,
  UC-1 – UC-7 (AC names match the tests), INV-1 – INV-6; a class
  diagram, car state diagrams for step 1 and step 2, sequence diagrams
  of the demo's hall call 8 down and of taking car B out of service,
  each with a text equivalent; walkthroughs (car A tick by tick in the
  step 1 demo, `nearest_car` on the AC-4.1 values, `choose_car` keys on
  the demo calls, the random run, the step 2 demo); a verification
  trace; Strategy and `std::function` compared with the function
  pointer (both illustrative); five flawed and corrected pairs (two
  bools, distance-only dispatch, first-come first-served, a thread per
  car, maintenance that drops calls), compiled syntax-only with g++ and
  clang++ against the example headers; the distance-only and
  collective-control comparisons from a scratch run against step 1, the
  FIFO figure by hand; express cars and maintenance as the change;
  interview with questions; limitations (no passengers or capacity, no
  real time, no door or safety systems, single process, rules are
  estimates, no reassignment, the random run would not see a dropped
  call); traceability (NFR-3 out-of-memory and NFR-4 by reading the
  code); exercise (second-turn estimate, answer checked in a scratch
  program with GCC only).
- Example `examples/case-studies/elevator`: markers only
  (`transitions`, `go` in step 1 `car.cpp`; `demo` in both `main.cpp`;
  `return-to-service` in step 2 `building.cpp`) and one comment in step
  1 `legal_transition`. Mutation 16/17 (survivor equivalent) as reported
  with the example (not rerun).
- Sidebar: automatic from frontmatter, as for the ATM page.
- Checks: prettier + `check-content` pass (150 pages); presets
  `gcc-debug`, `clang-debug`, `asan-ubsan` 4/4 tests pass, `tsan` builds
  and runs no tests (run after the markers were added); `npm run
  validate` exit 0 (150 content pages, 88 unit tests, 0 broken links,
  222 diagrams parsed, search checks pass, C++ 336/336).
- Independent Opus review (2026-11-28): car state machine, collective
  control, `nearest_car` and the (cost, distance, index) tie-break,
  check-before-change, express filter, hand-back, waiting, parking and
  return, every trace, both demos, and the scratch comparisons (rerun)
  check out; no controller defect found. Applied: step 2 random run now
  counts a request as served only if a car is open on its floor (facing
  its way) when its light goes off, else `lost` (AC-5.1 checks 0);
  AC-7.10 gains a case where the passenger stop at the maintenance floor
  comes first. Mutants in scratch copies (g++): hand-back loop deleted,
  caught by all 6 AC-5.1 runs (passed them without the new check) and
  AC-7.1/7.5/7.8; park at the maintenance floor with stops left, caught
  by AC-7.10 and 2 AC-5.1 runs. Comments fixed: `describe` example
  order, `step` header, case 3 of `nearest_car`, step 1 `settled`, the
  random-run bound (both steps). Page: worst case is 2(n - 1) floors of
  travel, not about 3n; bound explained against it; step 2 adds five
  moves, not three; exercise answer no longer given away in the
  `nearest_car` walkthrough and "Choosing the rule"; dropped-call
  callout, step 2 test account, and limitations updated; stop cost and
  two sketch comments reworded; `contentStatus: complete`,
  `reviewStatus: reviewed`. Checks: presets gcc-debug, clang-debug,
  asan-ubsan 4/4, tsan builds (no tests); inline sketches syntax-only
  with g++ and clang++, no warnings; `npm run validate` exit 0 (150
  content pages, 88 unit tests, 0 broken links, 222 diagrams, search
  pass, C++ 336/336).

### P8-B13 — CS-13 chess (complete, 2026-11-28)

- Page `src/content/docs/case-studies/chess.mdx` (CS-13,
  `contentStatus: review`, `reviewStatus: not-reviewed`,
  `cppStatus: validated`, until the review): FR-1 – FR-6, NFR-1 – NFR-5,
  UC-1 – UC-5 (AC names match the tests), INV-1 – INV-7; an entity
  sketch, a class diagram, GameState diagrams for step 1 and step 2,
  and a sequence diagram of the demo's mating `h5f7`, each with a text
  equivalent; walkthroughs (the cost of legality on a copy, `e5d6` en
  passant through make and unmake, where `check` stops each demo
  refusal, the random undo test, the step 2 demo clocks, SAN with three
  queens); a verification trace; enum vs hierarchy vs variant compared
  (variant sketch illustrative); four flawed and corrected pairs (piece
  hierarchy that sees two squares, king safe "now", two-square undo
  record, SAN rivals from pseudo-legal moves) plus a wall-clock chess
  clock, compiled syntax-only with g++ 11.4 and clang++ 14 against the
  step 1 headers; the king-safe-now and pseudo-legal SAN sketches also
  run on the quoted positions; Command without a hierarchy and Memento
  compared (sizes measured: Position 792 bytes, MoveRecord 60, g++
  11.4); perft as an oracle and its limits (timing 63 ms at -O2 for
  depth 4, measured once); clocks and PGN as the change; interview with
  questions; limitations (no repetition or insufficient-material draws,
  fifty-move rule without a claim, material-only flag rule, copy-based
  legality, no engine, single process, no PGN import); traceability;
  exercise (threefold repetition, answer checked in a scratch copy of
  step 1 with GCC, Clang, and ASan + UBSan; the 30 step 1 tests also
  pass against it).
- Example `examples/case-studies/chess`: comment-only changes and
  markers. Comments in step 1 `position.cpp` (copied to step 2 so the
  two stay identical), step 2 `chess_clock.cpp` `take_back`, step 2
  `pgn.cpp`, and the tests (`ac_5_5` in both steps, `ac_6_3`). New
  markers: `perft-tests`, `castling-tests`, `random-undo` (step 1
  tests); `clock-tests`, `san-tests` (step 2 tests). Mutation 24/25 as
  reported with the example, survivor covered by AC-7.10 (not rerun).
- Search: Pagefind prefix-matched the lone letter "q" (promotion
  letters, castling letters, and the board print in code and demo
  output, which cannot change) against the nonsense query `qjzvwk`.
  Five blocks on the page (`parse-move`, `from-fen`, `check`, `play`,
  and the step 1 output) are wrapped in `<div data-pagefind-ignore>`;
  prose and sketches were reworded. Reviewer: confirm this is
  acceptable, or change the check's query instead.
- Sidebar: automatic from frontmatter, as for the ATM page.
- Checks: prettier + `check-content` pass (151 pages); presets
  `gcc-debug`, `clang-debug`, `asan-ubsan` 4/4 tests pass, `tsan` builds
  and runs no tests (run after the markers and comments); `npm run
  validate` exit 0 (151 content pages, 88 unit tests, 0 broken links,
  227 diagrams parsed, search checks pass, C++ 340/340).
- Independent Opus review (2026-11-28): move generation, castling
  conditions and rights, en passant (incl. the rank pin), promotion,
  check, mate, stalemate, fifty-move rule, make/unmake, FEN, clock
  arithmetic and undo policy, could_mate, SAN disambiguation, PGN
  tags and wrapping, both demos, every trace, and the perft values
  (the published ones) check out. Rerun for the page: sizes (792 / 60
  / 12 bytes), 43 and 30 pseudo-legal moves in the mate trace, the e5d6
  record, the three king-safe-now cases and the pinned-SAN sketch.
  Applied: `from_fen` accepted an empty castling field (two spaces in
  a row) as "no rights"; now refused (both steps, identical), with a
  bad-FEN case in AC-1.2; AC-2.6 gains a rook that takes back on h1, so
  the refusal now comes from the lost right, not a missing rook (the
  test comment claimed this before it was tested). Step 2 `undo` and
  `redo` header comments now name the on-time refusals. Page: perft
  timing re-measured (59 – 61 ms at -O2, about 700 ms at -O0, three
  runs, AMD EPYC 7H12 server, stated as machine-specific; it had said
  63 ms on a "laptop-class" machine); "a few million" and "millions"
  of positions corrected to about 426,000 perft leaves per test
  program; the variant row no longer says every visit stops compiling
  (a catch-all such as `points_of`'s does not); the repetition
  interview answer no longer gives away the exercise; demo output
  reading and the clock walkthrough's last row corrected;
  `contentStatus: complete`, `reviewStatus: reviewed`. Search
  workaround kept: the five `data-pagefind-ignore` blocks only drop
  code and output from the index, and the lone letters are char
  literals and board output that cannot change. Checks: presets
  gcc-debug, clang-debug, asan-ubsan 4/4, tsan builds (no tests); old
  code shown to accept the empty field in a scratch build; seven inline
  sketches syntax-only with g++ 11.4 and clang++ 14, no warnings; `npm
  run validate` exit 0 (151 content pages, 88 unit tests, 0 broken
  links, 227 diagrams, search pass, C++ 340/340).

### P8-B15 — CS-15 Connect Four (complete, 2026-11-28)

- Page `src/content/docs/case-studies/connect-four.mdx` (CS-15,
  beginner, `contentStatus: review`, `reviewStatus: not-reviewed`,
  `cppStatus: validated`, until the review), laid out as the five
  CS-00 framework steps: FR-1 – FR-8, NFR-1 – NFR-3, UC-1 – UC-7 (AC
  names match the tests), INV-1 – INV-5; an entity sketch, class
  outlines for the step 1 values, the step 1 classes and the step 2
  changes, and Status state diagrams for step 1 and step 2 (undo), each
  with a text equivalent; walkthroughs (a column as a stack, `play` in
  four steps, the win completed in the middle of a line at (5, 0) per
  direction, undo after the step 2 demo win, `centre_first` distances
  for 7 and 6 columns, the computer's demo choices and the double
  threat, interview questions); a verification trace of the step 1
  demo, values printed by a scratch trace program; five flawed and
  corrected pairs (bool flags plus a winner, drop before validating,
  whole-board scan, draw before win, undo that only lifts the disc),
  compiled with g++ 11.4 and clang++ 14 against the step 1 or step 2
  headers and run to confirm each failure quoted. The `Rules{7, 6}`
  compiler errors are quoted from real g++ and clang++ runs;
  `Rules{}` refused at run time. The computer's "opens the cell above"
  trap (game `32302211`) found by a scratch search and run. Exercise
  (avoid opening the cell above), answer checked in a scratch copy of
  step 2: 58 tests pass under GCC, Clang, and GCC ASan + UBSan, demo
  output unchanged; the page's short form of the test was not compiled
  on its own.
- Example `examples/case-studies/connect-four`: markers only. New:
  `demo` (both `main.cpp`), `lift` (step 2 `board.cpp`), `play-all`,
  `refusal-tests`, `middle-test` (step 1 tests), `rules-tests`,
  `undo-tests`, `computer-tests` (step 2 tests). Mutation 19/19 as
  reported with the example; rerun in the review, 19/19 and 9/9.
- Sidebar: automatic from frontmatter, as for the ATM page.
- Checks: prettier + `check-content` pass (152 pages); presets
  `gcc-debug`, `clang-debug`, `asan-ubsan` 4/4 tests pass, `tsan`
  builds and runs no cs_c4 tests (run after the markers); `npm run
  validate` exit 0 (152 content pages, 88 unit tests, 151 pages
  link-checked with 0 broken links, 230 diagrams parsed, search checks
  pass, C++ 344/344).
- Independent Opus review (2026-11-28): validation order, drop, the
  four-direction both-ways line count, win before draw, Rules limits,
  undo (turn and status restored), would_win on a copy, centre_first
  and the computer rule, ownership, both demos, every trace and table
  check out. Rerun for the page: the step 1 trace and per-move line
  lengths, the five flawed sketches (g++ 11.4 and clang++ 14, each
  failure quoted), the `Rules{7, 6}` errors, `Rules{}` (no warning,
  then refused at run time), the `32302211` trap, the exercise answer
  (58 tests under GCC, Clang, GCC ASan + UBSan; demo unchanged), and the
  mutation check (19/19 step 1, 9/9 step 2, now rerun, replacing the
  "not rerun" claim). Applied: the "24 cells" bound was wrong (each walk
  reads up to 3 discs and one stopping cell: 32); the reason for
  `connect` at most the shorter side was stated as a necessity, now an
  explicit choice (a longer line fits across); the 4 to 10 reason now
  says the column-number argument covers columns only; the middle-of-
  a-line example and AC-3.1 – 3.4 wording clarified; a double-threat
  sentence that gave away the exercise's last answer removed; comment
  fixes (step 2 Board limits, constructor, `stack` says vector, Game
  constructor, computer limits, two test comments). Comment-only C++
  changes; presets gcc-debug, clang-debug, asan-ubsan pass, tsan builds;
  `npm run validate` exit 0.

### P8-B16 — CS-16 parcel locker (complete, 2026-11-28)

- Page `src/content/docs/case-studies/parcel-locker.mdx` (CS-16,
  intermediate, prerequisites CS-00, MOD-11, ADV-04,
  `contentStatus: review`, `reviewStatus: not-reviewed`,
  `cppStatus: validated`, until the review), laid out as the five
  CS-00 framework steps: FR-1 – FR-6, NFR-1 – NFR-4, UC-1 – UC-8 (AC
  names match the tests), INV-1 – INV-5; an entity sketch, class
  outlines (step 1 values, the bank and access classes, step 2
  additions), state diagrams for the compartment and the parcel, and a
  sequence diagram of a step 2 deposit with three listeners, each with a
  text equivalent; walkthroughs (the concept role checks, `deposit` in
  test ac_2_2 with a trace table and the strong guarantee, `pick_up` on
  the step 1 demo's four codes, `find_free` upgrades in the step 2 demo,
  `notify` and listener lifetimes, interview questions); the expiry
  boundary table (ac_3_4, ac_3_5); a verification trace of the step 1
  demo from its expected output; six flawed and corrected pairs (first
  free that fits, counting codes, `>` at the boundary, occupy before
  drawing the code, notify before the change, dangling or cyclic
  listeners). The first four compiled with g++ 11.4 and clang++ 14
  against the step 1 headers and were run to confirm each failure
  quoted; the two listener fragments were not compiled. Observer versus
  one `std::function` verdict and the re-entrancy limitation stated
  (from reading the code, untested). Exercise (keep the last large
  compartment for a large parcel), answer checked in a scratch copy of
  step 2: the new test passes and exactly ac_1_5, ac_7_3, ac_7_4 fail
  as the answer says, under GCC, Clang, and GCC ASan + UBSan.
- Example `examples/case-studies/parcel-locker`: new markers
  `role-checks` and `role-test` (step 1 tests), with three comment lines
  explaining the concept inside `role-checks`; the ac_2_3 comment in
  both steps' tests corrected (the next deposit's first draw is the new
  code, not "one more used code"). Comment-only. Mutation 22/22 as
  reported with the example (not rerun).
- Sidebar: automatic from frontmatter, as for the ATM page.
- Checks: prettier + `check-content` pass (153 pages); presets
  `gcc-debug`, `clang-debug`, `asan-ubsan` 4/4 cs_locker tests pass
  (step 1 25 tests, step 2 38 tests), `tsan` builds and runs none
  (run after the markers); `npm run validate` exit 0 (153 content
  pages, 88 unit tests, 152 pages link-checked with 0 broken links, 234
  diagrams parsed, search checks pass, ctest 348/348).
- Independent Opus review (2026-11-28): state tables, smallest fit and
  tie-break, code drawing and never-reuse, the `>=` boundary, pickup
  refusals and `customer_message`, roles and concept checks, deposit's
  strong guarantee, the upgrade rule and receipt, Observer (raw-pointer
  lifetime, order, notify after the change, noexcept catch and count),
  every trace and table check out. Rerun for the page: the four flawed
  sketches (g++ 11.4 and clang++ 14, each failure as quoted) and the
  exercise answer (new test passes, exactly ac_1_5, ac_7_3, ac_7_4 fail
  under GCC, Clang, GCC ASan + UBSan). Applied: the `push_back` strong
  guarantee was said to need a non-throwing move (it holds for a
  copyable `Parcel` anyway; the `static_assert` keeps it if `Parcel`
  becomes move-only), comment and walkthrough fixed in both steps; new
  test ac_8_9 (AC-8.9) pins re-entrancy (list still locked after a
  nested round, which a true/false flag fails under ASan; later
  listeners hear the inner event first), replacing the "untested"
  claim; entity diagram text said seven boxes (eight); occupy-first
  sketch now says `expire_overdue` would throw on the missing record;
  "What moved" lists add/remove listener and the refusal text; comment
  fixes (Clock protected copy and slicing, roles comment: anyone with
  the bank can make a CourierAccess, upgrade cost comment). Step 2 now
  39 tests; demos unchanged. Presets gcc-debug, clang-debug, asan-ubsan
  4/4 pass, tsan builds; `npm run validate` exit 0 (ctest 348/348).

### P8-B17 — CS-17 in-memory file system (complete, 2026-11-28)

- Page `src/content/docs/case-studies/file-system.mdx` (CS-17,
  intermediate, prerequisites CS-00, PAT-08,
  `contentStatus: review`, `reviewStatus: not-reviewed`,
  `cppStatus: validated`, until the review), laid out as the five
  CS-00 framework steps: FR-1 – FR-7 (FR-8 – FR-10 in step 5),
  NFR-1 – NFR-5, UC-1 – UC-11 (AC names match the tests), INV-1 – INV-7;
  an entity sketch and a path-trace flowchart, each with a text
  equivalent; class outlines for step 1 and the step 2 additions;
  variant versus Composite table; walkthroughs (`Result` and
  `value() &&`, `walk` on a path with `.` and `..` with a trace table
  from the expected output, `mkdir -p` building the chain off the tree,
  the three `mv` demo commands, the two step 2 quota moves and the
  shared directory, `consistent()` passes, `matches("aab", "*ab")`,
  search order in test ac_10_1, interview answers); Visitor verdict
  (a plain loop with an explicit stack); six flawed and corrected pairs
  (`shared_ptr` cycle, normalising `..` by cutting text, remove before
  insert in `mv`, missing parent update, size by walking, quota checked
  in one directory only). The flawed sketches were not compiled. Values
  in the walkthroughs come from reading the code and the expected
  output files. Exercise (mv that replaces a file when asked), answer
  worked out from reading step 2; not compiled or run.
- Example `examples/case-studies/file-system`: no new markers; the
  page uses existing regions. Mutation 24/25 as reported with the
  example (not rerun).
- Sidebar: automatic from frontmatter, as for the ATM page.
- Checks: prettier + `check-content` pass (154 pages); presets
  `gcc-debug`, `clang-debug`, `asan-ubsan` 4/4 cs_fs tests pass
  (step 1 34 tests, step 2 53 tests), `tsan` builds and runs none;
  `npm run validate` exit 0 (154 content pages, 88 unit tests, 153
  pages link-checked with 0 broken links, 236 diagrams parsed, search
  checks pass, ctest 352/352).
- Independent Opus review (2026-11-28): variant node and unique_ptr
  tree, parent pointers on mv, split_path and walk (`.`, `..`, `//`,
  root), target(), `value() &&`, validate-before-change in every
  command, the mkdir -p chain, mv by extract and node-handle insert
  (into-itself climb, never replaces), rm rules, cached sizes on every
  change, check_room and the shared-directory rule, consistent(),
  search order, every trace and number on the page check out. Fixed:
  `matches` tested a literal match before `*`, so `matches("*b", "*")`
  and `matches("a*b", "a*")` were false (code fix, three checks added to
  ac_11_1); comments (walk's lambda capture, target's "without
  allocating", step 1 consistent visits nodes not only directories,
  `star_took`); page (mv "no allocation at all" narrowed to the commit,
  path_of also runs on refusals, the missing-parent sketch's wrong path
  is `/docs/`, AC-11.1 and the matcher walkthrough mention `*` first).
  Rerun for the page: the six flawed sketches syntax-only (g++ 11.4,
  clang++ 14, no errors or warnings); the exercise answer in a scratch
  copy of step 2 (Replace flag plus a new test, 54/54 pass under g++ and
  clang++ with ASan + UBSan). Frontmatter complete/reviewed. Test counts
  unchanged (34, 53); demos unchanged. Presets gcc-debug, clang-debug,
  asan-ubsan 4/4 pass, tsan builds; `npm run validate` exit 0 (ctest
  352/352).

### P8-B18 — CS-18 inventory management (complete, 2026-12-01)

- Page `src/content/docs/case-studies/inventory.mdx` (CS-18,
  intermediate, prerequisites CS-00, ADV-05,
  `contentStatus: review`, `reviewStatus: not-reviewed`,
  `cppStatus: validated`, until the review), laid out as the five
  CS-00 framework steps: FR-1 – FR-7, NFR-1 – NFR-5, UC-1 – UC-6
  (UC-7 – UC-9 in step 5; AC names match the tests), INV-1 – INV-5;
  an entity sketch and a reservation state diagram, each with a text
  equivalent; two class outlines and the two justification tables;
  `classify` table; walkthroughs (`value() &&` and the dangling
  reference, orders B and C, commit/release trace, the last-lamp race,
  AC-7.12 flag trace, the Leeds to York transfer, interview answers),
  values from the expected output files and from reading the code;
  seven flawed and corrected pairs (one count, line by line, check then
  reserve in two lock scopes, alert on every change, handler under the
  lock, newest batch first, transfer as remove then add) plus a
  `std::scoped_lock` sketch and the dangling-accessor sketch. All 16
  inline sketches compile in one file with g++ 11.4 and clang++ 14
  (`-std=c++20 -Wall -Wextra -fsyntax-only`, no warnings); the
  dangling sketch was also run under ASan (heap-use-after-free; neither
  compiler warned). Exercise (reservations that time out,
  `release_stale`), answer compiled and run in a scratch copy of step 2
  with g++ and ASan + UBSan (one ad hoc test, results as stated on the
  page; not added to the example).
- Example `examples/case-studies/inventory`: added the `deliver`
  snippet markers to step 1 `inventory.cpp` (marker lines only).
  Mutation 15/15 and the strengthened test as reported by the code
  agent (not rerun).
- Sidebar: automatic from frontmatter.
- Checks: prettier + `check-content` pass (155 pages); presets
  `gcc-debug`, `clang-debug`, `asan-ubsan` 4/4 cs_inv tests pass
  (step 1 28 tests, step 2 52 tests), `tsan` builds and passes 2/2;
  `npm run validate` exit 0 (155 content pages, 88 unit tests, 154
  pages link-checked with 0 broken links, 238 diagrams parsed, search
  checks pass, ctest 356/356).
- Independent Opus review (2026-12-01): ids and `value() &&`, on hand
  and reserved, all-or-nothing reserve with merged lines, `classify`
  and idempotent repeats, one mutex, check/prepare/apply with no throw
  in apply (incl. the implicit move of `return moves`), alerts
  collected under the lock and delivered after it once per crossing,
  FEFO with id tie-break, expiry rules, commit refused whole, the low
  flag and `rearm`, whole and part batch transfers and rejoining,
  pointer validity, thread tests, every trace and number on the page
  check out; no code defect found. Fixed: comments (step 2 `finish`
  release does not raise available for an expired batch,
  `review_expiry` "no other operation would notice", `invariants_hold`
  also checks one date per batch id, note on `return moves` not
  allocating, ac_8_7 says why the south drop alerts); page ("whole
  body" locking claim narrowed, ownership names both `StockLevel*`
  users, NFR-4 mentions `std::bad_alloc`, unbacked build-history
  paragraph turned into advice, "each test repeats 50 times" and "no
  refusals while stock remained" corrected, TSan claim qualified,
  AC-8.3 example numbers, exercise "older than" matches `>=`).
  Rerun for the page: 16 sketches in one file syntax-only (g++ 11.4,
  clang++ 14, no warnings); the dangling sketch under ASan with both
  compilers (heap-use-after-free at the print, no warning); the
  exercise answer in a scratch copy of step 2 (g++ and clang++,
  ASan + UBSan, results as stated). Frontmatter complete/reviewed.
  Test counts unchanged (28, 52); demos unchanged. Presets gcc-debug,
  clang-debug, asan-ubsan 4/4 pass, tsan 2/2 (10 repeats); `npm run
  validate` exit 0 (ctest 356/356).

## Phase 8 validation (2026-12-01, all actually run)

- All 19 case-study pages (CS-00 – CS-13, CS-15 – CS-18) complete and
  independently reviewed (D-013); CS-14 belongs to P9-B7 by the curriculum.
- `npm run validate`: exit 0 (155 content pages, 0 broken links, 238
  diagrams, search checks pass, ctest 356/356 on gcc-debug and clang-debug).
- `ctest --preset asan-ubsan`: 356/356 passed.
- `ctest --preset tsan` (concurrency-labelled tests): 16/16 passed.

### P9-B1 — PRC-01, PRC-02, quiz component (complete, 2026-12-01)

- Component `src/components/Quiz.astro` (custom element `lld-quiz`),
  driven by typed data. Each question is a `<section>` with a
  `<fieldset>`/`<legend>` of native radio buttons (choose one) or
  checkboxes (choose all that apply), a "Check answer" button, and an
  `aria-live="polite"` status region. Feedback is in words with an icon
  ("✓ Correct." / "✗ Not quite." plus what was missed); a coloured left
  border is only supplementary. After checking, every option shows a
  verdict ("Right" / "Not right", or "Can be defended" / "Hard to
  defend" for judgement questions, "(your choice)") and its own
  explanation, plus the question's note and a link to the lesson
  section. Judgement questions say when more than one answer can be
  defended. A results summary counts checked and matching answers,
  lists the lesson sections behind missed questions, and says it is not
  a certification. Without JavaScript the check, save, and summary
  parts stay hidden and each question offers a `<details>` "Show the
  explained answers" fallback (`data-pagefind-ignore`). Restored
  answers are shown in a plain paragraph, not the live region, so page
  load announces nothing. Data is validated at build (the component
  throws on invalid data).
- Logic `src/lib/quiz.ts`: types, `validateQuiz` (option explanations,
  exactly one correct option for one-answer fact questions, at least
  one defensible option and a required note when several are
  defensible, choose-many questions fact-only with right and wrong
  options, IDs, route shape, balanced backticks), `scoreQuestion`,
  `summarize`, `optionVerdict`, `inlineMarkup`.
- Storage `src/scripts/quiz-storage.ts`: key `lld:quiz-state:v1`
  (D-007), separate from `lld:reader-state:v1`; per-quiz reset and
  `resetAllQuizzes`, tolerant of blocked, full, or corrupted storage.
  `ProgressDashboard.astro` global reset now also removes quiz answers
  (button and messages say so); `my-progress.mdx` notice updated.
- Data `src/data/quizzes/cpp-and-modeling.ts`: 22 questions (20 fact,
  2 judgement; 3 choose-many), one per lesson for CPP-01, 03 – 14, 16
  and MOD-01 – 06, 10, 12 (not covered: CPP-02, CPP-15, MOD-07 – 09,
  MOD-11). Each question and explanation was written against the
  linked section, read for this batch (Summary sections of all 28
  pages plus the linked sections).
- Pages `src/content/docs/practice/index.mdx` (PRC-01: kinds of
  practice, fact and judgement questions, persistence and reset, no-JS
  behaviour; links only to the quiz and My progress; planned practice
  PRC-03 – PRC-11 as plain text) and
  `src/content/docs/practice/quiz-cpp-and-modeling.mdx` (PRC-02), both
  `contentStatus: review`, `reviewStatus: not-reviewed`,
  `cppStatus: n/a`. Sidebar automatic from frontmatter (Practice
  section). `docs/curriculum.md` status lines left as written, as for
  every other entry (status is tracked in frontmatter).
- Tests `tests/quiz.test.ts` (17): data passes validation; every
  lesson route is an existing page with the stated page ID and
  `contentStatus: complete`, linked to a section anchor; no lone
  one-letter words that break the search check; validation rejections;
  scoring of one-answer, defensible, and choose-many questions;
  summary; markup escaping; storage round trip, resets, corrupt data,
  throwing storage.
- Checks: prettier; `npm run validate` exit 0 (0 type errors, 157
  content pages, 105 unit tests, 156 pages link-checked with 0 broken
  links including all quiz anchors, 238 diagrams, search checks pass,
  ctest 356/356). Built `dist/practice/quiz-cpp-and-modeling/index.html`
  has 22 fieldsets, 22 legends, 60 radio and 13 checkbox inputs, and
  the `aria-live="polite"` feedback regions.
- Limitations: the client script was type-checked and built but not run
  in a browser here (no browser available); keyboard use relies on
  native inputs and buttons and was not tested with a screen reader.
  (Superseded: headless Chromium checks were run in P10-B1a and P10-F1;
  see "Phase 10 batches".)
  After the review both pages are `contentStatus: complete`,
  `reviewStatus: reviewed`.
- Independent Opus review: (1) must-fix, client script: each quiz element
  saved its whole in-memory state, so with two quizzes on one page a save
  could overwrite the other quiz or bring back answers it had reset; saves
  now start from current storage plus this quiz in memory
  (`withQuizAnswers`). (2) Saved answers are reconciled on load
  (`reconcileAnswers`: unknown options and removed questions dropped,
  verdict rescored), so a changed answer key cannot leave a stale summary.
  (3) Checking with nothing chosen keeps the saved answer shown, matching
  the summary. (4) Q05 explanation adds the uncaught-exception case from
  the RAII lesson; Q22 notes the extra move for a named string. (5) Hub:
  reset also removes bookmarks; storage-clearing wording made accurate.
  Two unit tests added (107 total). All 22 questions checked against
  the linked sections; no wrong answer key found. `npm run validate`
  exit 0 (107 tests, 157 content pages, 0 broken links, 238 diagrams,
  search checks, ctest 356/356). The script was still not run in a
  browser. (Superseded: headless Chromium checks were run in P10-B1a and
  P10-F1; see "Phase 10 batches".)

### P9-B2 — PRC-03, PRC-04 (complete, 2026-12-01)

- Data `src/data/quizzes/requirements-principles-patterns.ts` (PRC-03):
  25 questions (19 fact, 6 judgement; 6 choose-many). Four judgement
  questions accept two defensible answers with a note on what decides
  (REQ-07 lock or single owning thread, PRN-04 clock interface or passed-in
  time, PAT-27 Template Method or Strategy, PAT-26 caching proxy or
  decorator); three have no pattern as the answer (PAT-30 return value,
  PAT-30 struct with defaults, PAT-24 no factory). Covers REQ-02, 04 – 11;
  PRN-04, 05, 06, 08 – 12; PAT-05, 19, 24, 26, 27, 30. Not covered: REQ-01,
  REQ-03; PRN-01 – 03, 07, 13, 14; PAT-00 – 04, 06 – 18, 20 – 23, 25, 28,
  29, 31 – 34.
- Data `src/data/quizzes/architecture-advanced-testing.ts` (PRC-04):
  21 questions (19 fact, 2 judgement; 7 choose-many). Covers ARC-04, 11 –
  15; ADV-01, 02 (3), 05 (2), 06 (2), 07 (2), 09; TST-01 – 04. Not covered:
  ARC-01 – 03, 05 – 10; ADV-03, 04, 08, 10 – 16; TST-05 – 07.
- Every question was written against the linked section, read for this
  batch; all 46 route anchors checked against the built HTML.
- Pages `src/content/docs/practice/quiz-requirements-principles-patterns.mdx`
  and `quiz-architecture-advanced-testing.mdx`, reusing `Quiz.astro`
  unchanged; `contentStatus: review`, `reviewStatus: not-reviewed`.
  Hub (PRC-01) lists both under "Ready now" as in review and drops them
  from planned practice.
- Tests `tests/quiz.test.ts`: both quizzes added to the validation, link,
  and search-word checks; per-quiz coverage tests (all three sections, at
  least three multi-defensible questions in PRC-03); unique quiz IDs.
- Checks: prettier; `npm run validate` exit 0 (0 type errors, 159
  content pages, 116 unit tests, 158 pages link-checked with 0 broken
  links, 238 diagrams, search checks pass, ctest 356/356). Built pages
  have 25 and 21 fieldsets.
- Limitations: not run in a browser.
  (Superseded: headless Chromium checks were run in P10-B1a and P10-F1;
  see "Phase 10 batches".)
- Independent Opus review: all 46 questions checked against the linked
  sections; no wrong answer key found. Fixed explanations: PRC-04 q16
  option b wrongly said declaring the workers first starts them before
  the data exists (they start in the constructor body; the real problem
  is destruction order); PRC-03 q17 option a said "five interfaces" for
  a prompt with three; PRC-03 q05 option b now says the lesson states the
  slow-call problem for the lock and why it also applies to one worker;
  PRC-03 q15 note aligned with the lesson ("a few calls" versus many);
  PRC-03 q18 option c and PRC-04 q20 option c tightened. 158 link-checked
  pages versus 159 content pages is expected: the two dev fixtures are
  excluded from the build, and 404.html is checked. Hub no longer says
  in review; both pages `contentStatus: complete`, `reviewStatus:
  reviewed`. `npm run validate` exit 0 (116 tests, 159 content pages,
  158 pages 0 broken links, 238 diagrams, search checks, ctest 356/356).

### P9-B3 — PRC-09 coffee-kiosk walkthrough (complete, 2026-12-01)

- Example `examples/practice/walkthroughs/coffee-kiosk/` (new
  `examples/practice/CMakeLists.txt`, wired from `examples/CMakeLists.txt`;
  `example.json` kind runnable, four ctest names `prc_kiosk_step{1,2}_tests`
  and `prc_kiosk_step{1,2}_demo.output`).
- step-1: no pattern. Menu (per-size prices, allowed options, shared
  option prices; throws on set-up mistakes), `price_line` as the one check
  and pricing point (unknown item, size not offered, option not allowed,
  quantity 1 – 10; first mistake reported), `Order::add` (at most 20
  drinks; refusal leaves the order unchanged), integer cents, and an
  in-memory `OrderQueue` (orders by value, numbers from 1, one status step
  forward only, refusals as values). 18 tests.
- step-2 (change): time-boxed promotions with an injected `Clock`
  (`ManualClock`); half-open windows, no midnight crossing, no stacking
  (biggest percent, ties to first listed); `percent_off` rounds once per
  line to the nearest cent, half up; `total()` became `subtotal()`; the
  queue fixes each order's `Quote` when placed. Comment in `promotion.hpp`
  says which step-1 decisions made the change cheap and which cost more.
  29 tests (step-1 tests adapted, 11 new).
- Checks: presets gcc-debug, clang-debug, asan-ubsan 4/4 each; tsan builds
  and runs none (single-threaded). `npm run validate` exit 0 (159 content
  pages, 116 unit tests, 158 pages 0 broken links, ctest 360/360).
  Mutation check in a /tmp copy of step 2: 12 mutants (rounding x2, window
  ends x2, tie rule, size filter, per-drink rounding, promotion validation
  x2, status skip, placement-time price, drink limit), 12 killed. One test
  hardened first (a null pointer dereference turned a killed mutant into a
  crash).
- Page `src/content/docs/practice/walkthrough-coffee-kiosk.mdx` (PRC-09;
  contentStatus review, reviewStatus not-reviewed, cppStatus validated):
  eight stages, each a question first and then a native `<details>`
  reveal (problem, clarifying questions with owner answers vs
  assumptions, FR/NFR and AC-1.1 to AC-4.7, consequences, candidates A
  Decorator vs B data menu with trade-offs, chosen design, tests, changed
  requirement with AC-5.x/6.x); class and sequence diagrams with text
  equivalents; both demos' real output via ExampleOutput; three
  flawed/corrected sketch pairs (rounding twice, lines pointing at the
  menu, reading the system time); limitations; exercise (cancel an
  order) with hidden answer. Now contentStatus complete, reviewStatus
  reviewed; the hub no longer says "(in review)".
- Independent Opus review: code correct (validation, limits, cents,
  numbering, one-step states, half-open windows, no stacking, single
  half-up rounding, price fixed at placement, injected clock); all page
  numbers and traces recomputed and match. Fixed: demo `describe`
  comments (id, not name); pointer-validity comments in `menu.hpp`,
  `order_queue.hpp`, `promotion.hpp` (also "not assigned a new value");
  AC-6.9 test now checks `empty_order` and that no number is used; page
  intro no longer gives away the stage 5 conclusion; flawed
  `PointingLine` text no longer says the owner ruled out repricing (it
  was an accepted assumption) or implies the menu can be edited; test
  doubles link moved to the clock paragraph; limitations add why a lock
  is not enough and that the queue only grows. Re-checked: presets
  gcc-debug, clang-debug, asan-ubsan 4/4 each; common-mistake sketches
  syntax-checked with g++ and clang++; `npm run validate` exit 0 (ctest
  360/360). Mutation-check claim not re-run.
- Sketch checks: the six common-mistake sketches compile (-fsyntax-only)
  against step-2 headers with g++ and clang++; the "rounding twice"
  numbers (2.01 vs 2.00, 5.99 vs 6.00) come from a /tmp run. Decorator
  sketch compiled and run standalone. Exercise answer implemented in a
  /tmp copy of step 2: check program passes under g++ and clang++ with
  ASan+UBSan, the 29 step-2 tests still pass, demo output unchanged.
- Page checks: prettier, then `npm run validate` exit 0 (160 content
  pages, 116 unit tests, 159 pages 0 broken links, 240 diagrams parsed,
  search checks passed after wrapping the step-2 promotion-tests snippet,
  which uses a variable `q`, in `data-pagefind-ignore`; ctest 360/360).
- Pending: independent review of the page and code comments.

### P9-B4 — PRC-10 rate-limiter walkthrough, PRC-05 requirement discovery (complete, 2026-12-01)

- Example `examples/practice/walkthroughs/rate-limiter/` (wired from
  `examples/practice/CMakeLists.txt`; `example.json` kind runnable, four
  ctest names `prc_rate_step{1,2}_tests` and `prc_rate_step{1,2}_demo.output`;
  built with -Wconversion -Wshadow; tests labelled unit and concurrency).
  PRC-05 has no example code; its page is pending.
- step-1: token bucket per client key, one `Limit` (capacity,
  tokens_per_second, 1 – 1000000). `try_acquire` returns a `Decision`
  (allowed / no_tokens / too_many_clients, remaining, retry_after rounded
  up to whole ms). Injected `Clock` (`SteadyClock`, `ManualClock`), integer
  ms. Lazy, exact refill: part tokens kept as credit (1/1000 token units),
  never rounded; a full bucket drops its credit, so it equals a fresh one;
  an earlier time earns nothing. Bounded table: at the bound, full buckets
  are dropped (lossless); otherwise the new client is refused with the
  time until a bucket is full (no second burst for a dropped client). One
  mutex over the map, clock read under it. 17 tests.
- step-2 (change): fixed `TierTable` plus default tier; `set_tier` at run
  time settles the bucket at the old rate, then keeps what was used
  (tokens = new capacity - used), so no backward pay-out, a burst never
  exceeds the largest capacity held, toggling forgives nothing, and a
  downgrade can leave tokens owed (below zero). Assignments live outside
  the buckets and are never dropped. Comment in `limiter.hpp` lists which
  step-1 decisions made this cheap (lazy refill, full = fresh) or costly
  (one shared Limit read by four members). 27 tests (step-1 tests on a
  one-tier limiter, 10 new).
- Checks: presets gcc-debug, clang-debug, asan-ubsan 4/4 each; tsan 2/2
  with `--repeat until-fail:10`. `npm run validate` exit 0 (160 content
  pages, 116 unit tests, 159 pages 0 broken links, ctest 364/364).
  Mutation check in a /tmp copy of step 2: 18 mutants (refill x4,
  retry-after x2, eviction x3, tier change x6, locking x3 under a tsan
  build), 17 killed; the survivor (storing the default tier instead of
  erasing it) only changes memory use, not any observable answer.
- PRC-10 page `src/content/docs/practice/walkthrough-rate-limiter.mdx`
  (contentStatus review, reviewStatus not-reviewed, cppStatus validated):
  eight `<details>` stages as in PRC-09 (problem, questions with
  owner/assumption marks, FR/NFR and AC-1.1 – AC-4.3, consequences,
  fixed window vs sliding log vs token bucket, chosen design, tests and
  TSan limits, tiers change), common mistakes, limitations, an exercise
  (cost per request) with a hidden answer. Three diagrams: entity
  flowchart, class outline, bucket state machine, each with a text
  equivalent. Linked from the practice hub as "(in review)"; the planned
  list entry removed.
- Page sketches: two flawed and two corrected sketches compile
  (g++ and clang++ -fsyntax-only against the step 1 headers); both pairs
  were also run in /tmp: rounding per refill gave 0 tokens over 10 s at
  1/s (exact: 5) and 20 instead of 30 at 10/s; the split-lock limiter
  over-admitted in 590 – 999 of 1000 rounds over six runs with no TSan
  report, the one-lock version never above 10. Exercise answer checked
  in a scratch copy of step 2 (check program, GCC and Clang ASan/UBSan;
  27 step 2 tests pass under TSan and ASan/UBSan).
- Page checks: `npm run validate` exit 0 (161 content pages, 116 unit
  tests, 160 pages 0 broken links, 243 diagrams parsed, search checks
  passed, ctest 364/364).
- PRC-05 page `src/content/docs/practice/requirement-discovery.mdx`
  (contentStatus review, reviewStatus not-reviewed, cppStatus n/a, no
  C++): intro, four vague requests (meeting-room booking, home thermostat
  schedule, course grade calculator, contact import from a spreadsheet),
  each an `Exercise` with a hidden answer: unclear words, questions by the
  REQ-02 categories with design impact, an assumption table (REQ-05),
  Given/When/Then criteria with concrete values (REQ-06), one measurable
  NFR, one failure case, an "other good answers" note with the test for
  judging one's own answer; links to REQ-02/04/05/06/07/08/11 sections;
  self-check list; summary. Grade arithmetic checked by hand. Linked from
  the practice hub as "(in review)"; the planned list entry removed.
- PRC-05 checks: `npm run validate` exit 0 (162 content pages, 116 unit
  tests, 161 pages 0 broken links including anchors, 243 diagrams parsed,
  search checks passed, ctest 364/364).
- Independent Opus review: code correct (refill, credit, full-bucket rule,
  rounding, bound, one mutex, tiers, owed tokens) and threaded tests exact;
  split-lock (624, 687, 999 of 1000 rounds; TSan silent) and rounding
  numbers rerun and confirmed. Fixed: Decision comment (both steps) and
  page say the soonest bucket, not the first; LRU sentence overclaimed;
  "the one rule" for tiers softened (keep-left-capped is also safe);
  rounding sketch names its uncapped capacity; PRC-05 booking AC-5 now
  cites a new assumption A6, contact AC-6 cites A2 and A3. Both pages
  complete/reviewed; "(in review)" removed from the hub. Checks: npm run
  validate exit 0 (ctest 364/364). The four-preset script
  (/tmp/soc/presets.sh) was blocked by the permission system and not run;
  the C++ change is comment-only.

### P9-B5 — PRC-06 design smells, PRC-07 pattern or not (complete, 2026-12-01)

- Examples under `examples/practice/smells/` (wired from
  `examples/practice/CMakeLists.txt`): `flawed/` (kind flawed, eight
  headers plus `check.cpp`, target `prc_smell_flawed_check`, never run),
  `fixed/` (kind tested, seven reworked headers, `prc_smell_fixed_tests`,
  7 test cases), `clinic-split/` (kind compile-only, declarations-only
  sketch, target `prc_smell_clinic_split_check`). File names are neutral
  so the code titles do not give the answer away.
- Smells: primitive obsession (library late fee), feature envy (report
  card), shotgun surgery (password length in four files), flag arguments
  (sales export), message chain (driver, vehicle, insurance), temporal
  coupling (CSV writer), god class (clinic front desk), speculative
  generality (temperature formatter).
- PRC-06 page `src/content/docs/practice/design-smells.mdx` (contentStatus
  review, reviewStatus not-reviewed, cppStatus validated): how to use it,
  eight `Exercise` blocks (flawed code embedded with its flawed label;
  hidden answer with main smell, concrete harm, refactoring with fixed
  code, other fair answers, when acceptable), self-check, summary; links
  to TST-07 smell anchors and ADV-03, PRN-05, PRN-06, PRN-13, MOD-11,
  CPP-06, TST-05. Linked from the practice hub as "(in review)"; the
  planned list entry removed. Snippet 3's fix also adds the digit rule
  (a behaviour change, said on the page).
- Checks: both compilers -fsyntax-only on the flawed headers; gcc-debug
  and clang-debug builds clean and `prc_smell_fixed_tests` passes;
  `npm run cpp:report` exit 0 (gcc-debug, clang-debug, asan-ubsan 365
  tests each, tsan 18); page claims about the flawed late fee, CSV
  writer, and export checked by a /tmp scratch program (GCC, ASan/UBSan).
  `npm run validate` exit 0 (163 content pages, 116 unit tests, 162
  pages 0 broken links, 243 diagrams, search checks passed, ctest
  365/365). Rendered page shows 8 flawed, 7 verified, 1 compiled labels.
- PRC-07 page `src/content/docs/practice/pattern-or-not.mdx` (contentStatus
  review, reviewStatus not-reviewed, cppStatus n/a, no example project):
  eight `Exercise` situations, mixed in order. No pattern: recipe weight
  units (enum class and a function), file-copy progress (callback lambda),
  floor-plan shapes (std::variant and std::visit). Pattern: badge scanners
  from two vendors (Adapter, with RAII and a fake), garage door controller
  (State, variant form), photo storage layers from configuration
  (Decorator, order and ownership chain). Judgement: pixel-art undo
  (snapshots by default vs Command, criteria table), puzzle tiles (variant
  and factory function by default vs interface and registry). Each answer:
  recommendation and forces, alternative and when better, flip signal,
  cost; links to PAT-30 and PAT-34 anchors and to the Strategy, Adapter,
  Observer, State, Memento, Factory Method, Visitor, and Decorator
  sections. Self-check list, summary; states it certifies nothing. Linked
  from the practice hub as "(in review)"; planned list entry removed.
- PRC-07 checks: the eight illustrative sketches pass `-std=c++20 -Wall
  -Wextra -Wpedantic -fsyntax-only` with g++ (GCC 11) and clang++
  (Clang 14) in /tmp/prc07 with assumed declarations added (the
  `overloaded` helper needed an explicit deduction guide for Clang 14);
  not run. `npm run validate` exit 0 (164 content pages, 116 unit tests,
  163 pages 0 broken links, 243 diagrams, search checks passed, ctest
  365/365). Rendered page shows 8 exercises and 8 illustrative labels.
- Independent Opus review: PRC-06 "Key concepts" list reordered
  alphabetically (it listed the eight smells in snippet order, giving the
  answers away); snippet 8 "four types" corrected to five; compile-time
  checks added to `prc_smell_fixed_tests` for the snippet 1 claims (the
  swapped call and `Pence{0.25}` do not compile); flawed outputs rerun
  and match. PRC-07: recipe answer cited question 4 of the six questions
  (life cycles) and now cites question 5 only; tiles answer notes that a
  catch-all `auto` overload defeats the missing-case compile error;
  `make_store` passed a retry count as an attempt count (now
  `config.retries + 1`); sketches recompiled with g++ 11 and clang++ 14,
  and the `overloaded` deduction-guide comment confirmed (Clang 14 fails
  without it). cppStatus n/a kept, matching the curriculum. Presets
  gcc-debug, clang-debug, asan-ubsan pass `prc_smell`; `npm run validate`
  exit 0 (164 content pages, 116 unit tests, 0 broken links, 243
  diagrams, ctest 365/365). Both pages complete and reviewed; hub links
  no longer say "(in review)".

### P9-B6 — PRC-08 refactoring, PRC-11 design readiness (complete, 2026-12-01)

- Examples under `examples/practice/refactoring/` (wired from
  `examples/practice/CMakeLists.txt`), four tasks, each with `start/`
  (kind flawed: correct behaviour, bad structure) and `solution/` (kind
  tested). Each task's characterization tests are one file,
  `start/tests/characterization.cpp`, built against the start header and
  again, unchanged, against the solution header (the solution CMake points
  at `../start/tests`). Tasks: `receipt` (extract function, then numbers
  vs text; 8 cases + 4 rule tests), `sensor-file` (seam: `std::istream`
  parameter, old path functions kept as wrappers; 6 + 3), `playlist`
  (raw owning pointers to `std::vector<std::unique_ptr<Track>>`, strong
  guarantee for `add`, copy deleted by hand because the vector member
  makes `is_copy_constructible_v` true; 5 + 2), `alerts` (type code to
  `std::variant` of per-kind structs with a concept, shared sms rule kept
  in `channel`; 5 + 2). CTest names `prc_refactor_<task>_start_tests`,
  `_solution_tests`, and one extra per task (12 tests, 35 cases).
- PRC-08 page `src/content/docs/practice/refactoring.mdx` (contentStatus
  review, reviewStatus not-reviewed, cppStatus validated): how to get the
  code (download link, folder, ctest -R), the loop, what may change, a
  note on the start code's Flawed label; per task goal, embedded start
  code (flawed label from example.json, so no separate CodeLabel),
  characterization tests in a details block (shown with the solution's
  label), constraints, hidden hints, hidden reference solution with
  numbered steps and what protected each, other valid solutions, and when
  not worth doing. Links to TST-05, PRN-14, TST-02, ADV-02, CPP-13,
  CPP-06, CPP-07, ADV-03, PRC-06. Hub: added under "Ready now" with
  "(in review)"; planned entry removed.
- Checks: `presets.sh prc_refactor` gcc-debug, clang-debug, asan-ubsan
  12/12 (tsan runs none); `npm run cpp:report` exit 0 (377 tests per
  non-tsan preset, tsan 18); `npm run validate` exit 0 (165 content
  pages, 116 unit tests, 164 pages 0 broken links, 243 diagrams, search
  checks passed, ctest 377/377). Rendered page: 4 flawed, 14 verified
  labels. Scratch runs (/tmp, removed): copying the start Playlist under
  ASan reports heap-use-after-free, and does not compile against the
  solution; a `std::vector<Track>` variant of the solution fails the
  pointer-survival test with ASan heap-use-after-free. Intermediate
  refactoring steps described on the page were not each built.
- PRC-11 page `src/content/docs/practice/design-readiness.mdx`
  (contentStatus review, reviewStatus not-reviewed, cppStatus n/a): how
  to mark honestly (lower mark when unsure, before and after the case
  studies), study-aid-not-certification statement, what results do not
  mean, next steps (CS-00, CS-01, PRC-05/06/07/08/09/10, quizzes). New
  `Checklist.astro` (fieldset + 3 native radios per item, hint linked by
  aria-describedby, lesson link, summary listing "Not yet" then
  "Sometimes" lessons, reset button, polite status region; noscript and
  print usable), data `src/data/checklists/design-readiness.ts` (38 items:
  requirements 5, modelling 5, responsibilities 4, ownership 5, errors 4,
  patterns 3, concurrency 4, testing 4, change 4), logic
  `src/lib/checklist.ts`, storage `src/scripts/checklist-storage.ts` (key
  `lld:checklist-state:v1`), tests `tests/checklist.test.ts` (18). My
  progress global reset and wording now include checklist marks; practice
  hub lists it "(in review)", planned list removed.
- Checks (PRC-11): `npm run validate` exit 0 (166 content pages, 134 unit
  tests, 165 pages 0 broken links incl. all 38 lesson anchors, 243
  diagrams, search checks passed, ctest 377/377). Built HTML: 38
  fieldsets/legends, 114 radios all labelled, status live region present.
  Client script not run in a browser (none available).
  (Superseded: headless Chromium checks were run in P10-B1a and P10-F1;
  see "Phase 10 batches".)
- Independent Opus review: fixed the "round down" comment on `pounds` in
  both alerts headers (it rounds toward zero); the task 2 text that said
  six files were written (five are, plus a missing-file test); the task 3
  constraint that called the copy the "one intended change" (moving also
  changes: the start code's move falls back to the copy); the label note
  that called all start code correct (task 3 has two untested bugs).
  Flawed labelling kept (start code is not code to copy) and made
  consistent with the site's rules: ORI-05 "Flawed examples" now names
  the refactoring start code as the exception that lives in `start/` and
  is run. PRC-11: `validateChecklist` now rejects ids that would make the
  same HTML id twice (new test, 19 checklist tests); comment on the
  change handler no longer overclaims; `prerequisites: []` removed to
  match other pages with none; hub storage note now mentions the
  checklist. Riskiest intermediate steps built in /tmp with GCC and
  Clang against the unchanged characterization tests, all passing:
  task 3 after steps 2-3 and after step 4 (with ASan/UBSan), task 4
  after step 2 and step 3. `npm run validate` exit 0 (166 content pages,
  135 unit tests, 165 pages 0 broken links, 243 diagrams, search checks
  passed, ctest gcc-debug and clang-debug 377/377). `presets.sh
  prc_refactor` was blocked by the permission system, so asan-ubsan was
  not re-run after the comment-only C++ edit. The checklist script was
  reviewed by reading only; it was not run in a browser (superseded:
  P10-B1a and P10-F1 ran it in headless Chromium). Both pages
  contentStatus complete, reviewStatus reviewed; "(in review)" removed
  from the hub and from PRC-11's link to PRC-08.

### P9-B7 — CS-14 case-study extension challenges (complete, 2026-12-01)

- Page `src/content/docs/case-studies/extensions.mdx` (route
  `/case-studies/extensions/`; contentStatus complete, reviewStatus
  reviewed, cppStatus n/a; prerequisites the 17 studies). Intro (how
  to use, criteria common to every challenge), then one challenge per
  study in curriculum order, each built on a limitation or out-of-scope
  item the study states (linked): changed request, starting step and
  folder, 4 questions, hints and evaluation criteria in native
  `<details>` blocks (2-3 acceptable designs with trade-offs, common
  mistakes). Self-review checklist, links to PRC-11, the hub, CS-00.
  No C++ code; no solution was written or tested.
- Challenges: CS-01 lost ticket; CS-02 coin tubes and cash box; CS-03
  lost and withdrawn copies; CS-04 levels by name prefix; CS-05 byte
  limit; CS-06 send later; CS-07 several denominations; CS-08 give up on
  waiting orders; CS-09 delete and edit expenses; CS-10 prices by seat
  category; CS-11 forget finished tasks; CS-12 reassign hall calls;
  CS-13 resignation and draw offers; CS-15 save and load; CS-16 limit
  wrong codes; CS-17 current directory; CS-18 stock in transit.
- Linked from CS-00 (replaced the "later page" sentence) and the practice
  hub "Ready now" list "(in review)".
- Checks: `npm run validate` exit 0 (167 content pages, 135 unit tests,
  166 pages 0 broken links, 243 diagrams, search checks passed, ctest
  377/377). Built page has 34 details blocks. Study facts were checked
  against each page and its example headers.
- Independent Opus review: every challenge rechecked against its study
  page and example headers; CS-11 hint and first test corrected (callables
  of finished tasks are already destroyed with the lock released; only
  dependency- or shutdown-cancelled callables stay in records), CS-12
  "waits from assignment" mistake reworded to match the elevator page
  (step 2 random run restarts a handed-back call's wait), CS-10 question 3
  replaced (the quote already answered it), CS-17 question 3 and CS-18
  question 2 and conservation invariant made precise; frontmatter set to
  complete/reviewed and "(in review)" removed from the practice hub. CS-10
  hints (Hold already carries an amount) confirmed correct. `npm run
  validate` exit 0 (167 pages, 135 unit tests, 0 broken links, 243
  diagrams, search checks passed, ctest 377/377).

## Phase 9 validation (2026-12-01, all actually run)

- Pages: practice hub, three quizzes, requirement discovery, design
  smells, pattern or not, refactoring, two walkthroughs, design readiness
  (PRC-01 – PRC-11) and CS-14 extensions: all complete and independently
  reviewed (D-013). CS-08's leftover `contentStatus: review` set to
  complete (it was reviewed 2026-11-27).
- `npm run validate`: exit 0 (167 content pages, 135 unit tests, 0 broken
  links on 166 pages, 243 diagrams, search checks pass, ctest 377/377 on
  gcc-debug and clang-debug).
- `ctest --preset asan-ubsan`: 377/377 passed. `ctest --preset tsan`
  (concurrency-labelled): 18/18 passed. These cover the P9-B4 and P9-B6
  comment-only edits whose per-batch preset run was blocked by the
  permission system.
- Limitations: the quiz and checklist scripts were reviewed by reading and
  unit-tested at the logic level only; no browser was available, and no
  manual keyboard or screen-reader test was done. (Superseded for the
  browser part: P10-B1a and P10-F1 ran headless Chromium keyboard checks,
  25/25 pass; still no screen-reader test.) Mutation results (kiosk
  12/12, rate limiter 17/18) are the code agents' reports, not rerun.
  P9-B6 review added an exception to ORI-05 (reading-examples.mdx): the
  refactoring start code is labelled flawed although its tests run.

## Phase 10 batches

### P10-B1a — technical audit (complete, 2026-12-05)

- Audited areas 5, 7, 8, 9, 10, 11, 12, 14; results and findings in
  docs/quality-audit.md (P10-T-01 – P10-T-13). Audit only; nothing fixed.
- Findings: 0 critical, 1 high (`dompurify` advisory via Mermaid; `npm
  audit fix` available), 2 medium (four release docs missing; deployment
  path vs no git, SETUP clone/workflow steps), 10 low.
- Checks actually run: `npm run validate` exit 0 (ctest 377/377 on gcc
  and clang, 0 broken links on 166 pages); `npm run cpp:sanitize` exit 0
  (asan-ubsan 377/377, tsan 18/18); `SITE_BASE=/lld/` build 0 broken
  links; `npm audit` (network worked) 1 high, 2 low.
- First real browser checks (headless Chromium via `.tools/pw`; earlier
  records saying no browser was available were wrong): 165 routes with 0
  console/page errors, 0 overflow at 375 px, light/dark load, no long
  motion under reduced motion, skip link present; 25/25 keyboard
  interaction checks pass (quizzes, checklist, global reset,
  walkthroughs, search, sidebar, prev/next, 404). Scripts:
  `/tmp/p10/pages.mjs`, `/tmp/p10/interact.mjs` (not persistent; P10-T-09).
- Limitations: Chromium only, no screen reader, no page with two quizzes.

### P10-B1b — content audit (complete, 2026-12-05)

- Audited areas 1, 2, 3, 4, 6, 13; results in docs/quality-audit.md
  "Content audit (P10-B1b)" (P10-C-01 – P10-C-15). Audit only; nothing
  fixed.
- Findings: 0 critical, 0 high, 5 medium (192 of 370 hand-written C++
  blocks have no `CodeLabel`; 30 UML class diagrams outside MOD-08
  contrary to D-014; mutation-check results on 11 pages not
  reproducible from the repository; SUP-00 – SUP-03 still
  draft/not-reviewed; Mediator's prerequisite Observer comes after it),
  10 low.
- Checks actually run: Python scripts in `/tmp/p10c/` (not persistent)
  over all 165 non-dev pages: coverage map (0 missing IDs), word counts,
  section headings, 12-word shingles, terminology, reading order (0
  cycles, 0 missing prerequisites), code blocks and examples (159/159
  referenced), diagram identifiers (243). Sampled 10 diagrams against
  the code (no structural mismatch) and 10 claims (7 confirmed by
  compiling with GCC 11.4/Clang 14, counting or reading code, 1 by the
  cited source, 1 partly, 1 not rerun).
- Limitations: section checks are heading heuristics; diagrams and
  claims were sampled; no full technical read of page prose.

### P10-F1 — dependencies and tooling fixes (complete, 2026-12-05)

- Fixed P10-T-01 (`npm audit fix`, no `--force`: `dompurify` 3.4.18 →
  3.5.1), T-06 (chunk-size limit 700 kB, SETUP §8 on `SITE_URL` and the
  404 message), T-07 (patch bumps: astro 7.4.14, starlight 0.43.2,
  prettier 3.10.2, vitest 5.1.2), T-08 (`@astrojs/markdown-satteri`
  declared), T-09 (browser checks persisted in `scripts/`), T-11
  (verified only: focus bar contrast 5.02:1 light, 9.05/10.63:1 dark; no
  change), T-13 (`cpp:report` rerun). T-02 accepted (needs Mermaid 12).
- Changed files: package.json, package-lock.json, astro.config.mjs,
  SETUP.md (§7 browser checks, §8 build messages), new
  scripts/browser-check-pages.mjs, scripts/browser-check-interact.mjs,
  scripts/lib/playwright.mjs, examples/validation-report.json,
  docs/quality-audit.md, docs/progress.md (this entry, Known issues).
- Checks actually run: `npm audit` before 3 (1 high, 2 low), after 2 low
  (`--omit=dev` also 2 low); `npm outdated` only mermaid 12 / typescript 7;
  `npm ci` + `npm run build` on a clean copy exit 0, no chunk warning,
  `SITE_URL` build wrote `sitemap-index.xml`; `npm run cpp:report` exit 0
  (gcc/clang/asan-ubsan 377, tsan 18); `npm run validate` exit 0 (167
  pages content check, 135 unit tests, 0 broken links on 166 pages, 243
  diagrams, search checks, ctest 377/377 gcc and clang); browser checks
  from `scripts/` against `astro preview` on 4399: pages 165 with 0
  errors/overflow/theme/motion/skip problems (focus sample flags only
  `.lld-edge__handle`, see T-11), interact 25/25 PASS; missing-Playwright
  path tested (message, exit 1).
- Logs and T-11 screenshots kept machine-local in `.tools/p10f1*`.

### P10-F2 — content consistency fixes (complete, 2026-12-05)

- Fixed P10-C-01: 194 unlabelled hand-written C++ blocks labelled one by
  one (126 `illustrative`, 68 `flawed`); none is a verbatim, standalone
  compiled unit, so none is labelled Compiled/Verified. All 373 blocks
  are now labelled (197 illustrative, 155 flawed, 21 practice blocks
  already labelled before a `<div>` wrapper). New check
  `scripts/lib/code-labels.ts`, run by `check-content.ts` (so by
  `npm run validate`), with `tests/code-labels.test.ts` (4 tests).
- C-02 resolved by D-017 (content-standard §6 updated; no diagrams
  converted). Fixed C-05 (PAT-19 dropped from Mediator prerequisites),
  C-06 (CS-14 prerequisites CS-01 – CS-13; CS-15 – CS-18 related), C-07
  (5 inheritance edges `==>`; library "is a copy of" edge relabelled),
  C-08 (state IDs match `LoanStatus`; rate-limiter IDs snake_case),
  C-12 (behaviour, -ize, Rule of Zero/Five, one H2 wording on 55 pages;
  prose only), C-13 (practice start-point exception in content-standard
  §5), C-14 (curriculum coverage map and page count).
- Changed files (125): 119 pages under src/content/docs/; new
  scripts/lib/code-labels.ts, tests/code-labels.test.ts;
  scripts/check-content.ts, docs/content-standard.md (§5, §6),
  docs/curriculum.md (coverage map, size, PAT-17 and CS-14 prereq
  notes), docs/quality-audit.md; docs/progress.md (this entry).
- Checks actually run: `npm run validate` exit 0 (format check, astro
  check 0 errors, content check 167 pages, 139 unit tests, 0 broken links
  on 166 pages, 243 diagrams parsed, search checks passed, ctest 377/377
  gcc and clang). The label check was confirmed to fail (exit 1, file and
  line reported) on a deliberately unlabelled block added to
  dev/pipeline-fixture.mdx; the block was then removed and the check
  passed. Browser checks were not rerun. Scratch scripts in `.tools/p10f2/`.

### P10-F3 — claims and supporting pages (complete, 2026-12-05)

- C-03 fixed: no mutation script exists, so nothing was rerun. The 11
  pages' notes and body text now use one phrasing: run by hand during
  development in a scratch copy, result as reported then, scratch copy
  not kept in the repository, so readers cannot reproduce it as shipped.
- C-10 fixed after reruns in `.tools/p10f3/` (GCC 11.4, Clang 14):
  generic-programming program now shown on the page; constrained 23 / 10
  lines (as stated), unconstrained 6 / 8 (was 7 / 11; corrected; counts
  depend on the program, now said). security-boundaries: flawed-parser
  crashes, ASan/UBSan reports, -Wconversion claim and the 60 s fuzz run
  (17.4 million inputs, no problem) reproduced; first bug found by the
  fuzzer depends on the seed (3 seeds tried; noted). ownership-graphs:
  stored-pointer report and exercise B, C, C-fix, D reproduced; exercise
  A gave heap-use-after-free, not the stated SEGV (answer corrected).
- C-04 resolved: about, index, glossary, my-progress reviewed and fixed
  (stale "under construction"/"planned" text, tool versions, presets,
  165 pages, Phase 10 audit, limitations, stored data); 20 glossary
  terms sampled, 19 missing entries added. contentStatus set to `review`,
  not `complete`: content-standard §9 and the content check require
  reviewStatus `reviewed` for `complete` (left for the reviewer).
- C-09 accepted (caption and text equivalent say decision table); C-11
  fixed (content-standard §3a, Summary on PAT-24 – PAT-26, PAT-28, MOD-08
  "When the requirements change"); C-15 accepted, no change (user
  decision needed to split).
- Changed files: 11 mutation pages (case-studies chess, elevator,
  expense-sharing, file-system, inventory, parcel-locker, shopping-cart,
  task-scheduler, ticket-reservation; practice walkthrough-coffee-kiosk,
  walkthrough-rate-limiter); advanced generic-programming,
  security-boundaries, ownership-graphs; about, index, glossary,
  my-progress; architecture/choosing; the four patterns/compare-*;
  modeling/class-diagrams; src/data/glossary.ts;
  docs/content-standard.md, docs/quality-audit.md, docs/progress.md.
- Checks actually run: `npm run validate` exit 0 (prettier check, astro
  check 0 errors, content check 167 pages, 139 unit tests, 0 broken links
  on 166 pages, 243 diagrams parsed, search checks passed, ctest 377/377
  gcc and clang). Browser checks not rerun. Log `.tools/p10f3/v.log`.

### P10-F4 — release docs and deployment config (complete, 2026-12-05)

- New docs: docs/content-authoring.md (frontmatter and statuses,
  CodeLabel and the label check, diagrams with text equivalents, Quiz and
  Checklist data, MDX pitfalls, checks), docs/cpp-validation.md (layout,
  presets, ctest labels, cpp:* scripts, validation-report.json, labels,
  TSan `vm.mmap_rnd_bits`), docs/deployment.md (GitHub Pages workflow,
  `SITE_URL`/`SITE_BASE`, manual steps, `dist/` upload alternative; not
  deployed), docs/maintenance.md (npm audit and the accepted katex lows,
  installs with TLS verification on, routine and browser checks,
  toolchain updates, review cycle).
- New `.github/workflows/deploy.yml` (user-approved; push to `main` and
  `workflow_dispatch`; `actions/checkout@v7`, `setup-node@v7` with
  `.nvmrc`, `configure-pages@v6`, `upload-pages-artifact@v5`,
  `deploy-pages@v5`, latest majors per their GitHub release pages on
  2026-12-05; permissions `contents: read`, `pages: write`,
  `id-token: write`; no secrets; no C++ job). It has not run on GitHub.
  D-011 (no git/CI) is unchanged; the owner should update it when a
  repository is created.
- SETUP §3 (clone only after the owner pushes) and §8 (workflow,
  docs/deployment.md); README status "Phases 1–10 complete", release-doc
  links, Deployment section. Fixed P10-T-03, T-04, T-05, T-10 (stale
  "no browser" notes marked superseded), T-12; T-02 recorded in
  docs/maintenance.md.
- Changed files: docs/content-authoring.md, docs/cpp-validation.md,
  docs/deployment.md, docs/maintenance.md, .github/workflows/deploy.yml
  (new); README.md, SETUP.md, docs/quality-audit.md, docs/progress.md.
- Checks actually run: workflow YAML parsed with Python `yaml.safe_load`
  (keys and steps as written); dry-run build with
  `SITE_URL=https://example-account.github.io SITE_BASE=/low-level-design/`
  exit 0 (`sitemap-index.xml` written, links 0 broken on 166 pages, 243
  diagrams parsed, search checks passed); Prettier `--check` on the four
  docs (with `--ignore-path /dev/null`, since `docs/` is ignored), the
  workflow, README and SETUP: clean after `--write` on the four docs;
  grep for the hostname and `/local`, `/usr2` paths in the new and
  changed docs: none; `npm run validate` exit 0 (Prettier clean, astro
  check 0 errors, content check 167 pages, 139 unit tests, 0 broken links
  on 166 pages, 243 diagrams, search checks passed, ctest 377/377 gcc and
  clang). Browser checks not rerun. Logs `.tools/p10f4/`.

### P10-R — independent review and final acceptance (complete, 2026-12-05)

Independent review of P10-F1 – P10-F4 (Opus). Reviewed: quality-audit
coverage (spot-checked more than 8 findings against the files), 25
sampled C-01 labels plus `scripts/lib/code-labels.ts` and its tests,
C-03 mutation wording (chess, inventory, rate-limiter walkthrough, ticket
reservation), C-10 compiler-output claims (reran the generic-programming
GCC/Clang line counts; read the ownership-graphs ASan and
security-boundaries fuzz logs; all match the pages), the four supporting
pages and `src/data/glossary.ts`, the F4 docs and
`.github/workflows/deploy.yml` (permissions, concurrency, SITE_URL from
`origin`, SITE_BASE from `base_path`, lockfile registry, action tags and
Node 22.23.5 exist), and F2 wording, prerequisite and diagram edits.

Fixed:
- Labels that gave an exercise answer away: cohesion-and-coupling ("Rank
  four classes") and thread-safety (question 3) changed from flawed to
  illustrative.
- Ten "This code is illustrative and was not compiled" sentences next to
  flawed blocks now say "This code was not compiled".
- Glossary: `noexcept` (vector moves only if the move constructor is
  noexcept or the type cannot be copied) and `mutex` (no claim that one
  thread is the only one running the code) made accurate.
- about.mdx: "Every C++ code block" carries a label (sh and text blocks
  do not).
- library-management `library-entities` diagram: id/ISBN reference edges
  made dashed per D-014; caption updated.
- `.vscode/settings.json`: absolute path replaced by
  `${workspaceFolder}/examples`.
- SUP-00 – SUP-03 set to `contentStatus: complete`, `reviewStatus:
  reviewed` (P10-C-04 closed).

Judgement calls left: other case studies say "by hand" or "scratch copy"
without "not kept in the repository" (the about page covers it); the
illustrative label text "not compiled on its own" is kept per
content-standard §5; two Mediator sentences refer to the Observer feed
(linked); curriculum.md "Status: NS · NR · NV" lines are stale.

Checks: `npm run validate` exit 0 (Prettier clean, astro check 0 errors,
content check 167 pages, 139 unit tests, 0 broken links on 166 pages, 243
diagrams, search checks passed, ctest 377/377 gcc and clang, 0 warnings);
`npm run cpp:sanitize` exit 0 (ASan/UBSan 377/377, TSan 18/18);
`test:browser:pages` PASS 165 pages (known `.lld-edge__handle` focus note,
T-11); `test:browser:interact` PASS 25 checks; `npm audit` 2 low (katex
via mermaid, fix is a breaking mermaid upgrade); grep for hostname,
`/usr2` and `/local/mnt` paths: none after the `.vscode` fix. Logs
`.tools/r_p10/`. Not deployed.

### Phase 10 close-out (complete, 2026-12-05)

- docs/curriculum.md: note added that the per-page "Status" lines are
  planning-time values; page frontmatter is the current status.
- D-017 (UML class diagrams beyond MOD-08) recorded after the user chose
  it for P10-C-02.
- Release zip rebuilt at `../low-level-design.zip` (5.3 MB), excluding
  `node_modules/`, `.tools/`, `dist/`, `.astro/`, `examples/build/` and
  logs. An unzipped copy was grepped for the hostname and machine paths:
  no hits, except the wording of the P10-R note above.
- Open for the user: create the GitHub repo, push, set Pages source to
  "GitHub Actions" (docs/deployment.md); decide whether to amend D-011
  (no git/CI); acknowledge the ORI-05 rule change from P9-B6; optional
  split of the longest case studies (P10-C-15); Mermaid 12 upgrade for
  the katex lows (P10-T-02).
- GitHub: the user had uploaded the pre-Phase 10 version to
  <https://github.com/sricharan-vanguru/master-low-level-design> (private,
  one commit). SETUP.md and docs/deployment.md now use that repository and
  the base `/master-low-level-design/`; a build with that base had 0 broken
  links on 166 pages. The push (approved by the user) was blocked by
  Claude Code's permission check, so nothing was pushed from here. The
  user made the repository public and said the site is hosted on
  Cloudflare Pages. D-018 records that. The GitHub Pages workflow now runs
  only by hand, and README, SETUP §8 and docs/deployment.md §0 describe the
  Cloudflare settings. The Phase 10 version is staged for the user to
  commit and push in `../lld-push`.

## Code explanation batches (D-016, requested 2026-11-19)

Plan: E1 orientation (pilot); E2 C++ foundations; E3 modeling and
requirements; E4 principles; E5 – E7 patterns; E8 testing; E9 – E10
architecture; E11 – E12 advanced; E13 – E15 case studies. Rules in
docs/code-explanation-guide.md. Each batch: comment-only C++ edits proved
by a comment-stripping diff against a snapshot of examples/ taken before
E2, all presets built and tested, `npm run validate`, and an independent
Opus review of the accuracy of the explanations.

### E1 — orientation pilot (complete, 2026-11-19)

- New component `src/components/Walkthrough.astro` (open-by-default
  details box, fails the build if empty).
- ORI-05 gained "C++ you will meet in almost every example": const
  references, const members, [[nodiscard]] and static_cast<void>,
  noexcept, explicit, enum class, auto, range-for and structured
  bindings, lambdas and captures, optional, unique_ptr, move, variant,
  interfaces, = default / = delete, <=>, constexpr, if with an
  initializer, string_view, exceptions.
- Detailed comments in examples/orientation (tic-tac-toe, hello-design);
  ORI-03 walkthroughs for `Game::play` and `Board::has_line` (with a
  worked table).
- Opus review: 2 must-fix (a table cell said (0, 0) was empty, it holds
  O; "= delete on the copy constructor makes a type uncopyable" omitted
  copy assignment), 8 should-fix, 5 nits; all applied. A code line
  dropped from main.cpp during editing was caught by the build and
  restored; the comment-only checker was written because of it.
- Checks: `npm run validate` exit 0 (145 pages, 88 unit tests, 0 broken
  links, 201 diagrams, 318 C++ tests on gcc and clang).

### E2 – E15 (D-016 complete, 2026-11-20)

Comment-only edits proved by `cmtcheck.py` (0 problems for every batch).
File and walkthrough counts:

| Batch | Scope | Files | Walkthroughs | Opus review |
| --- | --- | --- | --- | --- |
| E2 | C++ foundations, 8 flawed dirs | 81 | 19 | r2a 0 must / 9 should; r2b 6 / 3 |
| E3 | modeling, requirements | 72 | 10 | r3a 3 / 4; r3b 0 / 7 |
| E4 | principles | 111 | 13 | r4a 4 / 3; r4b 0 / 3 |
| E5 | creational, adapter, bridge | 58 | 10 | r5 1 / 6 |
| E6 | composite to command | 60 | 15 | r6 2 / 8 |
| E7 | iterator to strategy | 65 | 13 | r7 3 / 6 |
| E7b | template method to the end | 67 | 16 | r7b 4 / 11 |
| E8a | testing: smells, concurrency, evolution, properties | 29 | 9 | r8a 3 / 7 |
| E8b | testing: refactoring, strategy, doubles | 36 | 13 | r8b 2 / 7 |
| E9 | architecture part 1 | 61 | 9 | r9 3 / 9 |
| E10a | architecture part 2 | 47 | 15 | r10a 3 / 6 |
| E10b | architecture part 3 | 49 | 11 | r10b 2 / 9 |
| E11a | advanced: concurrency, flawed concurrency | 19 | 9 | r11a 2 / 8 |
| E11b | advanced: caching, exception safety, generic, retries | 26 | 10 | r11b 4 / 6 |
| E12a | advanced: observability, ownership, performance, ABI | 31 | 11 | r12a 0 / 11 |
| E12b | advanced: security, state, strong types, type erasure | 25 | 10 | r12b 0 / 7 |
| E13a | case studies: parking lot, vending machine | 25 | 8 | r13a 0 / 5 |
| E13b | case studies: library management, cache eviction | 28 | 10 | r13b 0 / 8 |
| E14 | case studies: logging framework, notification service | 50 | 10 | r14 1 / 8 (with E15) |
| E15 | case studies: ATM | 15 | 5 | r14, above |

All review fixes were applied by the reviewers (comment or walkthrough
text only), then rechecked.

Things the batches caught:

- A fork in E8a dropped two code lines (test_split_properties.cpp and
  property.hpp). The build caught it, and the lines were restored.
- Added comment lines moved the source lines that quoted outputs refer
  to (file:line). A new checker, `linecheck.py`, found them. The outputs
  were then regenerated by real runs, not hand-edited:
  testing-basics (test_loan_rules.cpp:42), property-and-table-tests and
  concurrency-testing (including the TSan report).
- Line-count tables now count code only (blank and comment-only lines
  left out): cost-of-abstraction 109 / 17, when-patterns-hurt 141 / 26,
  clean-architecture 448 / 525 / 700.
- A lone "q" in a comment made the search test match its nonsense query.
  The comment was reworded, and lone one-letter words are now avoided.

- Search: the added comments made example code outrank lesson prose
  ("validation labels" no longer found /about/). `CodeFromExample` now
  wraps the code in `data-pagefind-weight="0.5"`; the search test is
  unchanged and passes.
- Case-study shopping-cart (CS-08, paused) was left out; its page will
  be written to the new standard.

Final checks (2026-11-20): `cmtcheck.py` over all of examples/: 1258
files, 0 problems; `linecheck.py`: 24 references, 0 moved;
`npm run validate` exit 0 (145 pages, 88 unit tests, 0 broken links,
201 diagrams, search passed, 318 C++ tests on gcc and clang). The
asan-ubsan presets were not rerun for this comment-only work.

Next: resume CS-08 (P8-B8, shopping cart).

## Site-wide UI change: resizable sidebars (D-015, 2026-11-18)

Requested by the user mid-batch. Both sidebars can be resized (drag or
keyboard) and hidden; the middle column fills the freed space up to
64rem; state persists per browser. Checks actually run: `npm run
validate` exit 0 (83 unit tests incl. 7 new in tests/layout.test.ts,
127 pages, 0 broken links, C++ suites). A scripted headless Chromium
check (project-local Playwright in `.tools/pw/check-layout.mjs`, not a
project dependency) on the built site at 1440px confirmed: hide left
moves content to the left edge and widens it to 64rem; hide both
centres it; dragging sets 220px/380px widths; ArrowLeft on the right
handle adds 16px; widths survive reload; double-click resets; at 1000px
only the left control shows and at 700px neither; no console errors;
dark theme and focus ring inspected in screenshots. Not tested: touch
devices, Firefox/Safari, right-to-left layout, screen readers.

## Next action

Next: Phase 10 is complete except the user's manual publishing steps (create the GitHub repository, enable Pages with GitHub Actions, push; see docs/deployment.md). No further batch is planned.

## Session handoff

Dev server runs via `scripts/with-local-node.sh npm run dev:host`
(detached daemon on `http://<host>:3101/`, listening
on all interfaces; port 3100 belongs to another service). Stop with
`scripts/with-local-node.sh npx astro dev stop`.
