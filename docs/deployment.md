# Deployment

The site is hosted on **Cloudflare Pages** (D-018), set up by the project
owner. GitHub Pages (sections 1–4) is kept as a fallback, and its workflow
runs only by hand.

## 0. Cloudflare Pages (current host)

Cloudflare Pages builds the site from the GitHub repository on every push to
`main`. The settings in the Cloudflare dashboard (Workers & Pages → the
project → Settings → Build):

| Setting                | Value                                                             |
| ---------------------- | ----------------------------------------------------------------- |
| Framework preset       | Astro (or None)                                                   |
| Build command          | `npm run build`                                                   |
| Build output directory | `dist`                                                            |
| Root directory         | (empty: the repository root)                                      |
| `NODE_VERSION`         | `22.23.5`, from `.nvmrc`; Cloudflare also reads `.nvmrc` directly |
| `SITE_URL`             | the site's address, for example `https://<project>.pages.dev`     |
| `SITE_BASE`            | not set: the site is served from `/`                              |

Without `SITE_URL` the build still works but writes no sitemap. The C++
examples are not built on Cloudflare: the page labels come from the
committed `examples/validation-report.json` (docs/cpp-validation.md). Run
`npm run validate` locally before pushing, because Cloudflare runs only the
build.

## 1. GitHub Pages (fallback)

GitHub Pages (D-008). The build output in `dist/` is plain static files, so
any static host can serve it. The site can live under a sub-path because
`astro.config.mjs` reads two environment variables at build time:

| Variable    | Used for                                                                                      | Example                               |
| ----------- | --------------------------------------------------------------------------------------------- | ------------------------------------- |
| `SITE_URL`  | Canonical URLs and the sitemap. Without it the build warns and writes no `sitemap-index.xml`. | `https://sricharan-vanguru.github.io` |
| `SITE_BASE` | The base path for every link and asset. Default `/`.                                          | `/master-low-level-design/`           |

For a project site at `https://sricharan-vanguru.github.io/master-low-level-design/` use
the two example values. For a user site (`<account>.github.io` repository)
or a custom domain, `SITE_BASE` is `/`. `npm run test:links` reads the same
`SITE_BASE`.

The project has no git repository (D-011: "keep it local"). Using the
workflow below means creating one; that is the owner's decision, and D-011
should be updated when it is made.

## 2. The workflow: `.github/workflows/deploy.yml`

Runs only by hand (`workflow_dispatch`). Permissions:
`contents: read`, `pages: write`, `id-token: write`. No secrets.

Job `build` (`ubuntu-latest`):

1. `actions/checkout@v7`.
2. `actions/setup-node@v7` with `node-version-file: .nvmrc` and the npm
   cache.
3. `actions/configure-pages@v6`, which reports the Pages `origin` and
   `base_path` (`/master-low-level-design` for a project site, empty otherwise).
4. `npm ci`.
5. Website checks that need no C++ toolchain: `format:check`, `check`,
   `test`, `test:coverage`.
6. `npm run build` with `SITE_URL` = `origin` and `SITE_BASE` =
   `base_path` + `/`.
7. `test:links` (with the same `SITE_BASE`), `test:diagrams`,
   `test:search`.
8. `actions/upload-pages-artifact@v5` with `path: dist`.

Job `deploy` (needs `build`, environment `github-pages`):
`actions/deploy-pages@v5`.

The C++ examples are not built in the workflow. The labels on the pages
come from the committed `examples/validation-report.json`, which is
produced locally (see [cpp-validation.md](cpp-validation.md)). Run
`npm run cpp:report` before pushing a change to an example. The hosted
runner's default compilers are not the tested GCC 11.4 and Clang 14, so a
C++ job would need those versions installed first.

The action versions were the latest major releases on 2026-12-05. The
workflow has not been run on GitHub; only its YAML syntax and a local
build with a sub-path base were checked (docs/progress.md, P10-F4).

## 3. Manual steps before the first deployment

1. The repository is <https://github.com/sricharan-vanguru/master-low-level-design>.
   An earlier version of the project was uploaded there on 2026-12-05,
   before Phase 10.
2. Replace its contents with this version: `git init` (or clone it), commit the project (the
   `.gitignore` already leaves out `node_modules/`, `dist/`, `.astro/`,
   `examples/build/` and `.tools/`), add the GitHub remote, and push the
   `main` branch.
3. In the repository: **Settings → Pages → Build and deployment → Source:
   GitHub Actions**.
4. Open **Actions → Deploy to GitHub Pages**. The push in step 2 starts a
   run; if it ran before Pages was enabled, use **Run workflow**.
5. When it finishes, open the URL shown on the `deploy` job and check a few
   pages, search, and a diagram page.

After the push, the clone command in SETUP.md §3 gets this version.

## 4. Manual alternative: upload `dist/`

Without GitHub Actions, build locally with the final address and upload the
contents of `dist/` to any static host:

```sh
SITE_URL=https://sricharan-vanguru.github.io SITE_BASE=/master-low-level-design/ npm run build
SITE_BASE=/master-low-level-design/ npm run test:links
```

Upload everything inside `dist/` (including `pagefind/` and `_astro/`) so
that it is served at the `SITE_BASE` path. For GitHub Pages without
Actions, this means committing the files to a branch selected under
**Source: Deploy from a branch**, and adding an empty `.nojekyll` file so
that GitHub does not run Jekyll on them. Rebuild whenever the address
changes: the base path is fixed in the built HTML.
