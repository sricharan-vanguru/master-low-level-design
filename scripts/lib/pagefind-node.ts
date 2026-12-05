// Loads the production Pagefind index from dist/ in Node, so search
// behaviour can be tested on real build output (no browser needed).
import { readFile } from 'node:fs/promises';
import { fileURLToPath } from 'node:url';

export interface SearchHit {
  url: string;
  title: string;
  excerpt: string;
}

export interface NodePagefind {
  search(query: string, filters?: Record<string, string>): Promise<SearchHit[]>;
  filters(): Promise<Record<string, Record<string, number>>>;
}

export async function loadPagefind(distDir: URL): Promise<NodePagefind> {
  const bundle = new URL('pagefind/', distDir);
  const realFetch = globalThis.fetch;
  // Pagefind fetches its index chunks relative to the bundle; serve them from disk.
  globalThis.fetch = async (input: RequestInfo | URL, init?: RequestInit) => {
    const raw = input instanceof Request ? input.url : input.toString();
    const url = new URL(raw, bundle);
    if (url.protocol !== 'file:') return realFetch(input, init);
    const body = await readFile(fileURLToPath(url));
    const type = url.pathname.endsWith('.wasm') ? 'application/wasm' : 'application/octet-stream';
    return new Response(body, { headers: { 'content-type': type } });
  };
  (globalThis as { window?: unknown }).window ??= globalThis;
  const pagefind = await import(new URL('pagefind.js', bundle).href);
  await pagefind.options({ basePath: bundle.href });
  await pagefind.init();
  const root = fileURLToPath(distDir).replace(/\/$/, '');
  return {
    async search(query, filters) {
      const response = await pagefind.search(query, filters ? { filters } : {});
      const data = await Promise.all(
        response.results.slice(0, 10).map((r: { data: () => Promise<unknown> }) => r.data()),
      );
      return (data as { url: string; meta: { title?: string }; excerpt: string }[]).map((d) => ({
        // Pagefind reports e.g. "/file:/…/dist/about/"; reduce it to the site path.
        url: d.url.includes(root) ? d.url.slice(d.url.indexOf(root) + root.length) || '/' : d.url,
        title: d.meta.title ?? '',
        excerpt: d.excerpt,
      }));
    },
    filters: () => pagefind.filters(),
  };
}
