# Maintenance

Routine upkeep: dependencies, checks, toolchain and content review. Setup
and the full command list are in [README.md](../README.md) and
[SETUP.md](../SETUP.md).

## 1. Dependency updates

### Where to run installs

Run `npm install`, `npm ci`, `npm audit` and `npm outdated` on a machine
where **TLS certificate verification is on**. If `NODE_TLS_REJECT_UNAUTHORIZED=0`
is set (Node prints a warning on every command), npm cannot detect a
tampered download. The project does not set this variable; it came from
one development machine's environment (P10-T-12). Unset it in the shell
before installing, or install elsewhere and copy `package-lock.json`.

### Routine update

1. `npm outdated` and `npm audit`.
2. Patch and minor updates within the ranges in `package.json`:
   `npm update`, or `npm audit fix` for advisories. Never use
   `npm audit fix --force`: it installs breaking major versions.
3. `npm run validate`, then the browser checks (section 2).
4. Record the change and the results in docs/progress.md.

A major upgrade (Astro, Starlight, Mermaid, TypeScript, Vitest) is its own
batch: read the release notes, upgrade one package, run every check, and
look at diagram and search pages in a browser.

### Accepted advisories

`npm audit` reports two low-severity entries for one advisory,
GHSA-238p-pmpm-9mq7 (prototype pollution bypass in `katex`), listed for
`katex` and for `mermaid`, which depends on it. The fix needs Mermaid 12, a
breaking change. The site's diagrams use no math, and the risk was accepted
in P10-F1 (P10-T-02). Revisit it when Mermaid 12 is evaluated; that upgrade
needs `npm run test:diagrams` and a browser look at diagram pages in both
themes.

At the last check (P10-F1, 2026-12-05) `npm outdated` listed only
`mermaid` 12 and `typescript` 7, both major versions.

## 2. Routine checks

| When                             | Run                                                                         |
| -------------------------------- | --------------------------------------------------------------------------- |
| Every change                     | `npm run validate`                                                          |
| After changing C++ examples      | `npm run cpp:sanitize`, then `npm run cpp:report` (updates the page labels) |
| After UI, script or diagram work | the browser checks below                                                    |
| Before a release                 | all of the above, and a `SITE_BASE` build (docs/deployment.md)              |

Browser checks (optional; they need Playwright and Chromium, which are not
in `package.json`; see SETUP.md §7. If Playwright is missing, the scripts
print the install commands and exit 1):

```sh
npm run build
npx astro preview --port 4399 &
npm run test:browser:pages      # every page: errors, 375 px overflow, themes, reduced motion, skip link
npm run test:browser:interact   # keyboard use of quizzes, checklist, reset, walkthroughs, diagrams, search
```

Set `BASE_URL` (default `http://127.0.0.1:4399`) to check another address. These checks use Chromium only;
there is no screen-reader test.

Not available on the development machine and never run: `clang-format`,
`clang-tidy`, `cppcheck`.

## 3. Updating the toolchain

- **Node.js.** Change `.nvmrc` (used by nvm and by the deploy workflow)
  and, if the minimum changes, `engines` in `package.json`. On the
  development machine Node is unpacked in `.tools/node` and used through
  `scripts/with-local-node.sh` (D-002). Run `npm ci` and `npm run validate`.
- **Compilers.** The tested versions are GCC 11.4 and Clang 14 (D-003). To
  move to newer ones: install them, make `g++` and `clang++` point at them
  (SETUP.md §1), delete `examples/build/`, run `npm run cpp:test`,
  `npm run cpp:sanitize` and `npm run cpp:report`, fix any new warnings
  (warnings are errors), then rebuild the site. The labels show the new
  compiler versions from the report. Update D-003, README, SETUP and the
  About page, which name the tested versions.
- **CMake.** The minimum is 3.21 (`CMakePresets.json` version 3).
- **GitHub Actions.** The workflow pins major versions
  (`actions/checkout@v7` and so on). When GitHub announces a new major
  version or retires a runtime, update the tags and run the workflow by
  hand.

## 4. Content review cycle

- A page is `reviewed` only after an independent review against
  content-standard §10 with all must-fix and should-fix findings resolved
  (D-013). That review is by an AI reviewer, not a human expert. Any
  reader or maintainer can set a page back to `needs-changes`.
- When a page changes in substance, set `reviewStatus: not-reviewed` (and
  `contentStatus: review`) until it is reviewed again.
- When an example changes, rerun `npm run cpp:report` and check that the
  page text still matches the code and the diagrams (identifiers match).
- When the toolchain changes, recheck pages that quote compiler messages,
  sanitizer reports or measured numbers; these are tied to GCC 11.4 and
  Clang 14.
- "Later C++ standard" callouts (`kind="later-standard"`) describe
  features beyond C++20; recheck them if the C++ standard (D-003) changes.
- External source links in frontmatter `provenance` are not checked by any
  script (`test:links` checks internal links only). Check them by hand
  during review.
- Record each review batch and its results in docs/progress.md, and open
  findings in docs/quality-audit.md.
