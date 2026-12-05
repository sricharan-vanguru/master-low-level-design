// Curriculum coverage: compares page IDs and routes in docs/curriculum.md
// with the content files. Pure functions (tests/coverage.test.ts).

export interface CurriculumPage {
  id: string;
  title: string;
  route: string;
}

export interface ContentPage {
  file: string;
  pageId: string;
  route: string;
  fixture: boolean;
}

/** Reads "### ID — Title" headings and the following "- Route `/…/`" line. */
export function parseCurriculum(markdown: string): CurriculumPage[] {
  const pages: CurriculumPage[] = [];
  const lines = markdown.split(/\r?\n/);
  lines.forEach((line, i) => {
    const heading = /^### ([A-Z]{2,3}-\d{2}) — (.+)$/.exec(line);
    if (!heading) return;
    const routeLine = lines.slice(i + 1, i + 4).find((l) => l.startsWith('- Route '));
    const route = routeLine ? /`([^`]+)`/.exec(routeLine)?.[1] : undefined;
    pages.push({ id: heading[1]!, title: heading[2]!, route: route ?? '' });
  });
  return pages;
}

/** Route for a file path relative to src/content/docs: "cpp/raii.mdx" → "/cpp/raii/". */
export function routeForFile(relativePath: string): string {
  const withoutExt = relativePath.replace(/\\/g, '/').replace(/\.mdx?$/, '');
  const slug = withoutExt.replace(/(^|\/)index$/, '');
  return slug === '' ? '/' : `/${slug}/`;
}

export interface CoverageResult {
  errors: string[];
  /** Per ID prefix (ORI, CPP, …): published and planned counts. */
  bySection: Map<string, { published: number; planned: number }>;
  missing: CurriculumPage[];
}

export function checkCoverage(
  curriculum: CurriculumPage[],
  content: ContentPage[],
): CoverageResult {
  const errors: string[] = [];
  const planned = new Map<string, CurriculumPage>();
  for (const page of curriculum) {
    if (planned.has(page.id)) errors.push(`curriculum lists ${page.id} more than once`);
    if (!page.route) errors.push(`curriculum entry ${page.id} has no route`);
    planned.set(page.id, page);
  }
  const published = new Set<string>();
  for (const page of content) {
    if (page.fixture) continue;
    const plan = planned.get(page.pageId);
    if (!plan) {
      errors.push(`${page.file}: ${page.pageId} is not in docs/curriculum.md`);
      continue;
    }
    if (published.has(page.pageId))
      errors.push(`${page.file}: ${page.pageId} has more than one file`);
    published.add(page.pageId);
    if (plan.route && plan.route !== page.route) {
      errors.push(`${page.file}: route ${page.route} differs from curriculum route ${plan.route}`);
    }
  }
  const bySection = new Map<string, { published: number; planned: number }>();
  for (const page of curriculum) {
    const prefix = page.id.split('-')[0]!;
    const counts = bySection.get(prefix) ?? { published: 0, planned: 0 };
    counts.planned += 1;
    if (published.has(page.id)) counts.published += 1;
    bySection.set(prefix, counts);
  }
  const missing = curriculum.filter((p) => !published.has(p.id));
  return { errors, bySection, missing };
}
