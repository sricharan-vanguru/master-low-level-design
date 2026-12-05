# Code explanation guide (D-016, requested 2026-11-19)

The user asked that every piece of code on the site be explained well enough
that a beginner who is confused by it can follow it. This guide keeps the
explanations consistent across sections. The pilot is the orientation section:
`examples/orientation/**` and `src/content/docs/orientation/design-workflow.mdx`
(the `Game::play` and `Board::has_line` walkthroughs).

## Three layers

1. **Comments in the example source** (what `CodeFromExample` shows).
   - Above each class, struct, enum, and non-trivial function: a plain-English
     block saying what it is for, what goes in, what comes out, what it
     refuses or throws, and the idea behind how it works.
   - Beside or above any line a beginner would stop at: what that line does
     here and why. Typical cases: lambdas and captures, `std::get_if`,
     `std::visit`, structured bindings, `std::exchange`, `std::move`,
     iterator arithmetic, index formulas, `static_cast`, `?:`, early returns,
     loop invariants, the "assume true, look for a false" pattern, RAII
     guards, lock scopes, atomics and memory orders, template parameters.
   - Explain intent, not syntax alone: "start every cell empty" beats
     "value-initialise the array".
   - Do not comment the obvious (a getter named `size` returning
     `items_.size()`). A wall of comments on trivial lines hides the
     important ones.
   - Keep existing comments that are already good; extend, do not repeat.
2. **A walkthrough on the page** (`<Walkthrough title="...">`, component
   `src/components/Walkthrough.astro`, open by default) right after a dense
   snippet: numbered steps or short paragraphs, and where it helps, a small
   worked example or trace table with real values. Use one for any function
   whose control flow, algorithm, or ownership a beginner could not follow
   from the comments alone. Not for short or self-explanatory snippets.
3. **The idiom reference**, `/orientation/reading-examples/` section "C++ you
   will meet in almost every example". Recurring syntax is explained there
   once. A page comments an idiom briefly where it first appears; it may link
   to the reference with a plain markdown link.

## Rules

- Comments must be **accurate**. A wrong comment is worse than none. Check
  each claim against the code, including edge cases and exception behaviour.
- Comment-only changes to C++: never change code, snippet markers
  (`// [snippet:x]`, `// [/snippet:x]`), or anything that affects output.
  A `//` comment must not end with a backslash.
- Keep lines at most about 100 characters, matching the file.
- Flawed examples: comments explain what the code does and where it goes
  wrong; never "fix" the code.
- Inline `cpp` blocks in MDX get the same treatment as source files.
- Plain words, short sentences, they/them for people. Bare `{word}` in MDX
  prose breaks the build: wrap it in backticks.
- After each batch: build and test all presets, `npm run validate`, then an
  independent Opus review of the comments' accuracy before the batch is
  marked done.
