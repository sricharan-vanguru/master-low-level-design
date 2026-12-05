# Quality audit (Phase 10)

Status: P10-B1a (technical audit) and P10-B1b (content audit) complete
2026-12-05. Fix batch P10-F1 (2026-12-05) resolved P10-T-01, T-06, T-07,
T-08, T-09, T-11, T-13 and accepted T-02. Fix batch P10-F3 (2026-12-05)
fixed P10-C-03, C-10, C-11, resolved C-04, and accepted C-09 and C-15.
Release batch P10-F4 (2026-12-05) fixed P10-T-03, T-04, T-05, T-10 and
T-12, and recorded the accepted T-02 in docs/maintenance.md. Other findings
carry their own status.

Summary counts (P10-T and P10-C together): critical 0, high 1, medium 7,
low 20. Technical (P10-T): high 1, medium 2, low 10. Content (P10-C):
high 0, medium 5, low 10.

## Scope and method

P10-B1a covers Phase 10 audit areas 5 (compilation, tests, review status),
7 (search, navigation, glossary, cross-links), 8 (mobile, keyboard, themes,
reduced motion), 9 (quiz and walkthrough behaviour), 10 (broken links and
route errors), 11 (production build and assets), 12 (dependencies,
security, operations) and 14 (setup and maintenance docs).

Method:

- Ran the project checks (`npm run validate`, `npm run cpp:sanitize`),
  `npm audit`, `npm outdated`, and a `SITE_BASE=/lld/` build with
  `test:links`.
- Served the production build with `astro preview` on port 4399 and drove
  it with headless Chromium (Playwright from `.tools/pw`, browsers in
  `.tools/ms-playwright`). Earlier phase records said no browser was
  available; that was wrong, and these are the first real browser checks
  of the client-side features.
- Grepped project files (excluding `node_modules/`, `dist/`, `.tools/`,
  `.astro/`, `examples/build/`) and the built `dist/` for machine paths,
  the host name, the user name and credential-like strings.
- Read README.md and SETUP.md against a from-scratch setup.

Browser scripts (first kept in `/tmp/p10/`; persisted in P10-F1 as
`scripts/browser-check-pages.mjs` and `scripts/browser-check-interact.mjs`,
see P10-T-09):

- `pages.mjs`: every built page (165 `index.html` routes) at
  375 px with `prefers-reduced-motion: reduce`: console errors, page
  errors, failed requests, HTTP ≥ 400, horizontal overflow, skip link,
  animations/transitions longer than 0.011 s; then every page in light and
  dark theme; then a 40-Tab focus-indicator sample on 7 pages.
- `interact.mjs`: keyboard-only quiz answering, live-region
  feedback, reload restore and per-quiz reset on the three quizzes;
  checklist rating, restore and reset; global reset on My progress;
  walkthrough `<details>` toggling; diagram SVG rendering on 4 pages;
  search; sidebar and previous/next on 4 pages; 404 route.

Rerun (from the project root, with the preview server running):

```sh
bash -c 'PLAYWRIGHT_BROWSERS_PATH=$PWD/.tools/ms-playwright NODE_PATH=$PWD/.tools/pw/node_modules scripts/with-local-node.sh node scripts/browser-check-pages.mjs'
bash -c 'PLAYWRIGHT_BROWSERS_PATH=$PWD/.tools/ms-playwright NODE_PATH=$PWD/.tools/pw/node_modules scripts/with-local-node.sh node scripts/browser-check-interact.mjs'
```

## Findings

