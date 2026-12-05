// content-standard §5: every hand-written C++ block shows a validation
// label. A ```cpp fence must be preceded (ignoring blank lines and an
// opening `<div ...>` wrapper) by a `<CodeLabel ... />` line. Blocks from
// examples use CodeFromExample, which adds its own label.

const fence = /^\s*(`{3,}|~{3,})\s*(\S*)/;
const cppLangs = new Set(['cpp', 'c++', 'cc', 'cxx', 'hpp', 'h']);
const wrapper = /^\s*<div\b[^>]*>\s*$/;

export function findUnlabelledCode(file: string, text: string): string[] {
  const lines = text.split(/\r?\n/);
  const errors: string[] = [];
  let open: string | undefined;
  lines.forEach((line, i) => {
    const m = fence.exec(line);
    if (!m) return;
    if (open !== undefined) {
      if (m[1]!.startsWith(open) && m[2] === '') open = undefined;
      return;
    }
    open = m[1]!;
    if (!cppLangs.has(m[2]!.toLowerCase())) return;
    let j = i - 1;
    while (j >= 0 && (lines[j]!.trim() === '' || wrapper.test(lines[j]!))) j--;
    if (j < 0 || !/<CodeLabel\b/.test(lines[j]!)) {
      errors.push(`${file}:${i + 1}: C++ code block has no <CodeLabel> before it`);
    }
  });
  return errors;
}
