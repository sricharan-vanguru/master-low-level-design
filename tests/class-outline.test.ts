import { describe, expect, it } from 'vitest';
import { parseClassOutline } from '../src/lib/class-outline.ts';

describe('parseClassOutline', () => {
  it('splits classes, members, functions, enumerators, and notes', () => {
    const boxes = parseClassOutline(`
class Thermostat // owns the heating rule
- double target_;   // 5 to 30 degrees
+ void on_reading(double room);

enum class Mode
heating
off // the default
`);
    expect(boxes).toEqual([
      {
        kind: 'class',
        name: 'Thermostat',
        note: 'owns the heating rule',
        members: [{ code: 'double target_;', note: '5 to 30 degrees' }],
        functions: [{ code: 'void on_reading(double room);' }],
        values: [],
      },
      {
        kind: 'enum class',
        name: 'Mode',
        members: [],
        functions: [],
        values: [{ code: 'heating' }, { code: 'off', note: 'the default' }],
      },
    ]);
  });
  it('accepts interface and struct headers', () => {
    const boxes = parseClassOutline(
      'interface PrintServer\n+ virtual void print(const PrintJob& job) = 0;\nstruct PrintJob\n- int id;',
    );
    expect(boxes.map((b) => b.kind)).toEqual(['interface', 'struct']);
  });

  it('accepts namespace boxes of constants and free functions', () => {
    const [box] = parseClassOutline(
      'namespace pay // finance\n- constexpr int week = 2400;\n+ int overtime(const Timesheet& week);',
    );
    expect(box.kind).toBe('namespace');
    expect(box.note).toBe('finance');
    expect(box.members).toEqual([{ code: 'constexpr int week = 2400;' }]);
    expect(box.functions).toEqual([{ code: 'int overtime(const Timesheet& week);' }]);
  });
  it('rejects lines before a header, unmarked lines, and empty boxes', () => {
    expect(() => parseClassOutline('- int x;')).toThrow(/before any class header/);
    expect(() => parseClassOutline('class A\nint x;')).toThrow(/must start with/);
    expect(() => parseClassOutline('class A\nclass B\n- int x;')).toThrow(/class A is empty/);
    expect(() => parseClassOutline('enum class E\n- a')).toThrow(/enum lines/);
    expect(() => parseClassOutline('')).toThrow(/no class header/);
  });
});
