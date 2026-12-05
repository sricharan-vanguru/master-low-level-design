import { describe, expect, it } from 'vitest';
import { exampleLabel, extractSnippet, type ValidationReport } from '../src/lib/snippets.ts';

const source = [
  '#include <string>',
  '    // [snippet:outer]',
  '    struct A {',
  '        // [snippet:inner]',
  '        int x;',
  '        // [/snippet:inner]',
  '    };',
  '    // [/snippet:outer]',
].join('\n');

describe('extractSnippet', () => {
  it('extracts a region, removes nested markers, and dedents', () => {
    expect(extractSnippet(source, 'outer')).toBe('struct A {\n    int x;\n};');
    expect(extractSnippet(source, 'inner')).toBe('int x;');
  });
  it('rejects missing, unclosed, and duplicated regions', () => {
    expect(() => extractSnippet(source, 'nope')).toThrow(/not found/);
    expect(() => extractSnippet('// [snippet:a]\nint x;', 'a')).toThrow(/not closed/);
    expect(() =>
      extractSnippet('// [snippet:a]\n// [/snippet:a]\n// [snippet:a]\n// [/snippet:a]', 'a'),
    ).toThrow(/more than once/);
  });
});

const report = (status: string, presets = ['gcc-debug', 'clang-debug']): ValidationReport => ({
  generatedAt: '2026-11-17T12:00:00.000Z',
  standard: 'C++20',
  results: presets.map((preset) => ({
    preset,
    compiler: preset === 'gcc-debug' ? 'GNU 11.4.0' : 'Clang 14.0.0',
    tests: [
      { name: 'ex.output', status },
      { name: 'ex_tests', status: 'run' },
    ],
  })),
});
const meta = { id: 'x/ex', kind: 'runnable' as const, tests: ['ex.output', 'ex_tests'] };

describe('exampleLabel', () => {
  it('is Verified only when every listed test passed under GCC and Clang', () => {
    const label = exampleLabel(meta, report('run'));
    expect(label.kind).toBe('verified');
    expect(label.detail).toContain('GNU 11.4.0 and Clang 14.0.0');
    expect(label.detail).toContain('2026-11-17');
  });
  it('is Not validated when a test failed, is missing, or a compiler run is absent', () => {
    expect(exampleLabel(meta, report('fail')).kind).toBe('not-validated');
    expect(exampleLabel({ ...meta, tests: ['other'] }, report('run')).kind).toBe('not-validated');
    expect(exampleLabel(meta, report('run', ['gcc-debug'])).kind).toBe('not-validated');
    expect(exampleLabel(meta, undefined).kind).toBe('not-validated');
    expect(exampleLabel({ ...meta, tests: [] }, report('run')).kind).toBe('not-validated');
  });
  it('labels compile-only and flawed examples', () => {
    expect(exampleLabel({ ...meta, kind: 'compile-only' }, report('run')).kind).toBe('compiled');
    expect(exampleLabel({ ...meta, kind: 'flawed' }, undefined).kind).toBe('flawed');
  });
});
