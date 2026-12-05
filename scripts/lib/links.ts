// Internal link and anchor checking for built HTML. Pure functions over a
// map of site path → HTML, so they can be unit-tested (tests/links.test.ts).

export interface LinkProblem {
  page: string;
  href: string;
  problem: string;
}

/** IDs defined in a page (id="…" and legacy name="…"). */
export function collectIds(html: string): Set<string> {
  const ids = new Set<string>();
  for (const m of html.matchAll(/\s(?:id|name)="([^"]+)"/g)) ids.add(m[1]!);
  return ids;
}

/** href/src values of links and resources, ignoring inline scripts and templates. */
export function collectLinks(html: string): string[] {
  const stripped = html.replace(/<script\b[\s\S]*?<\/script>/g, '');
  return [...stripped.matchAll(/\s(?:href|src)="([^"]*)"/g)].map((m) => decodeEntities(m[1]!));
}

function decodeEntities(value: string): string {
  return value.replace(/&amp;/g, '&').replace(/&#38;/g, '&');
}

const external = /^(?:[a-z][a-z0-9+.-]*:|\/\/)/i;

/**
 * Checks every internal link on every page. `pages` maps a site path such as
 * "/about/" to its HTML; `assets` holds other files such as "/_astro/x.js".
 */
export function checkLinks(
  pages: Map<string, string>,
  assets: Set<string>,
  base = '/',
): LinkProblem[] {
  const problems: LinkProblem[] = [];
  const idCache = new Map<string, Set<string>>();
  const idsOf = (path: string) => {
    if (!idCache.has(path)) idCache.set(path, collectIds(pages.get(path) ?? ''));
    return idCache.get(path)!;
  };
  for (const [page, html] of pages) {
    for (const href of collectLinks(html)) {
      if (href === '' || external.test(href)) continue;
      // Pages are served under the base, so resolve relative links from there.
      const url = new URL(href, `http://site${base}${page.slice(1)}`);
      let path = decodeURIComponent(url.pathname);
      if (!path.startsWith(base)) {
        problems.push({ page, href, problem: `outside the site base ${base}` });
        continue;
      }
      path = `/${path.slice(base.length)}`.replace(/^\/+/, '/');
      const target = pages.has(path) ? path : pages.has(`${path}/`) ? `${path}/` : undefined;
      if (!target) {
        if (!assets.has(path)) problems.push({ page, href, problem: 'target not found' });
        continue;
      }
      const anchor = decodeURIComponent(url.hash.slice(1));
      if (anchor && anchor !== '_top' && !idsOf(target).has(anchor)) {
        problems.push({ page, href, problem: `anchor #${anchor} not found in ${target}` });
      }
    }
  }
  return problems;
}
