// Planned page titles from docs/curriculum.md, read at build time so that
// links to pages that are not written yet can still show a title.
import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import { parseCurriculum, type CurriculumPage } from '../../scripts/lib/coverage.ts';

let cache: Map<string, CurriculumPage> | undefined;

export function plannedPage(id: string): CurriculumPage | undefined {
  cache ??= new Map(
    parseCurriculum(readFileSync(join(process.cwd(), 'docs/curriculum.md'), 'utf8')).map((p) => [
      p.id,
      p,
    ]),
  );
  return cache.get(id);
}

/** "Title" for a planned page, or the bare ID if the curriculum lacks it. */
export function plannedTitle(id: string): string {
  return plannedPage(id)?.title ?? id;
}
