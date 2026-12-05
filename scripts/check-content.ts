// Validates project frontmatter fields and cross-page rules for every page
// under src/content/docs. Starlight's own fields are validated by Astro.
// Also requires a CodeLabel before every hand-written C++ block.
// Run: node scripts/check-content.ts   (Node >= 22.18 strips TS types)
import { readFileSync } from 'node:fs';
import { join, relative } from 'node:path';
import { fileURLToPath } from 'node:url';
import { findUnlabelledCode } from './lib/code-labels.ts';
import { listPages } from './lib/content-files.ts';
import { parseCurriculum } from './lib/coverage.ts';
import { parsePageFile } from './lib/frontmatter.ts';
import { crossCheck, type PageRecord } from '../src/schemas/cross-check.ts';

const root = fileURLToPath(new URL('..', import.meta.url));
const docsDir = join(root, 'src/content/docs');

const errors: string[] = [];
const pages: PageRecord[] = [];
for (const path of listPages(docsDir)) {
  const file = relative(root, path);
  const text = readFileSync(path, 'utf8');
  errors.push(...findUnlabelledCode(file, text));
  const result = parsePageFile(file, text);
  if ('errors' in result) errors.push(...result.errors);
  else pages.push(result.page);
}
const planned = new Set(
  parseCurriculum(readFileSync(join(root, 'docs/curriculum.md'), 'utf8')).map((p) => p.id),
);
errors.push(...crossCheck(pages, planned));

if (errors.length > 0) {
  console.error(`Content check failed (${errors.length} problem(s)):`);
  for (const error of errors) console.error(`  - ${error}`);
  process.exit(1);
}
console.log(`Content check passed: ${pages.length} page(s).`);