| ID | Area | Severity | Affected files/pages | Finding | Proposed correction | Verification method |
| --- | --- | --- | --- | --- | --- | --- |
| P10-T-01 | 12 | high | `package-lock.json` (`dompurify` 3.4.18 via `mermaid`); every diagram page ships it | `npm audit --omit=dev` reports `dompurify <3.5.0` high advisory GHSA-hrxw-jjj6-2g2j (SAFE_FOR_TEMPLATES bypass). Observed mitigations: diagram sources are authored at build time, not user input; Mermaid runs with `securityLevel: 'strict'` (`src/scripts/diagrams.ts`). Whether Mermaid uses SAFE_FOR_TEMPLATES was not checked. **Status: fixed (P10-F1)** — `npm audit fix` (no `--force`) moved `dompurify` 3.4.18 → 3.5.1; `npm audit` 3 (1 high, 2 low) → 2 low; diagram browser checks pass. | `npm audit fix` (npm says no breaking change; `mermaid` allows `dompurify ^3.3.3`). | `npm audit --omit=dev` shows no dompurify advisory; `npm run validate`; rerun `interact.mjs` diagram checks. |
| P10-T-02 | 12 | low | `katex` 0.16.47 via `mermaid` 11.17.2; `dist/_astro/katex.*.js` (259 kB) is emitted | Low advisory GHSA-238p-pmpm-9mq7 (prototype pollution bypass); also flags `mermaid`. Fix needs `mermaid` 12 (breaking). The site's diagrams do not use math (earlier record). **Status: accepted (P10-F1)** — not fixable without Mermaid 12 (breaking); risk accepted and recorded in docs/progress.md Known issues; docs/maintenance.md (P10-T-03) must carry it. P10-F4: recorded in docs/maintenance.md §1 "Accepted advisories". | Accept and record in docs/maintenance.md, or evaluate Mermaid 12 in its own batch. | `npm audit`; if upgraded, `npm run validate` and browser diagram checks. |
| P10-T-03 | 14 | medium | `docs/content-authoring.md`, `docs/cpp-validation.md`, `docs/deployment.md`, `docs/maintenance.md` | All four release documents required by the Phase 10 prompt are missing. **Status: fixed (P10-F4)** — written, linking to README/SETUP instead of repeating them; README links to all four; links in them checked by read-through (docs/ is not part of the site build, so `test:links` does not cover them). | Write them in the release batch, reusing README/SETUP text rather than duplicating it. | Files exist; read-through against the Phase 10 prompt; links checked. |
| P10-T-04 | 12, 14 | medium | SETUP.md §3 and §8, README "Deployment", D-008, D-011 | The approved target is GitHub Pages (D-008), but the project has no version control (D-011), no `.github/` workflow, and SETUP §3 tells readers to `git clone` a repository that does not exist. SETUP §8 mentions a workflow that is not provided. **Status: fixed (P10-F4)** — `.github/workflows/deploy.yml` added (user-approved; official Pages actions, `SITE_URL`/`SITE_BASE` from `configure-pages`); docs/deployment.md gives the manual steps and a `dist/` upload alternative and says nothing is deployed; SETUP §3 says the clone works only after the owner pushes, §8 points to the workflow and docs/deployment.md. Dry run: `SITE_URL=https://example-account.github.io SITE_BASE=/low-level-design/` build exit 0, `sitemap-index.xml` written, links 0 broken on 166 pages, diagrams 243 parsed, search checks passed. The workflow itself has not run on GitHub; D-011 (no git/CI) needs the owner's update when a repository is created. | Record the actual deployment path in docs/deployment.md (for example, manual upload of `dist/`, or a workflow file once the user approves git). Fix SETUP §3/§8 to match. | Read-through; if a workflow is added, a dry-run build with `SITE_URL`/`SITE_BASE`. |
| P10-T-05 | 14 | low | README.md "Project status" | Says "Phase 10 (audit and release) has not started"; now stale. **Status: fixed (P10-F4)** — "Phases 1–10 complete … Not deployed", links to the release docs, Deployment section rewritten. | Update at the end of Phase 10. | Read-through. |
| P10-T-06 | 11 | low | build output | Build warnings: Vite chunk > 500 kB (`chunk-FOHPRMQF.*.js` 662 kB, Mermaid; also `cytoscape.esm` 442 kB); "Entry docs → 404 was not found" (Starlight default 404 used; the 404 route returns HTTP 404 in preview); sitemap skipped without `SITE_URL`. With `SITE_URL` set, `sitemap-index.xml` is produced. **Status: fixed (P10-F1)** — `vite.build.chunkSizeWarningLimit: 700` in astro.config.mjs (no chunk warning now); SETUP.md §8 documents `SITE_URL` for the sitemap and the expected 404 message; `SITE_URL` build wrote `sitemap-index.xml`. | Document in docs/deployment.md that `SITE_URL` is required for the sitemap; keep the Mermaid chunk (loaded only on diagram pages) or raise `chunkSizeWarningLimit` deliberately. | Build log; `ls dist/sitemap-index.xml` after a `SITE_URL` build. |
| P10-T-07 | 12 | low | `package.json` | `npm outdated`: patch updates available for `astro` 7.4.12→7.4.14, `@astrojs/starlight` 0.43.1→0.43.2, `prettier` 3.10.1→3.10.2, `vitest` 5.1.0→5.1.2; majors `mermaid` 12.4.1 and `typescript` 7.0.2 not adopted. **Status: fixed (P10-F1)** — patch bumps applied (astro 7.4.14, starlight 0.43.2, prettier 3.10.2, vitest 5.1.2); `npm outdated` now lists only the majors `mermaid` 12 and `typescript` 7 (not adopted). | Optional patch bump in a maintenance batch; majors only with a decision. | `npm outdated`; full `npm run validate` and browser scripts after any bump. |
| P10-T-08 | 12 | low | `astro.config.mjs`, `package.json` | `@astrojs/markdown-satteri` is imported but not declared in `package.json` (still open from Known issues). **Status: fixed (P10-F1)** — `@astrojs/markdown-satteri` `^0.4.10` added to dependencies; `npm ci` + `npm run build` on a clean copy exit 0. | Add it as a dependency at the installed version. | `npm ci` on a clean copy, then `npm run build`. |
| P10-T-09 | 5, 8, 9 | low | `/tmp/p10/*.mjs`, `.tools/pw/` | The browser checks live outside the project and import Playwright from `.tools/pw` (machine-local, ignored); there is no repeatable client-side regression check in the repository. **Status: fixed (P10-F1)** — now `scripts/browser-check-pages.mjs`, `scripts/browser-check-interact.mjs`, loader `scripts/lib/playwright.mjs` (no machine paths; `BASE_URL`/arg); npm scripts `test:browser:pages`/`test:browser:interact` exit 1 with install instructions if Playwright is missing. | Copy `interact.mjs`/`pages.mjs` to `scripts/` with project-relative paths and document them as optional (Playwright is not a project dependency). | Run them from `scripts/` against `astro preview`. |
| P10-T-10 | 5 | low | `docs/progress.md` (Phase 9 validation, Known issues) | Records say the quiz and checklist scripts were never browser-tested and "no browser was available". Now superseded by this batch's results. **Status: fixed (P10-F4)** — the stale notes (Phase 2, 3, 5, 6 validation, P9-B1, P9-B2, P9-B6, Phase 9 validation, Known issues) now say they are superseded by the P10-B1a and P10-F1 browser checks; screen-reader testing is still noted as not done. | Update those notes to point to this audit. | Read-through. |
| P10-T-11 | 8 | low | `src/components/LayoutControls.astro` (`.lld-edge__handle`) | The sidebar resize handle sets `outline: none` on `:focus-visible` and shows a 3 px `--lld-focus-color` bar through `::after` instead. The automated sample flagged it as having no outline or box-shadow; the bar exists in CSS, but its visibility and contrast were not checked visually. All other focused elements in the sample (7 pages × 40 Tabs) had an outline or ring. **Status: fixed (P10-F1)** — verified, no change needed: focused bar is 3 px, full height; contrast 5.02:1 (light, `#b45309` on white) and 9.05/10.63:1 (dark, `#fbbf24` on both sides); screenshots checked. | Check the bar's contrast (≥ 3:1) against both themes by screenshot; widen it or add an outline if it is weak. | Screenshot of the focused handle in light and dark theme. |
| P10-T-12 | 12 | low | developer environment (not project files) | `NODE_TLS_REJECT_UNAUTHORIZED=0` is set in this machine's environment, so `npm install`/`npm audit` ran with TLS verification off (known issue). The project does not set it. **Status: fixed (P10-F4)** — docs/maintenance.md §1 "Where to run installs" says to install and audit with TLS verification on. The environment variable itself was not changed. | State in docs/maintenance.md that dependency installs should be done where TLS verification is on. | Read-through. |
| P10-T-13 | 5 | low | `examples/validation-report.json` | Report generated 2026-12-01 (`generatedAt`); `npm run cpp:report` was not rerun in this batch. **Status: fixed (P10-F1)** — `npm run cpp:report` rerun (exit 0); `generatedAt` 2026-12-05; gcc 377, clang 377, asan-ubsan 377, tsan 18 tests, all run. | Regenerate in the release batch. | `generatedAt` date; report counts match ctest. |

