# Setting up and running the site on Ubuntu

This guide starts from a fresh Ubuntu machine and ends with the site
running in your browser and every check passing. It was written for
**Ubuntu 22.04 LTS**, where the project was built and tested with these
versions:

| Tool    | Version used       | Minimum                  |
| ------- | ------------------ | ------------------------ |
| Node.js | 22.23.5 (`.nvmrc`) | 22.23.4 (`package.json`) |
| npm     | comes with Node    |                          |
| CMake   | 3.22.1             | 3.21                     |
| GCC     | 11.4.0             | C++20 support            |
| Clang   | 14.0.0             | C++20 support            |
| Git     | any recent         |                          |

You only need Node.js to run the website. CMake, GCC and Clang are needed to
build and test the C++ examples, which `npm run validate` also does.

---

## 1. Install the system packages

```sh
sudo apt update
sudo apt install -y build-essential g++ clang cmake git curl unzip
```

On Ubuntu 22.04 this installs GCC 11.4, Clang 14 and CMake 3.22, the tested
versions. Check them:

```sh
g++ --version      # g++ (Ubuntu 11.4.0-...) 11.4.0
clang++ --version  # Ubuntu clang version 14.0.0-...
cmake --version    # cmake version 3.22.1
```

### On Ubuntu 24.04 or newer

The default compilers are newer (GCC 13, Clang 18). The code is standard
C++20 and should build with them, but only GCC 11 and Clang 14 were tested.
To use the tested versions:

```sh
sudo apt install -y g++-11 clang-14
sudo update-alternatives --install /usr/bin/g++ g++ /usr/bin/g++-11 100
sudo update-alternatives --install /usr/bin/clang++ clang++ /usr/bin/clang++-14 100
```

The CMake presets call `g++` and `clang++` by those names, so this switches
the examples to the tested compilers.

## 2. Install Node.js 22 with nvm

Ubuntu's own `nodejs` package is too old for Astro 7. Install Node with nvm
instead (no `sudo` needed):

```sh
curl -o- https://raw.githubusercontent.com/nvm-sh/nvm/v0.40.3/install.sh | bash
# Close and reopen the terminal, or run:
source ~/.bashrc
```

Then, from the project folder (step 3), install the exact version in
`.nvmrc`:

```sh
nvm install      # reads .nvmrc → 22.23.5
nvm use
node --version   # v22.23.5
npm --version
```

If that exact version is not available, any Node.js 22 release at or above
22.23.4 meets the `engines` requirement: `nvm install 22`.

## 3. Get the project

From GitHub:

```sh
git clone https://github.com/sricharan-vanguru/master-low-level-design.git
cd master-low-level-design
```

Or from the zip file:

```sh
unzip low-level-design.zip
cd low-level-design
```

## 4. Install the JavaScript dependencies

```sh
npm ci
```

`npm ci` installs exactly the versions in `package-lock.json` into
`node_modules/`. Use `npm install` only if you mean to change dependencies.

## 5. Run the website

### Development server (live reload)

```sh
npm run dev
```

Open <http://localhost:4321/>. Edits to pages under `src/content/docs/` show
up straight away. Search does not work in the dev server: the search index
is only made by a production build (next section).

To reach the dev server from another machine on your network:

```sh
npx astro dev --host 0.0.0.0 --port 4321
```

### Production build and preview

```sh
npm run build      # writes the static site to dist/ and builds the search index
npm run preview    # serves dist/ at http://localhost:4321/
```

`dist/` is plain static files that any static host can serve.

## 6. Build and test the C++ examples

The examples live in `examples/` and use CMake presets (`examples/CMakePresets.json`).

```sh
npm run cpp:test       # GCC and Clang debug builds, then all tests
npm run cpp:sanitize   # AddressSanitizer + UBSan, then ThreadSanitizer for
                       # the tests labelled "concurrency"
npm run cpp:report     # all presets; writes examples/validation-report.json
```

Or with CMake directly:

```sh
cd examples
cmake --preset gcc-debug
cmake --build --preset gcc-debug -j"$(nproc)"
ctest --preset gcc-debug
```

