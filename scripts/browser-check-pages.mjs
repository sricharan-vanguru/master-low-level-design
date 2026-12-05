// Browser check (first written for P10-B1a): every built page — console/page errors, 375px horizontal
// overflow, light/dark theme load, reduced-motion long animations,
// skip link, focus-visible styling sample.
// Optional: needs Playwright + Chromium outside package.json (scripts/lib/playwright.mjs).
// Usage, with `npx astro preview --port 4399` running on the current build:
//   npm run test:browser:pages            (or: node scripts/browser-check-pages.mjs [baseUrl] [distDir])
// BASE_URL and DIST_DIR override the defaults (http://127.0.0.1:4399, ./dist).
// Exits 1 if any page has errors, overflow, a theme problem, long motion or no skip link.
import { readdirSync, statSync } from 'node:fs';
import { join, relative } from 'node:path';
import { baseUrl, loadChromium, projectRoot } from './lib/playwright.mjs';

const chromium = loadChromium();
const base = baseUrl();
const dist = process.env.DIST_DIR ?? process.argv[3] ?? join(projectRoot, 'dist');
const routes = [];
const walk = (d) => {
  for (const n of readdirSync(d)) {
    const p = join(d, n);
    if (n.startsWith('.') || n === 'pagefind' || n === '_astro') continue;
    if (statSync(p).isDirectory()) walk(p);
    else if (n === 'index.html')
      routes.push('/' + relative(dist, d).replace(/\\/g, '/') + (d === dist ? '' : '/'));
  }
};
walk(dist);
routes.sort();
const browser = await chromium.launch();
const aborted = [];
const results = {
  pages: routes.length,
  errors: [],
  overflow: [],
  theme: [],
  motion: [],
  skip: [],
  focus: [],
};

async function run(ctxOpts, fn) {
  const ctx = await browser.newContext(ctxOpts);
  const page = await ctx.newPage();
  const errs = [];
  page.on('pageerror', (e) => errs.push(String(e).slice(0, 200)));
  page.on('console', (m) => m.type() === 'error' && errs.push(m.text().slice(0, 200)));
  page.on('requestfailed', (r) => {
    const t = r.failure()?.errorText ?? '';
    if (!/ERR_ABORTED|NS_BINDING_ABORTED/.test(t)) errs.push('requestfailed ' + t + ' ' + r.url());
    else aborted.push(r.url());
  });
  page.on('response', (r) => r.status() >= 400 && errs.push(`HTTP ${r.status()} ${r.url()}`));
  try {
    await fn(page, errs);
  } finally {
    await ctx.close();
  }
}

// 1. Mobile pass: errors + overflow + skip link + reduced motion, every page.
await run(
  { viewport: { width: 375, height: 800 }, reducedMotion: 'reduce' },
  async (page, errs) => {
    for (const r of routes) {
      errs.length = 0;
      await page.goto(base + r, { waitUntil: 'networkidle' });
      await page.waitForTimeout(150);
      const m = await page.evaluate(() => {
        const doc = document.documentElement;
        const over = doc.scrollWidth - doc.clientWidth;
        const wide = [];
        if (over > 1) {
          for (const el of document.querySelectorAll('body *')) {
            const b = el.getBoundingClientRect();
            if (b.right > doc.clientWidth + 1 && b.width > 0) {
              // skip if an ancestor scrolls horizontally (code blocks, tables)
              let a = el.parentElement,
                clipped = false;
              while (a && a !== document.body) {
                const ox = getComputedStyle(a).overflowX;
                if (ox === 'auto' || ox === 'scroll' || ox === 'hidden' || ox === 'clip') {
                  clipped = true;
                  break;
                }
                a = a.parentElement;
              }
              if (!clipped)
                wide.push((el.tagName + '.' + [...el.classList].join('.')).slice(0, 80));
              if (wide.length > 3) break;
            }
          }
        }
        const long = [];
        for (const el of document.querySelectorAll('*')) {
          const cs = getComputedStyle(el);
          const durs = (cs.animationDuration + ',' + cs.transitionDuration)
            .split(',')
            .map((s) => parseFloat(s) * (s.trim().endsWith('ms') ? 0.001 : 1));
          const named =
            cs.animationName !== 'none' ||
            cs.transitionProperty !== 'all' ||
            cs.transitionDuration !== '0s';
          if (named && Math.max(...durs) > 0.011)
            long.push(
              (el.tagName + '.' + [...el.classList].join('.')).slice(0, 60) +
                ' ' +
                cs.animationName +
                '/' +
                cs.transitionDuration,
            );
          if (long.length > 3) break;
        }
        const skip = document.querySelector(
          'a[href="#_top"], a.sl-skip-link, a[href^="#"][class*="skip"]',
        );
        return { over, wide, long, skip: !!skip };
      });
      if (errs.length) results.errors.push({ r, errs: [...new Set(errs)].slice(0, 4) });
      if (m.over > 1) results.overflow.push({ r, over: m.over, wide: m.wide });
      if (m.long.length) results.motion.push({ r, long: m.long });
      if (!m.skip) results.skip.push(r);
    }
  },
);