Counts (P10-B1a): critical 0, high 1, medium 2, low 10.

Observed and not a finding: no secrets, machine paths, user name or host
name in project files or the final `dist/` (one transient match was in
`dist/.prerender/` during a build and is removed when the build ends);
`dist/downloads/lld-examples.tar` (8.1 MB, 2002 entries) has no
`build/` directories and no machine paths.

## Checks run with real results (2026-12-05)

| Check | Result |
| --- | --- |
| `npm run validate` | exit 0: Prettier clean; `astro check` 0 errors, 0 warnings (76 files); content check 167 pages; Vitest 135/135; coverage no mismatches; build 166 HTML files; links 0 broken on 166 pages; 243 diagrams parsed; all search checks pass; ctest gcc-debug 377/377, clang-debug 377/377 |
| `npm run cpp:sanitize` | exit 0: asan-ubsan 377/377; tsan (concurrency label) 18/18; no sanitizer reports in the log. Builds were incremental, so compiler warnings were only seen for rebuilt targets (none appeared). |
| `SITE_BASE=/lld/ SITE_URL=https://example.github.io npm run build` + `SITE_BASE=/lld/ npm run test:links` | build exit 0; 166 pages, 0 broken links; sitemap produced. `dist/` then rebuilt without a base (links 0 broken). |
| `pages.mjs` (165 routes) | 0 console errors, page errors, failed requests or HTTP errors (13 lazy chunk requests aborted by navigation were excluded); 0 pages with horizontal overflow at 375 px; 0 elements with animations/transitions > 0.011 s under reduced motion; skip link present on all pages; light and dark theme load on all pages (`data-theme` matches). |
| Focus sample (7 pages × 40 Tabs) | every focused element had an outline or ring except `.lld-edge__handle` (P10-T-11). |
| `interact.mjs` | 25/25 pass: on each of the 3 quizzes, two questions answered by Tab/Space/Enter with feedback in the `aria-live="polite"` region, answers and summary restored after reload, per-quiz reset by keyboard cleared storage; checklist rating by keyboard restored after reload and reset; My progress global reset removed `lld:quiz-state:v1` and `lld:checklist-state:v1` and the pages showed no saved state; walkthrough `<details>` toggled with Enter (on the walkthrough pages they sit inside closed exercise answers, opened first by keyboard); diagrams rendered to SVG on 4 pages; search "dependency injection" returned 5 results; sidebar (164 links) and previous/next on 4 pages; unknown route returns HTTP 404; no console errors during interactions. |
| `npm audit --omit=dev` / `npm audit` | network worked; both report 3 vulnerabilities (1 high `dompurify`, 2 low `katex`/`mermaid`), all in production dependencies; exit 1. |
| `npm outdated` | see P10-T-07. |
| Secret/path grep | see "Observed and not a finding". |

