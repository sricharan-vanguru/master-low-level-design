// @ts-check
import { defineConfig } from 'astro/config';
import starlight from '@astrojs/starlight';
import { satteri } from '@astrojs/markdown-satteri';
import { baseLinksPlugin } from './src/lib/markdown-base-links.ts';
import { LAYOUT_INIT_SCRIPT } from './src/scripts/layout.ts';

const base = process.env.SITE_BASE ?? '/';

// SITE_URL / SITE_BASE allow hosting under a sub-path (e.g. GitHub Pages).
export default defineConfig({
  site: process.env.SITE_URL ?? 'https://lld.engineeringdeepdive.com',
  base,
  // Root-relative Markdown links in pages get the base added at build time.
  markdown: { processor: satteri({ mdastPlugins: [baseLinksPlugin(base)] }) },
  // Mermaid's main chunk is about 660 kB and is loaded only on pages with a
  // diagram (src/scripts/diagrams.ts), so the 500 kB default warning is
  // expected there. The limit is raised just above it so any other large
  // chunk, or a much larger Mermaid, still warns (P10-T-06).
  vite: { build: { chunkSizeWarningLimit: 700 } },
  integrations: [
    starlight({
      title: 'C++ Low-Level Design',
      description:
        'Learn to move from an ambiguous problem statement to a justified, testable C++ design.',
      customCss: ['./src/styles/fonts.css', './src/styles/edd-theme.css', './src/styles/edd-starlight-theme.css', './src/styles/edd-header.css', './src/styles/edd-starlight-header.css', './src/styles/tokens.css', './src/styles/reader.css', './src/styles/layout.css', './src/styles/edd-switch.css', './src/styles/edd-starlight.css'],
      // Applies the reader's saved sidebar widths before the first paint.
      head: [
        { tag: 'meta', attrs: { property: 'og:image', content: 'https://lld.engineeringdeepdive.com/og.png?v=2' } },
        { tag: 'meta', attrs: { property: 'og:image:width', content: '1200' } },
        { tag: 'meta', attrs: { property: 'og:image:height', content: '630' } },
        { tag: 'meta', attrs: { property: 'og:image:alt', content: 'C++ Low-Level Design · Engineering Deep Dive' } },
        { tag: 'meta', attrs: { name: 'twitter:image', content: 'https://lld.engineeringdeepdive.com/og.png?v=2' } },
        { tag: 'meta', attrs: { name: 'theme-color', content: '#1f1e1d' } },
        { tag: 'script', content: LAYOUT_INIT_SCRIPT },
        // edd-account.js: optional sign-in and synced progress (hub/switcher/); keeps lld:reader-state:v1 in step with the account.
        { tag: 'script', attrs: { src: `${base.replace(/\/?$/, '/')}edd-account.js`, 'data-site': 'lld', defer: true } },
        // Ask AI chat widget (served by api.engineeringdeepdive.com; on preview copies it talks to the preview backend).
        { tag: 'script', attrs: { src: 'https://api.engineeringdeepdive.com/widget.js', defer: true } },
      ],
      // The sidebar and previous/next links are generated from page
      // frontmatter by this middleware; no hand-maintained navigation list.
      sidebar: [],
      routeMiddleware: './src/route-data.ts',
      components: {
        Header: './src/components/Header.astro',
        SiteTitle: './src/components/SiteTitle.astro',
        PageTitle: './src/components/PageTitle.astro',
        Search: './src/components/Search.astro',
        // Shared Engineering Deep Dive theme script and theme button (hub/switcher/).
        ThemeProvider: './src/components/EddThemeProvider.astro',
        ThemeSelect: './src/components/EddThemeSelect.astro',
        // Article rating under each page (hub/switcher/starlight/Footer.astro).
        Footer: './src/components/EddFooter.astro',
      },
      // Same Shiki themes as System Design; background, border and radius come from edd-starlight-theme.css.
      expressiveCode: { themes: ['github-dark', 'github-light'] },
      pagefind: {
        // Keep C++ tokens such as `C++`, `unique_ptr`, and `operator==` searchable.
        index: { includeCharacters: '+_=:<>' },
      },
    }),
  ],
});
