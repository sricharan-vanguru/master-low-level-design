// /downloads/lld-examples.tar: every C++ example with its CMake files and
// test harness, so readers can build and run them locally (ORI-05).
// Generated at build time from examples/; build output is excluded.
import { readdirSync, readFileSync, statSync } from 'node:fs';
import { join, relative } from 'node:path';
import type { APIRoute } from 'astro';
import { createTar, type TarEntry } from '../../lib/tar.ts';

const root = join(process.cwd(), 'examples');
const excluded = new Set(['build']);

function collect(dir: string): TarEntry[] {
  return readdirSync(dir)
    .filter((name) => !name.startsWith('.') && !excluded.has(name))
    .sort()
    .flatMap((name) => {
      const path = join(dir, name);
      if (statSync(path).isDirectory()) return collect(path);
      const rel = relative(root, path).split('\\').join('/');
      return [{ path: `lld-examples/${rel}`, data: readFileSync(path) }];
    });
}

export const GET: APIRoute = () =>
  // Copy into a plain ArrayBuffer-backed array, which BodyInit accepts.
  new Response(new Uint8Array(createTar(collect(root))), {
    headers: { 'Content-Type': 'application/x-tar' },
  });
