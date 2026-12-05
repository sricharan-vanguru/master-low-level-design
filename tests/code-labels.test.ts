import { describe, expect, it } from 'vitest';
import { findUnlabelledCode } from '../scripts/lib/code-labels.ts';

describe('C++ code block labels', () => {
  it('accepts a labelled block, also inside a div wrapper or a list', () => {
    const text = [
      '<CodeLabel kind="illustrative" />',
      '',
      '```cpp',
      'int x = 1;',
      '```',
      '<CodeLabel kind="flawed" />',
      '<div data-pagefind-ignore>',
      '',
      '```cpp',
      'int* p = new int;',
      '```',
      '</div>',
      '1. Step',
      '   <CodeLabel kind="illustrative" />',
      '',
      '   ```cpp',
      '   f();',
      '   ```',
    ].join('\n');
    expect(findUnlabelledCode('a.mdx', text)).toEqual([]);
  });

  it('reports an unlabelled C++ block with its line', () => {
    const text = ['Some prose:', '', '```cpp', 'int x = 1;', '```'].join('\n');
    expect(findUnlabelledCode('a.mdx', text)).toEqual([
      'a.mdx:3: C++ code block has no <CodeLabel> before it',
    ]);
  });

  it('ignores other languages and fences inside other blocks', () => {
    const text = ['```text', '```cpp', '```', '', '```bash', 'ls', '```'].join('\n');
    expect(findUnlabelledCode('a.mdx', text)).toEqual([]);
  });

  it('does not let a label before one block count for the next', () => {
    const text = [
      '<CodeLabel kind="illustrative" />',
      '',
      '```cpp',
      'a();',
      '```',
      '',
      '```cpp',
      'b();',
      '```',
    ].join('\n');
    expect(findUnlabelledCode('a.mdx', text)).toHaveLength(1);
  });
});
