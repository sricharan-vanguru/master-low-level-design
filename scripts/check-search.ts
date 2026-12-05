// Runs representative queries against the production search index
// (run `npm run build` first). Checks that titles, descriptions, key
// concepts, body text, and C++ tokens are found, that fixtures and excluded
// pages never appear, and that filters exist. Run: npm run test:search
import { existsSync } from 'node:fs';
import { loadPagefind } from './lib/pagefind-node.ts';

const dist = new URL('../dist/', import.meta.url);
if (!existsSync(new URL('pagefind/pagefind.js', dist))) {
  console.error('dist/pagefind not found. Run `npm run build` first.');
  process.exit(1);
}

interface Expectation {
  query: string;
  /** Site path expected among the first five results; null = expect no results. */
  expect: string | null;
  why: string;
}

const expectations: Expectation[] = [
  { query: 'Glossary', expect: '/glossary/', why: 'page title' },
  { query: 'provenance', expect: '/about/', why: 'description and body' },
  { query: 'validation labels', expect: '/about/', why: 'key concepts' },
  { query: 'C++', expect: '/orientation/reading-examples/', why: 'token with "+" characters' },
  { query: 'unique_ptr', expect: '/cpp/smart-pointers/', why: 'token with "_"' },
  {
    query: 'std::unique_ptr',
    expect: '/cpp/smart-pointers/',
    why: 'qualified name with "::" (lesson that introduces it)',
  },
  // The glossary defines it too, but drops out of the top five as it grows.
  { query: 'operator==', expect: '/modeling/identity-and-equality/', why: 'token with "="' },
  { query: 'RAII', expect: '/cpp/raii/', why: 'acronym in title and body' },
  {
    query: 'invariant',
    expect: '/cpp/classes-and-access/',
    why: 'body text (CPP-01 introduces it)',
  },
  {
    // A concept this lesson introduces; "application architecture" now
    // ranks the architecture section's pages first, as it should.
    query: 'high-level design',
    expect: '/orientation/what-is-lld/',
    why: 'lesson concept and body',
  },
  {
    query: 'clarification questions',
    expect: '/requirements/clarification-questions/',
    why: 'lesson title',
  },
  {
    query: 'delivery framework',
    expect: '/orientation/design-workflow/',
    why: 'lesson title and body',
  },
  // Pagefind falls back to prefix matches, so a nonsense query must not start
  // with a letter that appears as a one-letter word (such as `x` in prose).
  { query: 'qjzvwk', expect: null, why: 'nonsense query gives the empty state' },
];

// Paths that must never be indexed: fixtures, drafts, and pages with pagefind: false.
const excludedPrefixes = ['/dev/', '/my-progress/'];
const excludedExact = ['/'];
const exclusionQueries = [
  'Development fixture',
  'pipeline fixture',
  'bookmarks',
  'under construction',
];

const pagefind = await loadPagefind(dist);
const failures: string[] = [];

for (const { query, expect, why } of expectations) {
  const hits = await pagefind.search(query);
  const top = hits.slice(0, 5).map((h) => h.url);
  const ok = expect === null ? hits.length === 0 : top.includes(expect);
  console.log(
    `${ok ? 'ok  ' : 'FAIL'} ${JSON.stringify(query)} (${why}) → ${top.join(', ') || 'no results'}`,
  );
  if (!ok) failures.push(`query ${JSON.stringify(query)}: expected ${expect ?? 'no results'}`);
}

for (const query of exclusionQueries) {
  const hits = await pagefind.search(query);
  const leaked = hits.filter(
    (h) => excludedExact.includes(h.url) || excludedPrefixes.some((p) => h.url.startsWith(p)),
  );
  console.log(`${leaked.length ? 'FAIL' : 'ok  '} exclusion ${JSON.stringify(query)}`);
  for (const h of leaked)
    failures.push(`excluded page indexed: ${h.url} (query ${JSON.stringify(query)})`);
}

const filters = await pagefind.filters();
const sections = Object.keys(filters.section ?? {});
console.log(
  `${sections.length ? 'ok  ' : 'FAIL'} section filter values: ${sections.join(', ') || 'none'}`,
);
if (sections.length === 0) failures.push('no "section" filter in the index');
for (const [name, values] of Object.entries(filters)) {
  for (const value of Object.keys(values)) {
    if (/[,:]/.test(value))
      failures.push(`malformed ${name} filter value: ${JSON.stringify(value)}`);
  }
}
const difficulties = Object.keys(filters.difficulty ?? {});
console.log(
  `${difficulties.length ? 'ok  ' : 'FAIL'} difficulty filter values: ${difficulties.join(', ') || 'none'}`,
);
if (difficulties.length === 0) failures.push('no "difficulty" filter in the index');
const filtered = await pagefind.search('glossary', { section: 'Reference' });
if (filtered.length === 0) failures.push('filtered search (section = Reference) returned nothing');

if (failures.length > 0) {
  console.error(`\n${failures.length} search check(s) failed:\n  ${failures.join('\n  ')}`);
  process.exit(1);
}
console.log('\nAll search checks passed.');
