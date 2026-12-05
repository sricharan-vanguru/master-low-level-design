# Content authoring

How to add or edit a page. Setup and commands are in [README.md](../README.md)
and [SETUP.md](../SETUP.md); the writing rules are in
[content-standard.md](content-standard.md) and the code-explanation rules in
[code-explanation-guide.md](code-explanation-guide.md). This file covers the
mechanics.

## 1. Where a page lives

- Pages are MDX files under `src/content/docs/<section>/`. The route is the
  file path (`principles/cohesion-and-coupling.mdx` →
  `/principles/cohesion-and-coupling/`).
- Every page ID and route must be in [curriculum.md](curriculum.md). A new
  page needs a curriculum entry first; `npm run test:coverage` fails if a page
  ID is missing from the curriculum or its route differs.
- Navigation is generated from frontmatter (README "Page metadata"). There is
  no sidebar list to edit.

## 2. Frontmatter

The schema is `src/schemas/page.ts`, merged into Starlight's schema by
`src/content.config.ts`. Cross-page rules are in `src/schemas/cross-check.ts`.

| Field           | Values and rules                                                                                                                                  |
| --------------- | ------------------------------------------------------------------------------------------------------------------------------------------------- |
| `title`         | Starlight field; the page heading.                                                                                                                |
| `description`   | Starlight field; used in search results and metadata.                                                                                             |
| `pageId`        | `ORI`, `CPP`, `MOD`, `REQ`, `PRN`, `PAT`, `ARC`, `ADV`, `TST`, `PRC`, `CS`, `SUP` or `DEV`, a hyphen, two digits (`CPP-05`). Unique across pages. |
| `section`       | An ID from `src/data/sections.ts` (`orientation`, `cpp`, …, `support`). `dev` is only for fixtures.                                               |
| `difficulty`    | `beginner`, `intermediate`, `advanced`.                                                                                                           |
| `prerequisites` | Page IDs that must exist as pages. Not the page itself.                                                                                           |
| `related`       | Page IDs; may name a curriculum page that is not written yet.                                                                                     |
| `concepts`      | Short phrases shown as "Key concepts" and weighted in search.                                                                                     |
| `contentStatus` | `not-started`, `draft`, `review`, `complete`.                                                                                                     |
| `reviewStatus`  | `not-reviewed`, `reviewed`, `needs-changes`.                                                                                                      |
| `cppStatus`     | `n/a`, `not-validated`, `partial`, `validated`. Set by hand to match the code labels on the page.                                                 |
| `provenance`    | `sources` (title, optional URL, optional note) and `notes`. If nothing was consulted, say so in `notes`.                                          |
| `fixture`       | Only for `dev` pages, which must also set `draft: true`.                                                                                          |

Status rules (content-standard §9, enforced by `npm run check`): a page may
be `complete` only with `reviewStatus: reviewed` and `cppStatus` `validated`
or `n/a`. "Reviewed" means what D-013 says it means. Starlight's
`draft: true` hides a page from production builds; drafts render only in the
dev server.

## 3. Components

Import components from `src/components/` with a relative path. The table in
README "Components for page authors" lists the common ones. Also available:
`ClassOutline` (`id`, `caption`, `code`; the outline is its own text
equivalent), `Walkthrough` (`title`, optional `collapsed`), `RelatedPages`,
`Quiz` and `Checklist` (section 6).

## 4. Code blocks and labels

- Code from `examples/` uses `CodeFromExample`, which adds its label from
  `examples/validation-report.json`. Do not type a Verified or Compiled label
  by hand. Details: [cpp-validation.md](cpp-validation.md).
- Every hand-written ` ```cpp ` block (also `c++`, `cc`, `cxx`, `hpp`, `h`)
  needs a `<CodeLabel kind="illustrative" />` or `<CodeLabel kind="flawed" />`
  on the line before it. Blank lines and one opening `<div ...>` wrapper may
  sit between them.
  - `illustrative`: a fragment for explanation, not compiled on its own.
  - `flawed`: shows a mistake on purpose; point to the corrected version.
- The label check is `scripts/lib/code-labels.ts`, run by `npm run check`.
  It reports the file and line of each unlabelled block.

## 5. Diagrams

The notation rules are content-standard §6 (D-014, amended by D-017).

- `Diagram` takes `id` (kebab-case, unique on the page), `caption`, `kind`
  (`flowchart`, `uml-class`, `sequence`, `state`, `component`,
  `before-after`) and the Mermaid source in `code={`...`}`.
- The children of `Diagram` are the text equivalent. They are required, and
  must give the same information as the drawing (relationships, message
  order, states and transitions), not "a diagram of X".
- Class outlines and entity sketches are the default for structure. A UML
  class diagram (`uml-class`) is allowed where it is clearer (D-017).
- Identifiers in a diagram match the code exactly. Keep to about 12 nodes.
- `npm run test:diagrams` parses every diagram in the build with Mermaid's
  parser. It does not check the drawing; use the browser checks for that.

## 6. Quiz and Checklist data

- Quizzes are TypeScript data in `src/data/quizzes/*.ts` (type `Quiz` in
  `src/lib/quiz.ts`); the checklist is `src/data/checklists/*.ts` (type
  `Checklist` in `src/lib/checklist.ts`). The page imports the data and
  renders `<Quiz quiz={...} />` or `<Checklist checklist={...} />`.
- Quiz questions have a `kind` (`fact` or `judgement`), `select` (`one` or
  `many`), options that each carry an `explanation`, and a `lesson` link
  (`pageId`, `route` without the base, `label`). Checklist items have a
  `statement`, a `check` and a `lesson` link.
- `validateQuiz` and `validateChecklist` run during the build; invalid data
  (bad or duplicate IDs, an option without an explanation, a judgement
  question with several defensible options but no `note`) fails it. Saved answers are
  keyed by quiz, question and item IDs, so do not rename IDs without reason.
- `npm run test:links` checks the lesson routes and anchors.

## 7. MDX pitfalls

- **Braces.** In MDX prose, `{word}` is a JavaScript expression. A bare
  `{name}` outside code fails the build (the variable is not defined). Put
  it in backticks (`` `{name}` ``) or escape the brace (`\{name}`).
- **`<` followed by a letter** in prose starts a JSX tag. Write `&lt;` or
  use backticks.
- **Lone one-letter words.** Pagefind falls back to prefix matches, and the
  search check expects the nonsense query `qjzvwk` to return nothing. A
  lone `q` anywhere in indexed text (prose, or comments in shown code)
  makes it match. Avoid lone one-letter words; name variables `queue`, not
  `q`.
- **Root-relative links** (`/cpp/raii/`) are right: the base path is added
  at build time (`src/lib/markdown-base-links.ts`). Do not hard-code a base.
- **Prettier** formats MDX, including frontmatter (`docs/` is not
  formatted; see `.prettierignore`). Run `npm run format` before the checks.

## 8. Checks to run

While writing: `npm run dev` (no search in the dev server).

Before calling a page done:

```sh
npm run format:check
npm run check           # types, schema, cross-page rules, code labels
npm run test:coverage
npm run build
npm run test:links
npm run test:diagrams
npm run test:search
```

`npm run validate` runs all of these plus the unit tests and the C++ tests.
If the page shows interactive parts or new diagrams, also run the browser
checks (SETUP.md §7) against `npx astro preview --port 4399`.
