// URL helpers that respect the configurable site base (SITE_BASE).

/** Joins the site base and a path: withBase('/glossary/') → '/lld/glossary/'. */
export function withBase(path: string, base: string = import.meta.env.BASE_URL): string {
  const trimmedBase = base.replace(/\/+$/, '');
  const trimmedPath = path.replace(/^\/+/, '');
  return `${trimmedBase}/${trimmedPath}`;
}

/** URL for a content entry slug: 'cpp/raii' → '/cpp/raii/', 'index' → '/'. */
export function slugHref(slug: string, base?: string): string {
  if (slug === 'index' || slug === '') return withBase('/', base);
  return withBase(`/${slug}/`, base);
}
