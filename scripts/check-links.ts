// Checks internal links and anchors in the production build (dist/).
// Run after `npm run build`: npm run test:links
import { existsSync, readdirSync, readFileSync, statSync } from 'node:fs';
import { join, relative, sep } from 'node:path';
import { fileURLToPath } from 'node:url';
import { checkLinks } from './lib/links.ts';

const dist = fileURLToPath(new URL('../dist/', import.meta.url));
if (!existsSync(dist)) {
  console.error('dist/ not found. Run `npm run build` first.');
  process.exit(1);
}
const base = (process.env.SITE_BASE ?? '/').replace(/\/?$/, '/');

const pages = new Map<string, string>();
const assets = new Set<string>();
function walk(dir: string): void {
  for (const name of readdirSync(dir)) {
    const full = join(dir, name);
    if (statSync(full).isDirectory()) {
      walk(full);
      continue;
    }
    const path = `/${relative(dist, full).split(sep).join('/')}`;
    assets.add(path);
    if (name.endsWith('.html')) {
      const sitePath = path.endsWith('/index.html') ? path.slice(0, -'index.html'.length) : path;
      pages.set(sitePath, readFileSync(full, 'utf8'));
    }
  }
}
walk(dist);

const problems = checkLinks(pages, assets, base);
for (const p of problems) console.error(`${p.page}: ${p.href} — ${p.problem}`);
console.log(`Checked ${pages.size} pages; ${problems.length} broken link(s).`);
if (problems.length > 0) process.exit(1);
