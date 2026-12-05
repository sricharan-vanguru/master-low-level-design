// Builds and tests the C++ examples under each preset and records the
// results in examples/validation-report.json. Article validation labels are
// derived from this file, never typed by hand (docs/technical-plan.md §6).
// Run: npm run cpp:report
import { execFileSync } from 'node:child_process';
import { readdirSync, readFileSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';

const examplesDir = fileURLToPath(new URL('../examples/', import.meta.url));
const presets = ['gcc-debug', 'clang-debug', 'asan-ubsan', 'tsan'];

function run(command: string, args: string[]): void {
  execFileSync(command, args, { cwd: examplesDir, stdio: ['ignore', 'ignore', 'inherit'] });
}

// CMake records the detected compiler in CMakeFiles/<cmake-version>/CMakeCXXCompiler.cmake.
function compilerInfo(preset: string): string {
  const filesDir = join(examplesDir, 'build', preset, 'CMakeFiles');
  const versionDir = readdirSync(filesDir).find((name) => /^\d/.test(name));
  if (!versionDir) return 'unknown';
  const text = readFileSync(join(filesDir, versionDir, 'CMakeCXXCompiler.cmake'), 'utf8');
  const value = (key: string) => new RegExp(`set\\(${key} "([^"]*)"\\)`).exec(text)?.[1] ?? '?';
  return `${value('CMAKE_CXX_COMPILER_ID')} ${value('CMAKE_CXX_COMPILER_VERSION')}`;
}

const results = presets.map((preset) => {
  run('cmake', ['--preset', preset]);
  run('cmake', ['--build', '--preset', preset]);
  const junit = join(examplesDir, 'build', preset, 'ctest-junit.xml');
  try {
    run('ctest', ['--preset', preset, '--output-junit', junit]);
  } catch {
    // Failures are recorded per test below.
  }
  const xml = readFileSync(junit, 'utf8');
  const tests = [...xml.matchAll(/<testcase name="([^"]+)"[^>]*status="([^"]+)"/g)].map(
    ([, name, status]) => ({ name, status }),
  );
  return {
    preset,
    compiler: compilerInfo(preset),
    tests,
  };
});

const report = { generatedAt: new Date().toISOString(), standard: 'C++20', results };
writeFileSync(join(examplesDir, 'validation-report.json'), `${JSON.stringify(report, null, 2)}\n`);

const failed = results.flatMap((r) =>
  r.tests.filter((t) => t.status !== 'run').map((t) => `${r.preset}: ${t.name}`),
);
for (const r of results) console.log(`${r.preset} (${r.compiler}): ${r.tests.length} test(s)`);
if (failed.length > 0) {
  console.error(`Failed or not run:\n  ${failed.join('\n  ')}`);
  process.exit(1);
}
console.log('All recorded C++ tests passed. Report: examples/validation-report.json');
