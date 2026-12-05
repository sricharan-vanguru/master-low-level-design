// Parser for ClassOutline blocks (docs/decisions.md D-014). One block
// describes one or more classes as plain C++ declarations:
//
//   class Thermostat // owns the heating rule
//   - double target_;            // 5 to 30 degrees
//   + void on_reading(double room);
//   enum class Mode
//   heating
//   off
//
// A header line starts a box: `class`, `struct`, `interface` (a class with
// only pure virtual functions), `enum class`, or `namespace` (free
// functions and constants). In a class box, `-` lines are data members and
// `+` lines are member functions; in a namespace box, `-` lines are
// constants and `+` lines are functions. In an enum box,
// each line is one enumerator. `//` starts a note. Blank lines are ignored.

export type OutlineKind = 'class' | 'struct' | 'interface' | 'enum class' | 'namespace';

export interface OutlineLine {
  code: string;
  note?: string;
}

export interface OutlineBox {
  kind: OutlineKind;
  name: string;
  note?: string;
  members: OutlineLine[];
  functions: OutlineLine[];
  values: OutlineLine[];
}

const header = /^(class|struct|interface|enum class|namespace)\s+([A-Za-z_][\w:<>, ]*?)\s*$/;

function splitNote(line: string): OutlineLine {
  const at = line.indexOf('//');
  if (at === -1) return { code: line.trim() };
  const code = line.slice(0, at).trim();
  const note = line.slice(at + 2).trim();
  return note ? { code, note } : { code };
}

export function parseClassOutline(source: string): OutlineBox[] {
  const boxes: OutlineBox[] = [];
  source.split('\n').forEach((raw, index) => {
    const line = raw.trim();
    if (line === '') return;
    const where = `line ${index + 1} ("${line}")`;
    const { code, note } = splitNote(line);
    const found = header.exec(code);
    if (found) {
      boxes.push({
        kind: found[1] as OutlineKind,
        name: found[2],
        ...(note ? { note } : {}),
        members: [],
        functions: [],
        values: [],
      });
      return;
    }
    const box = boxes.at(-1);
    if (!box) throw new Error(`ClassOutline: ${where} comes before any class header.`);
    const entry = (text: string): OutlineLine => (note ? { code: text, note } : { code: text });
    if (box.kind === 'enum class') {
      if (/^[-+]/.test(code)) throw new Error(`ClassOutline: ${where}: enum lines take no - or +.`);
      box.values.push(entry(code));
    } else if (code.startsWith('- ')) {
      box.members.push(entry(code.slice(2).trim()));
    } else if (code.startsWith('+ ')) {
      box.functions.push(entry(code.slice(2).trim()));
    } else {
      throw new Error(
        `ClassOutline: ${where} must start with "- " (data member) or "+ " (member function).`,
      );
    }
  });
  if (boxes.length === 0) throw new Error('ClassOutline: no class header found.');
  for (const box of boxes) {
    if (box.members.length + box.functions.length + box.values.length === 0) {
      throw new Error(`ClassOutline: ${box.kind} ${box.name} is empty.`);
    }
  }
  return boxes;
}
