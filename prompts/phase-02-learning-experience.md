# Phase 2 — Reader Experience, Navigation, Search, and Diagrams

Read the relevant project state and approved design decisions.
Present a small batch plan and wait for approval.

## Scope
Build the reusable learning experience:
- Responsive application shell.
- Curriculum sidebar.
- Breadcrumbs and previous/next navigation.
- Article table of contents.
- Accessible light/dark themes.
- Comfortable long-form typography.
- Code blocks and copy controls.
- Callouts for warnings, trade-offs, prerequisites, and advanced material.
- Difficulty and prerequisite metadata.
- Search indexing and result UI.
- Diagram rendering with captions and text equivalents.
- Glossary-link support.
- Approved local bookmarks/progress support.

Use a small number of representative content fixtures.
Do not manufacture dozens of empty public pages.

Keep navigation driven by approved curriculum metadata.
Do not maintain inconsistent duplicate navigation lists.

## Search requirements
- Search titles, summaries, concepts, and article text.
- Handle no results and special-character queries.
- Provide keyboard-accessible results.
- Exclude development fixtures and unfinished placeholders from public search.
- Verify index generation against production output.

## Acceptance
- Desktop and mobile navigation work.
- Keyboard users can access the main features.
- Focus states and reduced-motion preferences are respected.
- Theme preference persists using the approved approach.
- Long code and diagrams do not break mobile layout.
- Search returns expected results for representative queries.
- Diagrams have accessible explanations.

Record checks, update progress, and stop.