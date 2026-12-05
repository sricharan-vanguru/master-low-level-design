// Browser check (first written for P10-B1a): keyboard-only quiz, checklist, global reset, walkthrough,
// search, sidebar and prev/next checks on the built site.
// Optional: needs Playwright + Chromium outside package.json (scripts/lib/playwright.mjs).
// Usage, with `npx astro preview --port 4399` running on the current build:
//   npm run test:browser:interact         (or: node scripts/browser-check-interact.mjs [baseUrl])
// BASE_URL overrides the default http://127.0.0.1:4399. Exits 1 if any check fails.
import { baseUrl, loadChromium } from './lib/playwright.mjs';

const chromium = loadChromium();
const base = baseUrl();
const out = [];
const log = (k, ok, info = '') =>
  out.push(`${ok ? 'PASS' : 'FAIL'} ${k}${info ? ' — ' + info : ''}`);
const browser = await chromium.launch();
const ctx = await browser.newContext({ viewport: { width: 1280, height: 900 } });
const page = await ctx.newPage();
const errs = [];
page.on('pageerror', (e) => errs.push(String(e)));
page.on('console', (m) => m.type() === 'error' && errs.push(m.text()));
page.on('dialog', (d) => d.accept());

// Focus an element with the keyboard: press Tab until it is active.
async function tabTo(selector, max = 400) {
  for (let i = 0; i < max; i++) {
    await page.keyboard.press('Tab');
    if (await page.evaluate((s) => document.activeElement?.matches(s), selector)) return true;
  }
  return false;
}

const quizzes = [
  '/practice/quiz-cpp-and-modeling/',
  '/practice/quiz-requirements-principles-patterns/',
  '/practice/quiz-architecture-advanced-testing/',
];
await page.goto(base + '/');
await page.evaluate(() => localStorage.clear());
for (const q of quizzes) {
  await page.goto(base + q, { waitUntil: 'networkidle' });
  const nQ = await page.locator('lld-quiz [data-question]').count();
  // Questions 1 and 2: Tab to first option, Space to select, Tab to Check, Enter.
  let answered = 0;
  for (let i = 0; i < 2; i++) {
    const sec = `lld-quiz [data-question]:nth-of-type(${i + 1})`;
    const qid = await page.locator('lld-quiz [data-question]').nth(i).getAttribute('data-question');
    const optSel = `[data-question="${qid}"] input`;
    const okOpt = await tabTo(optSel);
    if (!okOpt) {
      log(`${q} q${i + 1} reach option by Tab`, false);
      continue;
    }
    await page.keyboard.press('Space');
    const okBtn = await tabTo(`[data-question="${qid}"] [data-check]`, 20);
    if (!okBtn) {
      log(`${q} q${i + 1} reach Check by Tab`, false);
      continue;
    }
    await page.keyboard.press('Enter');
    const fb = await page.locator(`[data-question="${qid}"] [data-feedback]`).textContent();
    const live = await page
      .locator(`[data-question="${qid}"] [data-feedback]`)
      .getAttribute('aria-live');
    if (fb?.trim() && live === 'polite') answered++;
    else log(`${q} q${i + 1} feedback`, false, `text="${fb}" aria-live=${live}`);
    void sec;
  }
  log(`${q} keyboard answer + live feedback (${nQ} questions)`, answered === 2, `${answered}/2`);
  const summaryBefore = await page.locator('lld-quiz [data-summary-count]').textContent();
  await page.reload({ waitUntil: 'networkidle' });
  const restored = await page.locator('lld-quiz [data-after]:not([hidden])').count();
  const checked = await page.locator('lld-quiz input:checked').count();
  const summaryAfter = await page.locator('lld-quiz [data-summary-count]').textContent();
  log(
    `${q} state restores after reload`,
    restored === 2 && checked >= 2 && summaryBefore === summaryAfter,
    `revealed=${restored} checked=${checked} summary="${summaryAfter?.trim()}"`,
  );
  // Per-quiz reset by keyboard.
  const okReset = await tabTo('lld-quiz [data-reset]', 800);
  if (okReset) await page.keyboard.press('Enter');
  const status = await page.locator('lld-quiz [data-reset-status]').textContent();
  const stored = await page.evaluate(() => localStorage.getItem('lld:quiz-state:v1'));
  const after = await page.locator('lld-quiz [data-after]:not([hidden])').count();
  log(
    `${q} per-quiz reset by keyboard`,
    okReset && after === 0 && /removed/.test(status ?? ''),
    `status="${status}" stored=${stored}`,
  );
}

