# C++ Low-Level Design — learning website

A static learning site that teaches how to move from an ambiguous problem
statement to a justified, testable C++ design. Built with Astro + Starlight;
C++ examples are compiled and tested with CMake/CTest.

Project status: Phases 1–10 complete (lessons, case studies, practice and
assessments, audit and release preparation). Hosted on Cloudflare Pages.

See `docs/progress.md` (status), `docs/quality-audit.md` (audit findings) and
the release documents:

- [docs/content-authoring.md](docs/content-authoring.md): adding and editing pages
- [docs/cpp-validation.md](docs/cpp-validation.md): C++ examples, presets and labels
- [docs/deployment.md](docs/deployment.md): GitHub Pages workflow and manual steps
- [docs/maintenance.md](docs/maintenance.md): dependency updates, checks, review cycle

## Requirements

Full step-by-step installation on Ubuntu, from a fresh machine: see
[SETUP.md](SETUP.md).

| Tool          | Version                   | Notes               |
| ------------- | ------------------------- | ------------------- |
| Node.js       | ≥ 22.23.4 (see `.nvmrc`)  | Required by Astro 7 |
| npm           | bundled with Node         |                     |
| CMake         | ≥ 3.21                    | C++ examples        |
| g++ / clang++ | GCC 11.4, Clang 14 tested | C++20               |

### Using the project-local Node (this machine)

The system Node here is too old, so Node 22 is unpacked in `.tools/node`.
`scripts/with-local-node.sh` puts it first on `PATH` and keeps npm's cache and
logs in `.tools/` (the home directory is over its disk quota). Prefix commands
with it:

```sh
scripts/with-local-node.sh npm install
scripts/with-local-node.sh npm run dev
```

If Node ≥ 22.23.4 is already on your `PATH`, run the `npm` commands directly.

## Setup

```sh
npm install
```

## Development

```sh
npm run dev        # dev server at http://localhost:4321 (detaches; see below)
npm run dev:host   # LAN: http://<your-hostname>:3101/ (add --allowed-hosts <your-hostname> if refused)
npx astro dev status
npx astro dev logs
npx astro dev stop
```

Draft pages (including the development fixture at `/dev/pipeline-fixture/`)
render only in the dev server. Search is generated only by a production build.

## Checks

| Command                 | What it does                                                             |
| ----------------------- | ------------------------------------------------------------------------ |
| `npm run format:check`  | Prettier check (`npm run format` to fix)                                 |
| `npm run check`         | `astro check` (types and content schema) + cross-page metadata check     |
| `npm test`              | Vitest unit tests (schema, navigation, storage, snippets, contrast)      |
| `npm run test:coverage` | Curriculum IDs and routes ↔ content files (`--list` shows unwritten)     |
| `npm run build`         | Production build to `dist/` and Pagefind search index                    |
| `npm run test:links`    | Internal links and anchors in `dist/` (after build; honours `SITE_BASE`) |
| `npm run test:search`   | Representative queries against the production search index               |
| `npm run preview`       | Serve the production build locally                                       |
| `npm run cpp:test`      | Configure, build, and run C++ tests with GCC and Clang                   |
| `npm run cpp:sanitize`  | ASan/UBSan run; TSan run for tests labeled `concurrency`                 |
| `npm run cpp:report`    | Run all presets and write `examples/validation-report.json`              |
| `npm run validate`      | All of the above except sanitizers and the report                        |

## Layout

```
src/content/docs/   pages (MDX); frontmatter schema in src/schemas/page.ts
src/components/     reader components and Starlight overrides (PageTitle, Search)
src/data/           section order and labels, glossary entries
src/lib/            navigation, URL, and snippet helpers (pure, unit-tested)
src/scripts/        browser code: reader-state storage, Mermaid loader
src/route-data.ts   builds sidebar and previous/next from page metadata
src/styles/         design tokens (tokens.css), reader layout (reader.css)
examples/           C++ examples: CMake presets, test harness, examples
scripts/            content check, C++ validation report, local-node wrapper
tests/              Vitest tests
docs/               plan, decisions, curriculum, content standard, progress
```

## Page metadata

Every page under `src/content/docs/` must declare project metadata in addition
to Starlight's `title`/`description`:

```yaml
pageId: CPP-05 # stable ID from docs/curriculum.md
section: cpp
difficulty: beginner # beginner | intermediate | advanced
prerequisites: [CPP-03]
related: [CPP-06]
concepts: [ownership]
contentStatus: draft # not-started | draft | review | complete
reviewStatus: not-reviewed
cppStatus: not-validated # n/a | not-validated | partial | validated
provenance:
  sources: []
  notes: Why there are no sources, or what was consulted.
```

Invalid values fail `npm run check` and `npm run build`.

Navigation is generated from this metadata only: `section` picks the sidebar
group (order and labels in `src/data/sections.ts`), and pages are ordered by
`sidebar.order` if set, otherwise by the number in `pageId`. Sections with no
published pages are not shown. Breadcrumbs, previous/next links, the difficulty
label, prerequisite links, and the "Key concepts" list all come from the same
fields.

## Components for page authors

Import from `src/components/` in MDX:

| Component         | Use                                                                                |
| ----------------- | ---------------------------------------------------------------------------------- |
| `Callout`         | `kind`: prerequisite, warning, trade-off, advanced, later-standard, flawed-example |
| `Exercise`        | Question in the default slot; required explained answer in `slot="answer"`         |
| `Diagram`         | `id`, `caption`, `kind`, Mermaid `code`; required text equivalent as children      |
| `CodeFromExample` | `example`, `file`, `region`: snippet from `examples/` with its validation label    |
| `ExampleOutput`   | `example`: shows `expected_output.txt`                                             |
| `CodeLabel`       | `kind="illustrative"` or `"flawed"` above hand-written code blocks                 |
| `GlossaryTerm`    | `id` from `src/data/glossary.ts`; links to the glossary entry                      |

Each component fails the build when required parts are missing (unknown
example, file, region, or glossary ID; empty answer or text equivalent).

## C++ examples

Each example lives in `examples/<section>/<topic>/<example>/` with a
`CMakeLists.txt` using `lld_add_example()` (runs the program and compares
stdout with `expected_output.txt`) and `lld_add_test()` (links the
dependency-free harness in `examples/support/lld_test.hpp`). Article snippets
are marked in sources with `// [snippet:name]` … `// [/snippet:name]`.

## Deployment

Hosted on Cloudflare Pages (D-018), which rebuilds the site from
`main` with `npm run build` and output `dist`. The settings are in
[docs/deployment.md](docs/deployment.md) §0. A GitHub Pages workflow
(`.github/workflows/deploy.yml`, run by hand) is kept as a fallback. For hosting under a sub-path
set `SITE_URL` and `SITE_BASE` at build time, for example
`SITE_BASE=/lld/ npm run build`.