## Remaining limitations

- Chromium only; no Firefox/WebKit, no real mobile device, no screen
  reader. Live-region text was checked in the DOM, not announced by an
  assistive technology.
- Reduced-motion check reads computed styles of elements, not
  pseudo-elements; it does not judge whether a short transition matters.
- Overflow check covers 375 px only, in the default (left-sidebar) state.
- No page has two quizzes, so that path is covered only by the unit tests
  and code reading, not by a browser.
- Walkthrough toggling was tested on the two practice walkthrough pages
  only; diagram rendering on 4 pages (the parse check covers all 243).
- Colour contrast was not measured in the browser in this batch (the
  token contrast unit test covers the design tokens only).
- The `SITE_BASE=/lld/` build was link-checked but not browser-checked.
- `clang-format`, `clang-tidy` and `cppcheck` are not installed; not run.
- Content correctness (areas 1–4, 6, 13) is not covered by P10-B1a; see
  the content audit below.

## Content audit (P10-B1b)

Audit areas 1 (requirement coverage), 2 (missing, shallow, duplicated or
inconsistent articles), 3 (prerequisites and reading order), 4 (C++
snippet consistency), 6 (diagrams) and 13 (provenance and unsupported
claims). Audit only; nothing was fixed. Scripts are in `/tmp/p10c/`
(Python 3 with PyYAML; not persistent): `inv.py` (frontmatter, word
counts, status), `cov.py` (coverage map), `heads.py`/`req.py`/`req2.py`
(required sections), `dup.py` (12-word shingles), `term.py`
(terminology), `prereq.py` (reading order), `cpp.py` (code blocks and
examples), `diag.py`/`diag2.py`/`show.py` (diagrams), `claims.py`
(claims). Word counts exclude frontmatter, imports, fenced code and
component tags. `dev/` fixtures are excluded throughout.

### Content findings

