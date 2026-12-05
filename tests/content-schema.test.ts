import { describe, expect, it } from 'vitest';
import { parsePageFile } from '../scripts/lib/frontmatter.ts';
import { crossCheck, type PageRecord } from '../src/schemas/cross-check.ts';

const valid = {
  pageId: 'CPP-05',
  section: 'cpp',
  difficulty: 'beginner',
  contentStatus: 'draft',
  reviewStatus: 'not-reviewed',
  cppStatus: 'not-validated',
  provenance: { sources: [] },
};

function page(fields: Record<string, unknown>): string {
  return `---\n${JSON.stringify({ title: 'T', ...fields })}\n---\nBody\n`;
}

function parseOk(fields: Record<string, unknown>, file = 'x.mdx'): PageRecord {
  const result = parsePageFile(file, page(fields));
  if ('errors' in result) throw new Error(result.errors.join('\n'));
  return result.page;
}

describe('page metadata schema', () => {
  it('accepts valid metadata and applies defaults', () => {
    const { meta } = parseOk(valid);
    expect(meta.prerequisites).toEqual([]);
    expect(meta.fixture).toBe(false);
  });

  it.each([
    ['malformed pageId', { pageId: 'cpp-5' }],
    ['unknown section prefix', { pageId: 'XYZ-01' }],
    ['unknown section', { section: 'misc' }],
    ['invalid difficulty', { difficulty: 'expert' }],
    ['invalid contentStatus', { contentStatus: 'done' }],
    ['invalid cppStatus', { cppStatus: 'yes' }],
    ['malformed prerequisite id', { prerequisites: ['CPP-1'] }],
    ['missing provenance', { provenance: undefined }],
    ['source without title', { provenance: { sources: [{ url: 'https://example.com' }] } }],
    ['source with invalid url', { provenance: { sources: [{ title: 'A', url: 'not a url' }] } }],
  ])('rejects %s', (_label, override) => {
    const result = parsePageFile('bad.mdx', page({ ...valid, ...override }));
    expect('errors' in result).toBe(true);
  });

  it('rejects a page without frontmatter', () => {
    expect('errors' in parsePageFile('bad.mdx', 'no frontmatter')).toBe(true);
  });
});

describe('cross-page checks', () => {
  it('passes for consistent pages', () => {
    const a = parseOk(valid, 'a.mdx');
    const b = parseOk({ ...valid, pageId: 'CPP-06', prerequisites: ['CPP-05'] }, 'b.mdx');
    expect(crossCheck([a, b])).toEqual([]);
  });

  it('rejects duplicate page ids', () => {
    expect(crossCheck([parseOk(valid, 'a.mdx'), parseOk(valid, 'b.mdx')])).toHaveLength(1);
  });

  it('rejects unknown and self references', () => {
    const errors = crossCheck([parseOk({ ...valid, related: ['CPP-05', 'MOD-01'] })]);
    expect(errors).toHaveLength(2);
  });

  it('allows related links to planned pages but not planned prerequisites', () => {
    const planned = new Set(['ARC-01']);
    expect(crossCheck([parseOk({ ...valid, related: ['ARC-01'] })], planned)).toEqual([]);
    expect(crossCheck([parseOk({ ...valid, prerequisites: ['ARC-01'] })], planned)).toHaveLength(1);
  });

  it('rejects "complete" pages that are not reviewed and validated', () => {
    const errors = crossCheck([parseOk({ ...valid, contentStatus: 'complete' })]);
    expect(errors).toHaveLength(1);
  });

  it('rejects fixtures outside the dev section or not marked draft', () => {
    expect(crossCheck([parseOk({ ...valid, fixture: true })])).toHaveLength(1);
    expect(crossCheck([parseOk({ ...valid, section: 'dev', fixture: true })])).toHaveLength(1);
    expect(crossCheck([parseOk({ ...valid, section: 'dev', fixture: true, draft: true })])).toEqual(
      [],
    );
  });

  it('rejects non-fixture pages in the dev section', () => {
    expect(crossCheck([parseOk({ ...valid, section: 'dev' })])).toHaveLength(1);
  });
});
