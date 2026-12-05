# C++ Low-Level Design Learning Website

## Mission
Build a comprehensive educational website that teaches readers to move
from an ambiguous problem statement to a justified, testable, maintainable
application design using C++.

Audience: beginner-to-intermediate developers, progressing to advanced topics.

## Project references
- Full requirements: prompts/master-prompt.md
- Current phase: the phase prompt explicitly named by the user
- Status and handoff: docs/progress.md
- Approved decisions: docs/decisions.md
- Approved curriculum: docs/curriculum.md

## Phase gates
1. Work only on the phase or batch explicitly requested.
2. Read docs/progress.md before starting.
3. Read the relevant phase prompt.
4. Read the master prompt during initial planning or when checking requirements.
5. Inspect relevant existing files before proposing changes.
6. Present a concise implementation plan and wait for approval.
7. Complete only the approved batch.
8. Never automatically begin the next batch or phase.
9. Do not silently change approved architecture, stack, or curriculum.
10. Do not commit, push, deploy, or perform destructive actions without approval.

## Quality requirements
- Simple explanations with technical accuracy.
- Thorough educational content, not placeholder summaries.
- Modern C++ examples with explicit ownership and lifetime.
- Explain why a design fits and when it does not.
- Do not force patterns into problems.
- Accessible, responsive, reader-friendly UI.
- Useful diagrams with text equivalents.
- Honest reporting of checks and limitations.
- No fabricated citations, outputs, benchmarks, or test results.

## Token and context efficiency
- Read only relevant files and file sections.
- Do not load every prompt or article into context.
- Avoid repeatedly reading unchanged files.
- Use bounded searches and concise tool output.
- Reuse approved components, schemas, and templates.
- Prefer targeted edits over regenerating whole files.
- Avoid unrelated refactoring and speculative features.
- Work in small, complete, reviewable batches.
- Do not paste repository source files into chat unnecessarily.
- Keep planning and completion reports concise.
- Save detailed educational content in project files.
- Preserve educational depth; reduce batch size rather than article quality.
- Do not invent token counts, pricing, or remaining quota.

## Model selection
Use the least expensive available model that can complete the task reliably.

Suggested routing, subject to availability:
- Lightweight / Haiku:
  Bounded searches, file inventory, formatting, metadata, simple edits.
- Balanced / Sonnet:
  Routine implementation, UI, tests, article drafting, ordinary debugging.
- Strongest reasoning / Opus:
  Difficult architecture decisions, subtle C++ ownership or concurrency
  issues, complex debugging, and high-risk technical review.

These are routing preferences, not automatic model-switching instructions.
If switching is unavailable, say so and recommend a switch only when useful.
Never claim to have switched models unless it actually happened.

Use subagents only for narrow, non-overlapping tasks where their value
exceeds their context and coordination overhead.
Give them minimal relevant context and bounded deliverables.
Do not launch agents for trivial tasks.

After two unsuccessful attempts using the same approach, stop the retry
loop, summarize the evidence, and propose another approach.

## Validation
- Run targeted checks during each batch.
- Run broader checks at phase completion.
- Compile C++ examples where tooling is available.
- Distinguish verified examples from unverified examples.
- Never claim a check passed unless it was actually run successfully.

## End-of-batch report
Report:
1. Completed work.
2. Changed files.
3. Checks and results.
4. Remaining issues.
5. How to review the result.
6. Recommended next batch and model, if relevant.

Update docs/progress.md, then stop and wait.