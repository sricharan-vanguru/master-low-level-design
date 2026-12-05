import type { PageMetadata } from './page';

// Rules that need more than one page (or more than one field) at a time.
// Used by scripts/check-content.ts and the unit tests.

export interface PageRecord {
  file: string;
  draft: boolean;
  meta: PageMetadata;
}

/**
 * `planned` holds curriculum page IDs (docs/curriculum.md). `related` may
 * name a planned page that is not written yet; `prerequisites` must exist.
 */
export function crossCheck(
  pages: PageRecord[],
  planned: ReadonlySet<string> = new Set(),
): string[] {
  const errors: string[] = [];
  const byId = new Map<string, PageRecord>();

  for (const page of pages) {
    const existing = byId.get(page.meta.pageId);
    if (existing) {
      errors.push(`${page.file}: duplicate pageId ${page.meta.pageId} (also in ${existing.file})`);
    } else {
      byId.set(page.meta.pageId, page);
    }
  }

  for (const { file, draft, meta } of pages) {
    for (const field of ['prerequisites', 'related'] as const) {
      for (const id of meta[field]) {
        const known = byId.has(id) || (field === 'related' && planned.has(id));
        if (!known) errors.push(`${file}: ${field} references unknown page ${id}`);
        if (id === meta.pageId) errors.push(`${file}: ${field} references itself`);
      }
    }
    if (meta.fixture && !(meta.section === 'dev' && draft)) {
      errors.push(`${file}: fixture pages must use section "dev" and draft: true`);
    }
    if (meta.section === 'dev' && !meta.fixture) {
      errors.push(`${file}: section "dev" is reserved for fixture pages`);
    }
    if (
      meta.contentStatus === 'complete' &&
      (meta.reviewStatus !== 'reviewed' || !['n/a', 'validated'].includes(meta.cppStatus))
    ) {
      errors.push(
        `${file}: contentStatus "complete" requires reviewStatus "reviewed" and cppStatus "validated" or "n/a"`,
      );
    }
  }
  return errors;
}
