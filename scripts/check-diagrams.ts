// Parses every diagram's Mermaid source in the production build with
// Mermaid's own parser, so syntax errors fail the build checks instead of
// showing "could not draw" to readers. Run after `npm run build`.
// Run: npm run test:diagrams
import { readdirSync, readFileSync, statSync } from 'node:fs';
import { join, relative } from 'node:path';
import { fileURLToPath } from 'node:url';
import DOMPurify from 'dompurify';
import mermaid from 'mermaid';

// Mermaid sanitizes labels with DOMPurify, which needs a DOM. Parsing only
// checks syntax, so a pass-through stub is enough here (never in the site).
const purify = DOMPurify as unknown as Record<string, unknown>;
purify.addHook ??= () => {};
purify.removeHook ??= () => {};
purify.removeAllHooks ??= () => {};
purify.sanitize = (text: unknown) => String(text);

const dist = fileURLToPath(new URL('../dist', import.meta.url));
const sourcePattern =
  /<details class="lld-diagram__source"[^>]*>[\s\S]*?<code[^>]*>([\s\S]*?)<\/code>/g;

function unescapeHtml(text: string): string {
  return text
    .replace(/&lt;/g, '<')
    .replace(/&gt;/g, '>')
    .replace(/&quot;/g, '"')
    .replace(/&#39;|&#x27;/g, "'")
    .replace(/&amp;/g, '&');
}

function htmlFiles(dir: string): string[] {
  return readdirSync(dir).flatMap((name) => {
    const path = join(dir, name);
    if (statSync(path).isDirectory()) return htmlFiles(path);
    return name.endsWith('.html') ? [path] : [];
  });
}

const failures: string[] = [];
let count = 0;
for (const file of htmlFiles(dist)) {
  for (const match of readFileSync(file, 'utf8').matchAll(sourcePattern)) {
    count += 1;
    try {
      await mermaid.parse(unescapeHtml(match[1]!));
    } catch (error) {
      failures.push(`${relative(dist, file)}: ${(error as Error).message.split('\n')[0]}`);
    }
  }
}

if (failures.length > 0) {
  console.error(`Diagram check failed (${failures.length} of ${count}):`);
  for (const failure of failures) console.error(`  - ${failure}`);
  process.exit(1);
}
console.log(`Diagram check passed: ${count} diagram(s) parsed.`);
