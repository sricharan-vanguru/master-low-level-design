// Loads Playwright for the optional browser checks (scripts/browser-check-*.mjs).
// Playwright is NOT a project dependency. It is looked up, in order, through
// NODE_PATH / normal resolution and then in the machine-local install
// .tools/pw/node_modules (ignored by git). Browsers default to
// .tools/ms-playwright when PLAYWRIGHT_BROWSERS_PATH is not set.
// If Playwright is missing, the check prints how to install it and exits 1
// without a stack trace.
import { existsSync } from 'node:fs';
import { createRequire } from 'node:module';
import { fileURLToPath } from 'node:url';

export const projectRoot = fileURLToPath(new URL('../../', import.meta.url));

export function loadChromium() {
  const localBrowsers = `${projectRoot}.tools/ms-playwright`;
  if (!process.env.PLAYWRIGHT_BROWSERS_PATH && existsSync(localBrowsers)) {
    process.env.PLAYWRIGHT_BROWSERS_PATH = localBrowsers;
  }
  const require = createRequire(import.meta.url);
  for (const paths of [undefined, [`${projectRoot}.tools/pw/node_modules`]]) {
    try {
      return require(require.resolve('playwright', paths ? { paths } : undefined)).chromium;
    } catch {
      // Try the next location.
    }
  }
  console.error(
    'Playwright was not found, so the browser check did not run.\n' +
      'It is optional and not in package.json. To install it outside the project:\n' +
      '  npm install --prefix .tools/pw playwright\n' +
      '  PLAYWRIGHT_BROWSERS_PATH=$PWD/.tools/ms-playwright .tools/pw/node_modules/.bin/playwright install chromium',
  );
  process.exit(1);
}

// Base URL of a running `astro preview` (include SITE_BASE if the build used one).
export function baseUrl() {
  const url = process.env.BASE_URL ?? process.argv[2] ?? 'http://127.0.0.1:4399';
  return url.replace(/\/$/, '');
}
