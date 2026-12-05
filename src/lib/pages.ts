// Loads navigation records from the docs collection (Astro context only).
import { getCollection } from 'astro:content';
import type { NavOptions, NavPage } from './navigation.ts';
import { slugHref } from './url.ts';

let cache: Promise<NavPage[]> | undefined;

export function loadNavPages(): Promise<NavPage[]> {
  cache ??= getCollection('docs').then((entries) =>
    entries.map((entry) => ({
      slug: entry.id,
      pageId: entry.data.pageId,
      section: entry.data.section,
      title: entry.data.title,
      label: entry.data.sidebar?.label,
      order: entry.data.sidebar?.order,
      hidden: entry.data.sidebar?.hidden,
      draft: entry.data.draft,
      difficulty: entry.data.difficulty,
    })),
  );
  return cache;
}

export const navOptions: NavOptions = {
  includeDrafts: import.meta.env.DEV,
  href: (slug) => slugHref(slug),
};
