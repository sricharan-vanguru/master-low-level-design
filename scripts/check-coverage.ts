// Reports curriculum coverage and fails on mismatches: content pages whose
// ID is not in docs/curriculum.md, duplicate files, or routes that differ
// from the curriculum. Unwritten pages are reported, not errors.
// Run: npm run test:coverage   (add --list to print unwritten pages)
import { readFileSync } from 'node:fs';
import { join, relative } from 'node:path';
import { fileURLToPath } from 'node:url';
import { listPages } from './lib/content-files.ts';
import { checkCoverage, parseCurriculum, routeForFile, type ContentPage } from './lib/coverage.ts';
import { parsePageFile } from './lib/frontmatter.ts';

const root = fileURLToPath(new URL('..', import.meta.url));
const docsDir = join(root, 'src/content/docs');
const curriculum = parseCurriculum(readFileSync(join(root, 'docs/curriculum.md'), 'utf8'));

const content: ContentPage[] = [];
const errors: string[] = [];
for (const path of listPages(docsDir)) {
  const file = relative(root, path);
  const result = parsePageFile(file, readFileSync(path, 'utf8'));
  if ('errors' in result) {
    errors.push(...result.errors);
    continue;
  }
  const { meta } = result.page;
  content.push({
    file,
    pageId: meta.pageId,
    route: routeForFile(relative(docsDir, path)),
    fixture: meta.fixture,
  });
}

const result = checkCoverage(curriculum, content);
errors.push(...result.errors);

console.log('Section  published / planned');
for (const [prefix, { published, planned }] of result.bySection) {
  console.log(`${prefix.padEnd(8)} ${String(published).padStart(3)} / ${planned}`);
}
const total = curriculum.length;
console.log(`Total    ${String(total - result.missing.length).padStart(3)} / ${total}`);
if (process.argv.includes('--list')) {
  for (const page of result.missing) console.log(`  not written: ${page.id} ${page.title}`);
}
if (errors.length > 0) {
  console.error(`\nCoverage check failed (${errors.length} problem(s)):`);
  for (const error of errors) console.error(`  - ${error}`);
  process.exit(1);
}
console.log('Coverage check passed (no mismatches).');
