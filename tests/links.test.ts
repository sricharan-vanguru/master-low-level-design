import { describe, expect, it } from 'vitest';
import { checkLinks, collectIds, collectLinks } from '../scripts/lib/links.ts';

describe('link checker', () => {
  const pages = new Map([
    [
      '/',
      '<a href="about/">About</a><a href="/glossary/#raii">RAII</a><a href="https://example.com/">x</a>',
    ],
    [
      '/about/',
      '<h2 id="sources">S</h2><a href="#sources">s</a><a href="../missing/">m</a><a href="#nope">n</a>',
    ],
    ['/glossary/', '<dt id="raii">RAII</dt><img src="/_astro/logo.svg">'],
  ]);
  const assets = new Set(['/_astro/logo.svg']);

  it('collects ids and links but ignores inline scripts', () => {
    expect(collectIds('<p id="a"></p><a name="b"></a>')).toEqual(new Set(['a', 'b']));
    expect(collectLinks('<a href="x">x</a><script>const s = \' href="y"\';</script>')).toEqual([
      'x',
    ]);
  });

  it('reports missing targets and anchors, and ignores external links', () => {
    const problems = checkLinks(pages, assets).map((p) => `${p.page} ${p.href} ${p.problem}`);
    expect(problems).toEqual([
      '/about/ ../missing/ target not found',
      '/about/ #nope anchor #nope not found in /about/',
    ]);
  });

  it('flags absolute links that ignore the site base', () => {
    const problems = checkLinks(new Map([['/', '<a href="/glossary/">g</a>']]), new Set(), '/lld/');
    expect(problems[0]?.problem).toMatch(/outside the site base/);
  });
});
