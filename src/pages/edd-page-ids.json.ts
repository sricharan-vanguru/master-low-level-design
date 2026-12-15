// Page ID → URL path for every published lesson, e.g. { "MD-04": "/modeling/class-diagrams/" }.
// edd-account.js (the shared sign-in and progress sync) uses it to turn this site's reader state, which is keyed by
// page ID, into the paths the account stores.
import { loadNavPages } from '../lib/pages.ts';
import { slugHref } from '../lib/url.ts';

export async function GET() {
  const pages = await loadNavPages();
  const map: Record<string, string> = {};
  for (const p of pages) if (p.pageId && !p.draft) map[p.pageId] = slugHref(p.slug);
  return new Response(JSON.stringify(map), { headers: { 'Content-Type': 'application/json' } });
}
