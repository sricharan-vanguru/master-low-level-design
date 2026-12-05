// Markdown plugin (for Astro's Sätteri processor): prefixes the site
// base (SITE_BASE) to root-relative Markdown links such as
// [RAII](/cpp/raii/), so pages written with site-root paths still work
// when the site is hosted under a sub-path. Links that already start
// with the base, protocol-relative links ("//host"), and external or
// in-page links are left alone.

interface UrlNode {
  readonly url: string;
}

interface VisitorContext {
  setProperty(node: UrlNode, key: 'url', value: string): void;
}

export function prefixBase(url: string, base: string): string {
  if (!url.startsWith('/') || url.startsWith('//')) return url;
  const trimmedBase = base.replace(/\/+$/, '');
  if (trimmedBase === '') return url;
  if (url === trimmedBase || url.startsWith(`${trimmedBase}/`)) return url;
  return `${trimmedBase}${url}`;
}

export function baseLinksPlugin(base: string) {
  const rewrite = (node: UrlNode, context: VisitorContext) => {
    const url = prefixBase(node.url, base);
    if (url !== node.url) context.setProperty(node, 'url', url);
  };
  return { name: 'lld-base-links', link: rewrite, definition: rewrite };
}
