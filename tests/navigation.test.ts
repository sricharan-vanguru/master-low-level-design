import { describe, expect, it } from 'vitest';
import {
  breadcrumbs,
  buildGroups,
  flatten,
  prevNext,
  resolvePages,
  type NavOptions,
  type NavPage,
} from '../src/lib/navigation.ts';

const page = (slug: string, pageId: string, section: string, extra: Partial<NavPage> = {}) => ({
  slug,
  pageId,
  section,
  title: `Title ${pageId}`,
  ...extra,
});

const pages: NavPage[] = [
  page('index', 'SUP-00', 'support'),
  page('glossary', 'SUP-01', 'support'),
  page('cpp/raii', 'CPP-06', 'cpp'),
  page('cpp/classes', 'CPP-01', 'cpp'),
  page('orientation', 'ORI-01', 'orientation'),
  page('orientation/roadmap', 'ORI-04', 'orientation', { draft: true }),
  page('cpp/hidden', 'CPP-09', 'cpp', { hidden: true }),
  page('cpp/first', 'CPP-16', 'cpp', { order: 0, label: 'Short label' }),
  page('dev/fixture', 'DEV-01', 'dev', { draft: true }),
];

const prod: NavOptions = { includeDrafts: false, href: (s) => `/${s}/` };
const dev: NavOptions = { ...prod, includeDrafts: true };

describe('buildGroups', () => {
  it('orders sections by reading order and pages by sidebar.order, then page ID', () => {
    const groups = buildGroups(pages, prod);
    expect(groups.map((g) => g.section)).toEqual(['orientation', 'cpp', 'support']);
    expect(groups[1]!.links.map((l) => l.pageId)).toEqual(['CPP-16', 'CPP-01', 'CPP-06']);
    expect(groups[1]!.links[0]!.label).toBe('Short label');
  });

  it('omits the home page, hidden pages, drafts, and dev sections in production', () => {
    const ids = flatten(buildGroups(pages, prod)).map((l) => l.pageId);
    expect(ids).not.toContain('SUP-00');
    expect(ids).not.toContain('CPP-09');
    expect(ids).not.toContain('ORI-04');
    expect(ids).not.toContain('DEV-01');
  });

  it('includes drafts and dev fixtures in the dev server', () => {
    const ids = flatten(buildGroups(pages, dev)).map((l) => l.pageId);
    expect(ids).toContain('ORI-04');
    expect(ids).toContain('DEV-01');
  });

  it('omits sections without visible pages', () => {
    const groups = buildGroups([page('dev/fixture', 'DEV-01', 'dev', { draft: true })], prod);
    expect(groups).toEqual([]);
  });
});

describe('prevNext', () => {
  const groups = buildGroups(pages, prod);
  it('crosses section boundaries in reading order', () => {
    const { prev, next } = prevNext(groups, 'CPP-16');
    expect(prev?.pageId).toBe('ORI-01');
    expect(next?.pageId).toBe('CPP-01');
  });
  it('has no previous link on the first page and no next link on the last', () => {
    expect(prevNext(groups, 'ORI-01').prev).toBeUndefined();
    expect(prevNext(groups, 'SUP-01').next).toBeUndefined();
  });
  it('returns nothing for pages outside the sidebar', () => {
    expect(prevNext(groups, 'SUP-00')).toEqual({ prev: undefined, next: undefined });
  });
});

describe('breadcrumbs', () => {
  const groups = buildGroups(pages, prod);
  it('links home and the first page of the section', () => {
    const crumbs = breadcrumbs(
      groups,
      pages.find((p) => p.pageId === 'CPP-06')!,
      '/',
    );
    expect(crumbs).toEqual([
      { label: 'Home', href: '/' },
      { label: 'C++ foundations', href: '/cpp/first/' },
      { label: 'Title CPP-06' },
    ]);
  });
  it('does not link the section to the current page', () => {
    const crumbs = breadcrumbs(
      groups,
      pages.find((p) => p.pageId === 'ORI-01')!,
      '/',
    );
    expect(crumbs[1]).toEqual({ label: 'Orientation' });
  });
  it('is empty on the home page', () => {
    expect(breadcrumbs(groups, pages[0]!, '/')).toEqual([]);
  });
});

describe('resolvePages', () => {
  it('links visible pages and lists drafts and unknown IDs as unavailable', () => {
    const result = resolvePages(['CPP-01', 'ORI-04', 'PAT-99'], pages, prod);
    expect(result.links.map((l) => l.href)).toEqual(['/cpp/classes/']);
    expect(result.unavailable).toEqual(['ORI-04', 'PAT-99']);
  });
  it('handles an empty list', () => {
    expect(resolvePages([], pages, prod)).toEqual({ links: [], unavailable: [] });
  });
});