// Checklist.
const cl = '/practice/design-readiness/';
await page.goto(base + cl, { waitUntil: 'networkidle' });
const okRadio = await tabTo('lld-checklist input[type="radio"]', 400);
if (okRadio) {
  await page.keyboard.press('Space');
  await page.keyboard.press('ArrowDown');
}
const clChecked1 = await page.locator('lld-checklist input:checked').count();
const clSummary = await page.locator('lld-checklist [data-summary-count]').textContent();
await page.reload({ waitUntil: 'networkidle' });
const clChecked2 = await page.locator('lld-checklist input:checked').count();
log(
  `${cl} keyboard rating + restore`,
  okRadio && clChecked1 === 1 && clChecked2 === 1,
  `before=${clChecked1} after=${clChecked2} summary="${clSummary?.trim()}"`,
);
const okClReset = await tabTo('lld-checklist [data-reset]', 800);
if (okClReset) await page.keyboard.press('Enter');
log(
  `${cl} checklist reset`,
  okClReset && (await page.locator('lld-checklist input:checked').count()) === 0,
  (await page.locator('lld-checklist [data-status]').textContent()) ?? '',
);

// Global reset: create quiz + checklist + read state, then reset on My progress.
await page.goto(base + quizzes[0], { waitUntil: 'networkidle' });
await page.locator('lld-quiz [data-question] input').first().check();
await page.locator('lld-quiz [data-check]').first().click();
await page.goto(base + cl, { waitUntil: 'networkidle' });
await page.locator('lld-checklist input[type="radio"]').first().check();
const keysBefore = await page.evaluate(() =>
  Object.keys(localStorage).filter((k) => k.startsWith('lld:')),
);
await page.goto(base + '/my-progress/', { waitUntil: 'networkidle' });
const okG = await tabTo('lld-progress-dashboard [data-reset]', 400);
if (okG) await page.keyboard.press('Enter');
const gStatus = await page.locator('lld-progress-dashboard [data-status]').textContent();
const keysAfter = await page.evaluate(() =>
  Object.keys(localStorage)
    .filter((k) => k.startsWith('lld:'))
    .map((k) => k + '=' + localStorage.getItem(k).slice(0, 60)),
);
await page.goto(base + quizzes[0], { waitUntil: 'networkidle' });
const qLeft = await page.locator('lld-quiz [data-after]:not([hidden])').count();
await page.goto(base + cl, { waitUntil: 'networkidle' });
const cLeft = await page.locator('lld-checklist input:checked').count();
log(
  'My progress global reset (keyboard)',
  okG && qLeft === 0 && cLeft === 0,
  `before=${keysBefore.join(',')} after=[${keysAfter.join(' ; ')}] status="${gStatus}"`,
);

// Walkthrough <details> by keyboard: close then reopen the first walkthrough
// summary with Enter, and open the first closed <details> (exercise answer).
for (const w of ['/practice/walkthrough-coffee-kiosk/', '/practice/walkthrough-rate-limiter/']) {
  await page.goto(base + w, { waitUntil: 'networkidle' });
  const total = await page.locator('details.lld-walkthrough').count();
  // Focus the element just before the summary, then one Tab must land on it.
  const visibleWt = await page
    .locator('details.lld-walkthrough > summary')
    .evaluateAll((l) => l.filter((e) => e.checkVisibility()).length);
  // Walkthroughs nested inside a closed exercise answer are not focusable until it opens; open the first closed ancestor by keyboard if needed.
  if (visibleWt === 0) {
    const anc = page.locator('details:not([open]):has(details.lld-walkthrough) > summary').first();
    await anc.focus();
    await page.keyboard.press('Enter');
  }
  await page
    .locator('details.lld-walkthrough > summary')
    .filter({ visible: true })
    .first()
    .evaluate((sm) => {
      const t = document.createElement('a');
      t.href = '#';
      t.id = 'p10-anchor';
      t.textContent = 'x';
      sm.parentElement.before(t);
      t.focus();
    });
  await page.keyboard.press('Tab');
  const reached = await page.evaluate(() =>
    document.activeElement?.matches('details.lld-walkthrough > summary'),
  );
  let toggled = false;
  if (reached) {
    const o0 = await page.evaluate(() => document.activeElement.parentElement.open);
    await page.keyboard.press('Enter');
    const o1 = await page.evaluate(() => document.activeElement.parentElement.open);
    await page.keyboard.press('Enter');
    const o2 = await page.evaluate(() => document.activeElement.parentElement.open);
    toggled = o0 !== o1 && o1 !== o2;
    if (!toggled)
      out.push(
        `  debug ${w} open states ${o0},${o1},${o2} summary="${await page.evaluate(() => document.activeElement.textContent.slice(0, 60))}"`,
      );
  }
  const closed = await page.locator('details:not([open]) > summary').count();
  let openedOther = 'none closed';
  if (closed) {
    const r2 = await tabTo('details:not([open]) > summary', 1500);
    if (r2) {
      await page.keyboard.press('Enter');
      openedOther = String(await page.evaluate(() => document.activeElement.parentElement.open));
    } else openedOther = 'not reached';
  }
  log(
    `${w} walkthrough details toggle by keyboard`,
    total > 0 && toggled && openedOther !== 'false' && openedOther !== 'not reached',
    `walkthroughs=${total} visibleAtLoad=${visibleWt} toggled=${toggled} closedDetails=${closed} firstClosedOpened=${openedOther}`,
  );
}