The other presets are `clang-debug`, `asan-ubsan` and `tsan`. Build output
goes to `examples/build/<preset>/` and takes several GB once every preset has
been built.

### If ThreadSanitizer fails with "unexpected memory mapping"

On newer kernels (6.5 and later, the default on Ubuntu 24.04), Clang 14's
ThreadSanitizer can stop before any test runs. This setting works around it
until the next reboot:

```sh
sudo sysctl vm.mmap_rnd_bits=28
```

## 7. Run all the checks

```sh
npm run validate
```

This runs, in order:

1. the Prettier format check;
2. type and content checks;
3. the unit tests;
4. the curriculum coverage check;
5. the production build;
6. the link, diagram and search checks;
7. the C++ tests on GCC and Clang.

A clean run ends with every step passing. The sanitizer presets are not part
of `validate`; run `npm run cpp:sanitize` separately.

Useful single commands:

| Command                 | What it does                    |
| ----------------------- | ------------------------------- |
| `npm run format`        | Fix formatting with Prettier    |
| `npm run check`         | Types, content schema, metadata |
| `npm test`              | Unit tests (Vitest)             |
| `npm run test:links`    | Links and anchors in `dist/`    |
| `npm run test:search`   | Search index queries            |
| `npm run test:diagrams` | Mermaid diagrams parse          |

Optional browser checks: `npm run test:browser:pages` (every built page:
errors, 375 px overflow, themes, reduced motion, skip link) and
`npm run test:browser:interact` (keyboard use of quizzes, checklist,
progress reset, walkthroughs, diagrams, search, navigation). They need
Playwright and Chromium, which are not in `package.json`; this machine keeps
them in `.tools/pw` and `.tools/ms-playwright` (ignored, machine-local). If
Playwright is missing the scripts print how to install it and exit 1. Run
them against `npx astro preview --port 4399` after a build, or set
`BASE_URL` for another address.

## 8. Publishing

The site is hosted on Cloudflare Pages, which rebuilds it on every push to
`main`; the build settings are in
[docs/deployment.md](docs/deployment.md) §0.

GitHub Pages is a fallback. The workflow
`.github/workflows/deploy.yml` runs only by hand: it runs the website
checks, builds with the Pages URL and sub-path, and deploys `dist/`. The
manual steps (push, set **Settings → Pages →
Source** to **GitHub Actions**) and an upload-it-yourself alternative are
in [docs/deployment.md](docs/deployment.md).

To build locally for `https://sricharan-vanguru.github.io/master-low-level-design/`:

```sh
SITE_URL=https://sricharan-vanguru.github.io SITE_BASE=/master-low-level-design/ npm run build
SITE_BASE=/master-low-level-design/ npm run test:links
```

`SITE_URL` is needed for the sitemap: without it the build prints a
warning and writes no `sitemap-index.xml`. The message "Entry docs → 404
was not found" is expected: the site uses Starlight's built-in 404 page.
The chunk-size warning limit is set to 700 kB in `astro.config.mjs`
because the Mermaid chunk (about 660 kB) loads only on diagram pages; a
chunk-size warning therefore means some chunk has grown past that.

## Troubleshooting

- **`npm ci` says the Node version is unsupported:** run `nvm use` in the
  project folder, then `node --version` should print v22.23.4 or newer.
- **`cmake --preset` says the version is too old:** CMake 3.21 or newer is
  required. On older Ubuntu releases, install a newer one with
  `sudo snap install cmake --classic`.
- **`clang++: not found`:** `sudo apt install -y clang`.
- **The port is already in use:** `npx astro dev --port 4322`.
- **Want a clean start:** delete `node_modules/`, `dist/`, `.astro/` and
  `examples/build/`, then repeat from step 4.

## Folders you do not need to copy

These are made by the steps above and are listed in `.gitignore`:
`node_modules/`, `dist/`, `.astro/`, `examples/build/` and `.tools/` (a
machine-local Node install used only by `scripts/with-local-node.sh`).
