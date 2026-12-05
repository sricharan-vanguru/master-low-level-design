import { execFileSync } from 'node:child_process';
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterAll, describe, expect, it } from 'vitest';
import { createTar } from '../src/lib/tar.ts';

const dir = mkdtempSync(join(tmpdir(), 'lld-tar-'));
afterAll(() => rmSync(dir, { recursive: true, force: true }));

const text = (s: string) => new TextEncoder().encode(s);

describe('createTar', () => {
  it('produces an archive the system tar can list and extract', () => {
    const long = `lld-examples/${'deep/'.repeat(20)}file.hpp`;
    const archive = createTar([
      { path: 'lld-examples/a.txt', data: text('hello\n') },
      { path: 'lld-examples/empty.txt', data: new Uint8Array() },
      { path: long, data: text('x'.repeat(1000)) },
    ]);
    expect(archive.length % 512).toBe(0);
    const file = join(dir, 'out.tar');
    writeFileSync(file, archive);
    const listing = execFileSync('tar', ['-tf', file], { encoding: 'utf8' }).trim().split('\n');
    expect(listing).toEqual(['lld-examples/a.txt', 'lld-examples/empty.txt', long]);
    execFileSync('tar', ['-xf', file, '-C', dir]);
    expect(readFileSync(join(dir, 'lld-examples/a.txt'), 'utf8')).toBe('hello\n');
    expect(readFileSync(join(dir, long), 'utf8')).toBe('x'.repeat(1000));
  });

  it('rejects paths that cannot be stored', () => {
    expect(() => createTar([{ path: 'x'.repeat(300), data: new Uint8Array() }])).toThrow();
  });
});