| ID | Area | Severity | Affected files/pages | Finding | Proposed correction | Verification method |
| --- | --- | --- | --- | --- | --- | --- |
| P10-C-01 | 4 | medium | 71 pages; by section: advanced 55 blocks, patterns 46, principles 33, testing 24, architecture 20, modeling 11, cpp 2, case-studies 1 | Of 370 hand-written ` ```cpp ` blocks, 178 are preceded by a `CodeLabel`; 192 are not (for example `principles/dependency-injection.mdx` line 352, `principles/ocp.mdx` line 173, `principles/lsp.mdx` line 152). content-standard §5 requires a validation label on every code block. Some of these say "syntax-checked sketch" in prose, which is not the visible label. No check enforces the rule. **Status: fixed (P10-F2)** — 194 hand-written C++ blocks labelled by reviewed choice (126 `illustrative`, 68 `flawed`; none qualified as Compiled/Verified, since every one is a fragment or carries page-specific comments; spot-the-smell exercise blocks kept `illustrative` so the label does not give the answer away); all 373 blocks now labelled; `scripts/lib/code-labels.ts` wired into `check-content.ts` (test `tests/code-labels.test.ts`); content-standard §5 says how to label. | Add `<CodeLabel kind="illustrative" />` (or `flawed`) before each block, by script with a review of each kind; add the rule to `check-content.ts`. | Rerun `/tmp/p10c/cpp.py` (0 unlabelled); `npm run validate`. |
| P10-C-02 | 6 | medium | 30 `kind="uml-class"` diagrams on 28 pages outside MOD-08: 15 pattern pages (adapter, bridge, composite, decorator, flyweight, interpreter, iterator, memento, prototype, proxy, visitor, null-object-and-object-pool ×2, compare-adapter-bridge, when-patterns-hurt), 10 case studies (atm, cache-eviction, chess, elevator, expense-sharing ×2, logging-framework, notification-service, shopping-cart, task-scheduler, ticket-reservation), advanced/type-erasure, 2 practice walkthroughs | D-014 and content-standard §6 say UML class notation is taught once (MOD-08) and not used elsewhere; `uml-class` was added for MOD-08 only (progress.md R-B1 record). These diagrams use UML inheritance triangles and composition diamonds (for example `composite-file-tree-classes`). **Status: resolved by D-017** — UML class diagrams are allowed beyond MOD-08; content-standard §6 updated (P10-F2). No diagrams converted. | Either convert each to a `ClassOutline` plus entity sketch, or record an amendment to D-014 allowing UML where it is used now. Needs a user decision. | `grep -c 'kind="uml-class"'` is 1 (MOD-08) or matches the amended rule; diagram parse check. |
| P10-C-03 | 13 | medium | 11 pages: case-studies chess, elevator, expense-sharing, file-system, inventory, parcel-locker, shopping-cart, task-scheduler, ticket-reservation; practice walkthrough-coffee-kiosk, walkthrough-rate-limiter | Pages state mutation-check results ("killed 17 of 18 mutants", "24 of 25") run "in a scratch copy". No mutation script or record is in the repository, and docs/progress.md says these were reported by code agents and not rerun (P8-B9 to P8-B18, P9-B3, P9-B4). Readers cannot reproduce them. **Status: fixed (P10-F3)** — no mutation script exists, so nothing was rerun; all 11 pages (notes and body) now say the check was run by hand during development in a scratch copy, give the result as reported then, and say the scratch copy is not kept in the repository, so readers cannot reproduce it as shipped (one phrasing; teaching points kept). | Either add the mutation script and rerun, or reword to say the result was observed once during authoring and is not reproduced by the project checks. | Script output matches the stated counts, or the wording names the limitation. |
| P10-C-04 | 2 | medium | `index.mdx` (SUP-00), `glossary.mdx` (SUP-01), `about.mdx` (SUP-02), `my-progress.mdx` (SUP-03) | The four supporting pages are `contentStatus: draft`, `reviewStatus: not-reviewed`; every other non-dev page is complete/reviewed. `about.mdx` also has `cppStatus: validated` while draft. The coverage map points three requirements to them (bounded curriculum, glossary, local progress). **Status: resolved (P10-F3)** — the four pages were reviewed against the site: about.mdx (under-construction text removed; tools, presets, Astro 7.4.14, Starlight 0.43.2, Node 22, CMake 3.21+, 165 pages, Phase 10 audit, scratch-check limitation, Chromium-only browser checks, flawed-label wording, stored data), index.mdx (stale "planned" sentence), glossary.mdx (intro wording; 20 sampled terms, 19 missing entries added to src/data/glossary.ts), my-progress.mdx (layout and theme storage). contentStatus set to `review`, not `complete`: content-standard §9 and the content check allow `complete` only with reviewStatus `reviewed`, which an independent reviewer must set. P10-R: reviewed; set to complete/reviewed. | Review the four pages (the about page's tool and process statements against the current state), then set the statuses. | `/tmp/p10c/inv.py` lists no non-dev page outside complete/reviewed. |
| P10-C-05 | 3 | medium | `patterns/mediator.mdx` (PAT-17), `patterns/observer.mdx` (PAT-19) | Mediator lists Observer as a prerequisite, but the sidebar (ordered by ID number) and previous/next put Mediator two pages before Observer. It is the only cross-page prerequisite that comes later outside CS-14. **Status: fixed (P10-F2)** — PAT-19 removed from Mediator's prerequisites (still in `related`); two sentences reworded so they do not assume Observer was read; curriculum entry note updated. | Set `sidebar.order` so Observer precedes Mediator, or drop the prerequisite and link Observer inline. | Rerun `/tmp/p10c/prereq.py` (no late prerequisites). |
| P10-C-06 | 3 | low | `case-studies/extensions.mdx` (CS-14) | CS-14 lists CS-15 – CS-18 as prerequisites; they come after it in the reading order. **Status: fixed (P10-F2)** — CS-14 prerequisites limited to CS-01 – CS-13; CS-15 – CS-18 moved to `related`; curriculum entry note updated. | Move CS-14 to the end of the section with `sidebar.order`, or limit its prerequisites to earlier pages. | `prereq.py`. |
| P10-C-07 | 6 | low | `case-studies/parking-lot.mdx` lines 281–282, `case-studies/library-management.mdx` line 264, `testing/refactoring.mdx` lines 671–673 | 6 "is a" edges use a solid arrow (`-->`); D-014 fixes thick (`==>`) for "is a" and solid for "owns". 24 other "is a" edges use `==>`. **Status: fixed (P10-F2)** — 5 inheritance edges (parking-lot 2, refactoring 3) now `==>`, with caption and text equivalent updated; the library-management edge was "is a copy of" (refers to by ISBN, not inheritance), so its label became "copy of, by ISBN" and it stays solid as its caption defines. | Change the six edges to `==>`. | `grep` for `-->\|is a` returns none. |
| P10-C-08 | 6 | low | `modeling/state-diagrams.mdx` (`loan-status-machine`), `practice/walkthrough-rate-limiter.mdx` (`rate-limiter-bucket-states`) | State names are written `OnLoan`, `NotTracked`; the code uses `LoanStatus::on_loan` (and no `NotTracked` identifier). content-standard §6: identifiers in diagrams match code exactly. Found by an identifier scan of 233 diagrams on pages with examples (14 hits; the other 12 are Mermaid node IDs, which readers do not see). **Status: fixed (P10-F2)** — `loan-status-machine` states are now `on_loan`, `overdue`, `lost`, `returned` (the `LoanStatus` enumerators); `rate-limiter-bucket-states` keeps its quoted labels, with node IDs `not_tracked`, `full`, `partly_used`, `empty` (the code has no state type; the labels describe the bucket). | Use the enumerator names (or quoted labels such as `on_loan`) in the state diagrams. | `/tmp/p10c/diag2.py`. |
| P10-C-09 | 6 | low | `architecture/choosing.mdx` (`arc-choosing-flowchart`) | About 19 nodes by a heuristic count; content-standard §6 suggests roughly 12 or fewer. No other diagram exceeds 14. **Status: accepted (P10-F3)** — diagram kept as drawn; caption and text equivalent now say it is a decision table drawn as a flowchart. | Split into two diagrams, or accept and note it as a decision table. | Node count; diagram parse check. |
| P10-C-10 | 13 | low | `advanced/generic-programming.mdx` lines 323–337; also `advanced/security-boundaries.mdx` (sanitizer messages), `advanced/ownership-graphs.mdx` (ASan runs) | Compiler-output observations from scratch programs that are not kept. Reconstructed for generic-programming (`Logger<PlainFormat, PutSink>` against the example's headers): Clang 14 gave 10 lines naming `LogSink` and `write`, as stated; GCC 11.4 gave 18 lines, not 23; the unconstrained version reported `no member named 'write'` at `logger.hpp:65` with both compilers, as stated, but the line counts differed (the scratch program is unknown). The provenance notes say these were scratch runs. **Status: fixed (P10-F3)** — rerun in `.tools/p10f3/` with GCC 11.4 and Clang 14: generic-programming's program is now shown on the page; constrained 23 (GCC) / 10 (Clang) lines as stated, unconstrained 6 / 8 (page said 7 / 11, corrected), with a note that counts depend on the program. security-boundaries: all flawed-parser observations, the -Wconversion claim and the 60 s fuzz run (17.4 million inputs, no problem) reproduced; which bug the fuzzer finds first depends on the seed (noted). ownership-graphs: stored-pointer ASan report and exercise B, C, C-fix, D reproduced; exercise A gave heap-use-after-free, not SEGV, and the answer now says so. | Drop exact line counts, or keep the scratch programs under `examples/` as compile-fail fixtures. | Rerun the fixture; counts match the text. |
| P10-C-11 | 2 | low | `patterns/compare-adapter-bridge.mdx`, `compare-creational.mdx`, `compare-decorator-proxy.mdx`, `compare-observer-mediator.mdx` (PAT-24 – PAT-26, PAT-28); `modeling/class-diagrams.mdx` (MOD-08) | The four comparison pages have no Summary and no Common mistakes section; content-standard has no comparison-page template, so the rule they follow is unwritten. MOD-08 has no requirement-change section. Other "missing section" hits from the heading scan were false positives: 6 sampled pages (clean-architecture, layered, ddd-building-blocks, composition-root, exception-safety, architectural-patterns) cover "when not to use" under other headings. **Status: fixed (P10-F3)** — content-standard §3a comparison-page template added (says "where they meet" replaces Common mistakes and why there is no requirement-change section); Summary added to the four comparison pages; MOD-08 gained "When the requirements change". | Add a short comparison-page template to content-standard, or add Summary sections. | Read-through; `req.py`. |
| P10-C-12 | 2 | low | many pages | Terminology and spelling are mostly consistent (British spelling: "behaviour" ~440 in prose). Clear exceptions in prose (code excluded): "behavior" 21 times on 8 advanced pages; "initialize" 86 vs "initialise" 7; "rule of zero" lower case on 4 pages vs "Rule of Zero" elsewhere; H2 "When the requirements change" (65 pages) vs "When a requirement changes" (55 pages). **Status: fixed (P10-F2)** — prose only, by script: "behavior" → "behaviour" (21 + 3 frontmatter); "initialise/r" forms → "-ize/-izer" (majority; 8 in prose + 1 in frontmatter); "rule of zero/five" → "Rule of Zero/Five"; H2 "When a requirement changes" → "When the requirements change" on 55 pages, plus 3 in-text references. Code comments untouched. | Choose one form for each and apply by script (prose only). | `/tmp/p10c/term.py`. |
| P10-C-13 | 4 | low | `examples/practice/refactoring/{alerts,playlist,sensor-file,receipt}/start`, `examples/practice/smells/flawed` | Five `kind: flawed` examples are outside `examples/flawed/`; content-standard §5 says flawed examples live there. Labels are still correct (the label is derived from `kind`). **Status: fixed (P10-F2)** — content-standard §5 documents the exception for practice exercise start points. | Document the practice exception in content-standard (exercise start points), or move them. | Read-through. |
| P10-C-14 | 1 | low | `docs/curriculum.md` "Requirement coverage map", "Size and trimming options" | The map has no row for the master-prompt requirement "a step-by-step method for finding classes, data members, and member functions" (covered by MOD-11, MOD-12) and still says "Class, sequence, state diagrams" (pre-D-014 wording); CS-15 – CS-18 are not listed. "Size and trimming options" says 155 pages; the sidebar has 164. **Status: fixed (P10-F2)** — coverage map gained the MOD-11/MOD-12 method row and a CS-15 – CS-18 row, diagram row reworded for D-014/D-017; "Size and trimming" says 161 curriculum pages + 4 supporting (164 in the sidebar). | Update both sections. | `cov.py`; read-through. |
| P10-C-15 | 2 | low | the 10 longest pages are case studies: CS-11 13,423 words, CS-12 13,248, CS-13 12,803, CS-10 12,397, CS-07 12,384 … CS-06 11,337 | Prose (code excluded) is 2.5 – 3× the site median (4,057 words). Long for beginners, although each is split into numbered steps with a table of contents. **Status: accepted, no change (user decision needed to split)** (P10-F3). | No change required now; consider splitting step 2 of the longest case studies into sub-pages only with a user decision. | Word counts. |

Counts (P10-B1b): critical 0, high 0, medium 5, low 10.

Observed and not a finding:

- Coverage (area 1): all 107 coverage-map rows point to existing pages
  (0 missing IDs). Every master-prompt requirement in the curriculum,
  modeling, requirements, principles, patterns, architecture, advanced,
  case-study (13 core studies present) and assessment lists has a page,
  except the map gap in P10-C-14 (the content exists).
- Case studies: all 17 (CS-01 – CS-13, CS-15 – CS-18) contain
  clarification questions, `NFR-`, `UC-`, `AC-`, `INV-` IDs, an interview
  section, production limitations and a traceability heading.
- Short pages: the quiz pages (92 – 137 words of prose), glossary and
  progress pages hold their content in data files or components; the
  shortest lesson pages (MOD-03 1,517 words, ORI-02, ORI-01, CPP-16
  1,703) have all lesson sections. Not judged shallow.
- Duplication: 288 twelve-word sequences appear on 3 or more pages, in
  66 groups; all sampled groups are deliberate template sentences in
  case studies ("this page follows the order in how to approach a case
  study", interview time boxes, "these are this site's judgement of
  common practice"), quiz instructions, or a shared legend sentence. No
  duplicated explanations.
- Reading order: 164 sidebar pages, computed with the `navigation.ts`
  rule (section order from `src/data/sections.ts`, then `sidebar.order`
  or the ID number; no page sets `sidebar.order`). No missing
  prerequisite IDs; no cycles.
- C++ (area 4): `CodeFromExample` throws at build time for a missing
  example, file or region (`src/components/CodeFromExample.astro`), and
  `npm run validate` passed in P10-B1a, so all regions resolve. All 159
  examples are shown by at least one page; every `pages` entry in
  `example.json` names a page that shows that example. Example kinds:
  runnable 130, flawed 20, tested 8, compile-only 1. The heuristic for
  flawed hand-written blocks with no later correction flagged 9; the 2
  sampled (`cpp/inheritance-and-interfaces.mdx` exercise, an
  `elevator.mdx` bad-solution callout) have the correction in the
  exercise answer or the following good-solution text.
- Diagrams (area 6): `Diagram.astro` throws when the text equivalent
  (default slot) is missing, and the P10-B1a build passed, so all 243
  have one; none is shorter than 25 words; all have captions; no
  duplicate IDs. Sample of 10 compared against the example code:
  `loan-status-machine` (MOD-10; transitions match `loan.cpp`; naming in
  P10-C-08), `vending-machine-states` (CS-02; matches `machine.cpp`,
  omits the harmless `open_door` self-loop in Maintenance),
  `observer-alert-sequence` (PAT-19; order and threshold match
  `main.cpp`), `adv-lock-order-graph` (ADV-06; lock order matches
  `bank.cpp`), `arc-hex-ports` (ARC-04; every class and `implements`
  edge exists), `smart-pointer-ownership` (CPP-07; pointer types match
  `loan_registry.hpp` and `cycle` example), `held-job-failure-states`
  (REQ-08; 24-hour expiry matches `hold_limit`), `dip-modules-before-after`
  (PRN-12; modules match the CMake targets), `parking-lot-entities`
  (CS-01; members match; arrow style in P10-C-07), `tst-doubles-seams`
  (TST-02; every double and seam exists). No structural mismatches.
- Provenance (area 13): every non-dev page has provenance notes; one
  page lists an external source (chess: Chess Programming Wiki perft
  results; the test values 8902, 197281 and Kiwipete 2039 match the
  published figures); no `needs-review` markers; no "studies show"
  claims; the performance page (ADV-11) gives no timing numbers and
  says a measurement is only evidence about that machine.
- Claims sample (10, chosen from the `claims.py` hits on compiler
  behaviour, counts and C++ rules):
  1. CPP-10 exercise: "With `-Wall`, GCC 11 warns about one of the bugs
     and Clang 14 about two; without warnings, neither" — compiled here:
     confirmed (GCC `-Wdelete-non-virtual-dtor`; Clang
     `-Woverloaded-virtual` and `-Wdelete-non-abstract-non-virtual-dtor`;
     0 warnings without `-Wall`).
  2. PRN-09: GCC 11 warns on a missing designated-initializer field
     under `-Wextra`, Clang 14 does not — compiled: confirmed.
  3. PRN-07: libstdc++ 11/12 lack `current_zone`/time zones but have
     `weekday` and `sys_days` — compiled: confirmed on both compilers.
  4. PRN-13: 109 vs 17 non-blank, non-comment lines and 9 types —
     counted: confirmed.
  5. ADV-12 error-message line counts — partly confirmed (P10-C-10).
  6. CS-12 NFR-4 "serving does not allocate" — `Car::stops_` is a
     `std::vector<Stops>` sized once in the constructor and only indexed
     afterwards: confirmed by reading the code.
  7. CS-06 "a `std::map` never moves its elements" — consistent with the
     standard's node-based guarantee; not run.
  8. CS-13 perft counts — match the cited source (above).
  9. SUP-02 "compiled with GCC 11.4 and Clang 14 using `-Wall -Wextra
     -Wpedantic -Werror`" — matches `examples/CMakeLists.txt` and the
     installed compilers.
  10. ADV-16 UBSan message for the long device ID — scratch run, stated
      as such; not rerun (P10-C-10).
- Claims recorded in docs/progress.md as reported by an agent and not
  rerun: mutation results for CS-09 – CS-18 and PRC-09/PRC-10
  (P10-C-03); the CS-10 exercise run claim (marked as reported on the
  page); asan-ubsan not rerun after comment-only edits in P9-B6 and the
  D-016 batches (superseded: `npm run cpp:sanitize` passed 377/377 in
  P10-B1a).

### Content checks run (2026-12-05)

| Check | Result |
| --- | --- |
| `inv.py` | 167 pages (165 non-dev); median 4,057, mean 4,567 prose words; 4 non-dev pages not complete/reviewed (P10-C-04) |
| `cov.py` | 107 map rows; 0 missing page IDs; 3 rows point to draft pages |
| `req.py` + `req2.py` | 49 pages flagged by heading keywords; after reading headings, real gaps only in P10-C-11 |
| `dup.py` | 288 shared 12-word sequences in 66 groups; template text only |
| `term.py` | see P10-C-12 |
| `prereq.py` | 164 pages in order; 5 late prerequisites (P10-C-05, P10-C-06); 0 missing; 0 cycles |
| `cpp.py` | 370 hand-written C++ blocks, 192 unlabelled (P10-C-01); 159/159 examples referenced; 0 `example.json` page mismatches |
| `diag.py` + `diag2.py` | 243 diagrams (flowchart 69, sequence 60, component 35, uml-class 30, state 30, before-after 19); 14 identifier hits, 2 real (P10-C-08) |
| `claims.py` + compiles in `/tmp/p10c/` | 10 claims sampled; 7 confirmed by compile, count or code reading, 1 by the cited source, 1 partly (P10-C-10), 1 not rerun |

### Content audit limitations

- Section checks use heading keywords; a page can name a section
  differently and still cover it, and a heading can exist with thin
  content. Depth was judged only on the pages read in part, not all 165.
- Diagram correctness was compared for 10 of 243 diagrams; the identifier
  scan covers names, not arrows or multiplicities, on the other 233.
- Claims were sampled (10); the grep found 158 compiler-behaviour
  mentions, 78 "measured"/"benchmark" mentions and 1,595 "always"/"never"
  occurrences, which were not all read.
- Terminology was checked for a fixed list of variants only.
- No C++ technical review of page prose was done beyond the samples.
