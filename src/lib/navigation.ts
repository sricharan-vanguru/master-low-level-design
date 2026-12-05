// Navigation derived from page metadata only: sidebar groups, flat reading
// order, previous/next, breadcrumbs, and prerequisite links. Pure functions
// so they can be unit-tested without Astro (tests/navigation.test.ts).
import { sectionInfo, sectionList } from '../data/sections.ts';

export interface NavPage {
  /** Content entry ID (slug), e.g. "cpp/raii" or "index". */
  slug: string;
  pageId: string;
  section: string;
  title: string;
  /** Sidebar label override (frontmatter `sidebar.label`). */
  label?: string;
  /** Sidebar order override (frontmatter `sidebar.order`). */
  order?: number;
  /** Hidden from the sidebar (frontmatter `sidebar.hidden`). */
  hidden?: boolean;
  draft?: boolean;
  difficulty?: string;
}

export interface NavLink {
  pageId: string;
  label: string;
  href: string;
}

export interface NavGroup {
  section: string;
  label: string;
  links: NavLink[];
}

export interface NavOptions {
  /** Include draft pages and dev-only sections (dev server). */
  includeDrafts: boolean;
  /** Turns a slug into a URL including the site base. */
  href: (slug: string) => string;
}

/** Home page slug; reachable through the site title, not listed in the sidebar. */
export const HOME_SLUG = 'index';

/** Numeric part of a page ID: "CPP-07" → 7. */
function idNumber(pageId: string): number {
  return Number(pageId.split('-')[1] ?? 0);
}

function compare(a: NavPage, b: NavPage): number {
  const orderA = a.order ?? idNumber(a.pageId);
  const orderB = b.order ?? idNumber(b.pageId);
  return orderA - orderB || a.pageId.localeCompare(b.pageId);
}

export function isVisible(page: NavPage, options: NavOptions): boolean {
  if (page.draft && !options.includeDrafts) return false;
  if (sectionInfo(page.section)?.devOnly && !options.includeDrafts) return false;
  return true;
}

/**
 * Builds sidebar groups in section reading order. Sections without visible
 * pages are omitted, so readers never see empty groups.
 */
export function buildGroups(pages: NavPage[], options: NavOptions): NavGroup[] {
  const groups: NavGroup[] = [];
  for (const section of sectionList) {
    const links = pages
      .filter((p) => p.section === section.id && p.slug !== HOME_SLUG && !p.hidden)
      .filter((p) => isVisible(p, options))
      .sort(compare)
      .map((p) => ({ pageId: p.pageId, label: p.label ?? p.title, href: options.href(p.slug) }));
    if (links.length > 0) groups.push({ section: section.id, label: section.label, links });
  }
  return groups;
}

export function flatten(groups: NavGroup[]): NavLink[] {
  return groups.flatMap((g) => g.links);
}

export function prevNext(
  groups: NavGroup[],
  pageId: string,
): { prev: NavLink | undefined; next: NavLink | undefined } {
  const links = flatten(groups);
  const index = links.findIndex((l) => l.pageId === pageId);
  if (index === -1) return { prev: undefined, next: undefined };
  return { prev: links[index - 1], next: links[index + 1] };
}

export interface Crumb {
  label: string;
  href?: string;
}

/** Home › Section › Page. The section crumb links to its first page. */
export function breadcrumbs(groups: NavGroup[], page: NavPage, homeHref: string): Crumb[] {
  if (page.slug === HOME_SLUG) return [];
  const crumbs: Crumb[] = [{ label: 'Home', href: homeHref }];
  const group = groups.find((g) => g.section === page.section);
  const first = group?.links[0];
  if (group && first && first.pageId !== page.pageId) {
    crumbs.push({ label: group.label, href: first.href });
  } else {
    crumbs.push({ label: sectionInfo(page.section)?.label ?? page.section });
  }
  crumbs.push({ label: page.title });
  return crumbs;
}

/**
 * Resolves prerequisite page IDs to links. IDs of pages that are not visible
 * (draft in production) are returned separately so they render as plain text
 * instead of broken links. The content check rejects IDs that do not exist.
 */
export function resolvePages(
  ids: string[],
  pages: NavPage[],
  options: NavOptions,
): { links: (NavLink & { difficulty?: string })[]; unavailable: string[] } {
  const links: (NavLink & { difficulty?: string })[] = [];
  const unavailable: string[] = [];
  for (const id of ids) {
    const page = pages.find((p) => p.pageId === id);
    if (page && isVisible(page, options)) {
      links.push({
        pageId: id,
        label: page.title,
        href: options.href(page.slug),
        difficulty: page.difficulty,
      });
    } else {
      unavailable.push(id);
    }
  }
  return { links, unavailable };
}
