// Lists content pages under src/content/docs (files starting with "_" are skipped).
import { readdirSync } from 'node:fs';
import { join } from 'node:path';

export function listPages(dir: string): string[] {
  return readdirSync(dir, { withFileTypes: true }).flatMap((entry) => {
    const path = join(dir, entry.name);
    if (entry.isDirectory()) return listPages(path);
    return /\.mdx?$/.test(entry.name) && !entry.name.startsWith('_') ? [path] : [];
  });
}