// 2. Themes: every page, light and dark, check data-theme and no errors.
for (const scheme of ['light', 'dark']) {
  await run({ viewport: { width: 1280, height: 900 }, colorScheme: scheme }, async (page, errs) => {
    await page.goto(base + '/');
    await page.evaluate((s) => localStorage.setItem('starlight-theme', s), scheme);
    for (const r of routes) {
      errs.length = 0;
      await page.goto(base + r, { waitUntil: 'load' });
      const t = await page.evaluate(() => ({
        theme: document.documentElement.dataset.theme,
        bg: getComputedStyle(document.body).backgroundColor,
      }));
      if (t.theme !== scheme || errs.length)
        results.theme.push({ r, scheme, ...t, errs: errs.slice(0, 3) });
    }
  });
}

// 3. Focus-visible sample: Tab through first 40 focusables on a few pages.
const sample = routes.filter((r) =>
  /^\/$|quiz-cpp|design-readiness|my-progress|walkthrough-coffee|glossary|cpp\/raii/.test(r),
);
await run({ viewport: { width: 1280, height: 900 } }, async (page) => {
  for (const r of sample) {
    await page.goto(base + r, { waitUntil: 'networkidle' });
    let none = [],
      n = 0;
    for (let i = 0; i < 40; i++) {
      await page.keyboard.press('Tab');
      const f = await page.evaluate(() => {
        const el = document.activeElement;
        if (!el || el === document.body) return null;
        const cs = getComputedStyle(el);
        const ring =
          (cs.outlineStyle !== 'none' && parseFloat(cs.outlineWidth) > 0) ||
          (cs.boxShadow && cs.boxShadow !== 'none');
        return {
          id: (
            el.tagName +
            '.' +
            [...el.classList].join('.') +
            (el.getAttribute('href') ?? '')
          ).slice(0, 70),
          ring,
          fv: el.matches(':focus-visible'),
        };
      });
      if (!f) continue;
      n++;
      if (!f.ring) none.push(f.id);
    }
    results.focus.push({ r, focused: n, noRing: [...new Set(none)].slice(0, 6) });
  }
});
results.abortedByNavigation = [...new Set(aborted)];
await browser.close();
console.log(JSON.stringify(results, null, 1));
// Focus results are reported, not failed: .lld-edge__handle shows its focus
// bar through ::after, which this sample cannot see (P10-T-11).
const problems = ['errors', 'overflow', 'theme', 'motion', 'skip'].filter((k) => results[k].length);
console.log(problems.length ? `FAIL: ${problems.join(', ')}` : `PASS: ${results.pages} pages`);
process.exitCode = problems.length ? 1 : 0;
