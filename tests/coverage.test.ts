import { readFileSync } from 'node:fs';
import { describe, expect, it } from 'vitest';
import { checkCoverage, parseCurriculum, routeForFile } from '../scripts/lib/coverage.ts';
import { glossary } from '../src/data/glossary.ts';

const markdown = [
  '### CPP-01 — Classes',
  '',
  '- Route `/cpp/classes-and-access/` · B',
  '### CPP-02 — Lifetime',
  '- Route `/cpp/constructors-and-lifetime/` · B',
].join('\n');

describe('curriculum coverage', () => {
  const curriculum = parseCurriculum(markdown);

  it('parses IDs, titles, and routes', () => {
    expect(curriculum).toEqual([
      { id: 'CPP-01', title: 'Classes', route: '/cpp/classes-and-access/' },
      { id: 'CPP-02', title: 'Lifetime', route: '/cpp/constructors-and-lifetime/' },
    ]);
  });

  it('derives routes from file paths', () => {
    expect(routeForFile('index.mdx')).toBe('/');
    expect(routeForFile('orientation/index.mdx')).toBe('/orientation/');
    expect(routeForFile('cpp/raii.md')).toBe('/cpp/raii/');
  });

  it('reports unknown IDs, route mismatches, and duplicates; ignores fixtures', () => {
    const result = checkCoverage(curriculum, [
      { file: 'a.mdx', pageId: 'CPP-01', route: '/cpp/classes-and-access/', fixture: false },
      { file: 'b.mdx', pageId: 'CPP-01', route: '/cpp/classes-and-access/', fixture: false },
      { file: 'c.mdx', pageId: 'CPP-02', route: '/cpp/wrong/', fixture: false },
      { file: 'd.mdx', pageId: 'PAT-99', route: '/x/', fixture: false },
      { file: 'e.mdx', pageId: 'DEV-01', route: '/dev/e/', fixture: true },
    ]);
    expect(result.errors).toEqual([
      'b.mdx: CPP-01 has more than one file',
      'c.mdx: route /cpp/wrong/ differs from curriculum route /cpp/constructors-and-lifetime/',
      'd.mdx: PAT-99 is not in docs/curriculum.md',
    ]);
    expect(result.bySection.get('CPP')).toEqual({ published: 2, planned: 2 });
  });
});

describe('glossary data', () => {
  const planned = new Set(
    parseCurriculum(readFileSync(new URL('../docs/curriculum.md', import.meta.url), 'utf8')).map(
      (p) => p.id,
    ),
  );
  const ids = glossary.map((e) => e.id);

  it('has unique kebab-case IDs', () => {
    expect(new Set(ids).size).toBe(ids.length);
    for (const id of ids) expect(id).toMatch(/^[a-z][a-z0-9-]*$/);
  });
  it('links only to existing entries and curriculum pages', () => {
    for (const entry of glossary) {
      for (const related of entry.related ?? [])
        expect(ids, `${entry.id} → ${related}`).toContain(related);
      if (entry.definedIn)
        expect(planned.has(entry.definedIn), `${entry.id} → ${entry.definedIn}`).toBe(true);
    }
  });
});
