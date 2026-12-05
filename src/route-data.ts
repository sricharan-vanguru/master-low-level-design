// Replaces Starlight's config-based sidebar and previous/next links with
// navigation generated from page frontmatter (section, pageId,
// sidebar.order). See src/lib/navigation.ts.
import { defineRouteMiddleware, type StarlightRouteData } from '@astrojs/starlight/route-data';
import { buildGroups, prevNext, type NavLink } from './lib/navigation.ts';
import { loadNavPages, navOptions } from './lib/pages.ts';

type SidebarEntry = StarlightRouteData['sidebar'][number];
type SidebarLink = Extract<SidebarEntry, { type: 'link' }>;

function toLink(link: NavLink, currentPageId: string): SidebarLink {
  return {
    type: 'link',
    label: link.label,
    href: link.href,
    isCurrent: link.pageId === currentPageId,
    badge: undefined,
    attrs: {},
  };
}

export const onRequest = defineRouteMiddleware(async (context) => {
  const route = context.locals.starlightRoute;
  const pages = await loadNavPages();
  const groups = buildGroups(pages, navOptions);
  const currentId = route.entry.data.pageId;

  route.sidebar = groups.map((group): SidebarEntry => ({
    type: 'group',
    label: group.label,
    collapsed: !group.links.some((l) => l.pageId === currentId),
    badge: undefined,
    entries: group.links.map((l) => toLink(l, currentId)),
  }));

  const { prev, next } = prevNext(groups, currentId);
  route.pagination = {
    prev: route.entry.data.prev === false || !prev ? undefined : toLink(prev, currentId),
    next: route.entry.data.next === false || !next ? undefined : toLink(next, currentId),
  };
});