// Diagrams render to SVG in the browser on a sample of pages.
for (const r of [
  '/cpp/raii/',
  '/patterns/observer/',
  '/case-studies/elevator/',
  '/architecture/clean-architecture/',
]) {
  await page.goto(base + r, { waitUntil: 'networkidle' });
  for (const f of await page.locator('figure.lld-diagram').all()) {
    await f.scrollIntoViewIfNeeded();
    await page.waitForTimeout(400);
  }
  await page.waitForTimeout(1000);
  const d = await page.evaluate(() => ({
    figs: document.querySelectorAll('figure.lld-diagram').length,
    svgs: document.querySelectorAll('.lld-diagram__render > svg, .lld-diagram__render svg[id]')
      .length,
    err: [...document.querySelectorAll('.lld-diagram__status:not([hidden])')]
      .map((e) => e.textContent)
      .join('/'),
  }));
  log(`${r} diagrams render`, d.figs > 0 && d.svgs >= d.figs && d.err === '', JSON.stringify(d));
}

// Search on built site (keyboard: open with Ctrl+K or button).
await page.goto(base + '/', { waitUntil: 'networkidle' });
await page.locator('button[data-open-modal]').first().click();
const input = page
  .locator('dialog[open] input[type="search"], dialog[open] .pagefind-ui__search-input')
  .first();
await input.waitFor({ timeout: 5000 }).catch(() => {});
await input.fill('dependency injection');
await page.waitForTimeout(1500);
const nRes = await page.locator('dialog[open] .pagefind-ui__result').count();
const first = await page
  .locator('dialog[open] .pagefind-ui__result-link')
  .first()
  .textContent()
  .catch(() => null);
log(
  'search returns results for "dependency injection"',
  nRes > 0,
  `results=${nRes} first="${first}"`,
);
await page.keyboard.press('Escape');

// Sidebar and prev/next on a sample of article pages.
for (const r of [
  '/cpp/raii/',
  '/principles/srp/',
  '/case-studies/parking-lot/',
  '/practice/refactoring/',
]) {
  const resp = await page.goto(base + r, { waitUntil: 'load' });
  const side = await page
    .locator('nav[aria-label] .sidebar-content a, #starlight__sidebar a')
    .count();
  const prev = await page.locator('.pagination-links a[rel="prev"]').count();
  const next = await page.locator('.pagination-links a[rel="next"]').count();
  log(
    `${r} sidebar + prev/next`,
    resp?.status() === 200 && side > 10 && prev + next >= 1,
    `status=${resp?.status()} sidebarLinks=${side} prev=${prev} next=${next}`,
  );
}

log(
  'no console/page errors during interactions',
  errs.length === 0,
  [...new Set(errs)].slice(0, 5).join(' | '),
);
// 404 route.
const r404 = await page.goto(base + '/no-such-page/');
log('unknown route gives 404 page', r404?.status() === 404, `status=${r404?.status()}`);

await browser.close();
console.log(out.join('\n'));
const failed = out.filter((l) => l.startsWith('FAIL')).length;
console.log(
  failed
    ? `FAIL: ${failed} checks`
    : `PASS: ${out.filter((l) => l.startsWith('PASS')).length} checks`,
);
process.exitCode = failed ? 1 : 0;
