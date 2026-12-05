// Snippet extraction from C++ sources and validation labels derived from
// examples/validation-report.json (docs/technical-plan.md §6). Pure
// functions; file access happens in CodeFromExample.astro.

const marker = /^\s*\/\/\s*\[\/?snippet:[\w-]+\]\s*$/;

/**
 * Returns the lines between `// [snippet:name]` and `// [/snippet:name]`,
 * without marker lines (including nested markers) and with common
 * indentation removed. Throws if the region is missing, unclosed, or repeated.
 */
export function extractSnippet(source: string, region: string): string {
  const lines = source.split(/\r?\n/);
  const isOpen = (l: string) => l.trim() === `// [snippet:${region}]`;
  const isClose = (l: string) => l.trim() === `// [/snippet:${region}]`;
  const starts = lines.flatMap((l, i) => (isOpen(l) ? [i] : []));
  if (starts.length === 0) throw new Error(`snippet region "${region}" not found`);
  if (starts.length > 1) throw new Error(`snippet region "${region}" appears more than once`);
  const start = starts[0]!;
  const end = lines.findIndex((l, i) => i > start && isClose(l));
  if (end === -1) throw new Error(`snippet region "${region}" is not closed`);
  const body = lines.slice(start + 1, end).filter((l) => !marker.test(l));
  const indents = body.filter((l) => l.trim() !== '').map((l) => /^ */.exec(l)![0].length);
  const indent = indents.length > 0 ? Math.min(...indents) : 0;
  const text = body.map((l) => l.slice(indent)).join('\n');
  return text.replace(/^\n+|\s+$/g, '');
}

export type ExampleKind = 'runnable' | 'tested' | 'compile-only' | 'flawed';

export interface ExampleMeta {
  id: string;
  kind: ExampleKind;
  /** CTest test names that must pass for the example to count as verified. */
  tests?: string[];
}

export interface ValidationReport {
  generatedAt: string;
  standard: string;
  results: { preset: string; compiler: string; tests: { name: string; status: string }[] }[];
}

export type LabelKind = 'verified' | 'compiled' | 'illustrative' | 'flawed' | 'not-validated';

export interface Label {
  kind: LabelKind;
  text: string;
  detail: string;
}

/** The presets that define "compiled with GCC and Clang". */
export const requiredPresets = ['gcc-debug', 'clang-debug'] as const;

export const labelText: Record<LabelKind, string> = {
  verified: 'Verified',
  compiled: 'Compiled',
  illustrative: 'Illustrative',
  flawed: 'Flawed (intentional)',
  'not-validated': 'Not validated',
};

export function staticLabel(kind: 'illustrative' | 'flawed'): Label {
  return {
    kind,
    text: labelText[kind],
    detail:
      kind === 'illustrative'
        ? 'A fragment for explanation; not compiled on its own.'
        : 'Demonstrates a mistake on purpose. Do not copy it; see the corrected version.',
  };
}

export function exampleLabel(meta: ExampleMeta, report: ValidationReport | undefined): Label {
  if (meta.kind === 'flawed') return staticLabel('flawed');
  const notValidated = (why: string): Label => ({
    kind: 'not-validated',
    text: labelText['not-validated'],
    detail: why,
  });
  if (!report) return notValidated('No validation report has been recorded yet.');
  const runs = requiredPresets.map((p) => report.results.find((r) => r.preset === p));
  if (runs.some((r) => r === undefined)) {
    return notValidated('The recorded validation run does not include both GCC and Clang.');
  }
  const compilers = runs.map((r) => r!.compiler).join(' and ');
  const date = report.generatedAt.slice(0, 10);
  if (meta.kind === 'compile-only') {
    return {
      kind: 'compiled',
      text: labelText.compiled,
      detail: `Compiled with ${compilers} (${report.standard}, ${date}); output not tested.`,
    };
  }
  const tests = meta.tests ?? [];
  if (tests.length === 0) return notValidated('The example lists no tests.');
  const allPassed = runs.every((run) =>
    tests.every((name) => run!.tests.some((t) => t.name === name && t.status === 'run')),
  );
  if (!allPassed) return notValidated('Not all tests passed in the recorded validation run.');
  return {
    kind: 'verified',
    text: labelText.verified,
    detail: `Compiled and tested with ${compilers} (${report.standard}, ${date}).`,
  };
}
