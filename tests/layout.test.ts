import { describe, expect, it } from 'vitest';
import {
  LAYOUT_INIT_SCRIPT,
  LAYOUT_KEY,
  MAX_WIDTH_REM,
  MIN_WIDTH_REM,
  applyLayout,
  clampWidth,
  defaultLayout,
  parseLayout,
} from '../src/scripts/layout.ts';

function fakeRoot() {
  const properties = new Map<string, string>();
  const dataset: Record<string, string> = {};
  return {
    properties,
    dataset,
    style: {
      setProperty: (name: string, value: string) => void properties.set(name, value),
      removeProperty: (name: string) => {
        const old = properties.get(name) ?? '';
        properties.delete(name);
        return old;
      },
    } as unknown as CSSStyleDeclaration,
  };
}

describe('parseLayout', () => {
  it('returns the defaults for missing or corrupted values', () => {
    expect(parseLayout(null)).toEqual(defaultLayout());
    expect(parseLayout('not json')).toEqual(defaultLayout());
    expect(parseLayout('42')).toEqual(defaultLayout());
    expect(parseLayout('null')).toEqual(defaultLayout());
  });

  it('keeps valid widths and flags and drops invalid ones', () => {
    expect(
      parseLayout('{"left":250,"right":-3,"leftCollapsed":true,"rightCollapsed":"yes"}'),
    ).toEqual({ left: 250, leftCollapsed: true, rightCollapsed: false });
  });
});

describe('clampWidth', () => {
  it('keeps widths between the minimum and the maximum', () => {
    expect(clampWidth(10, 16, 2000)).toBe(MIN_WIDTH_REM * 16);
    expect(clampWidth(5000, 16, 2000)).toBe(MAX_WIDTH_REM * 16);
    expect(clampWidth(300.4, 16, 2000)).toBe(300);
  });

  it('never lets a sidebar take most of a narrow window', () => {
    expect(clampWidth(5000, 16, 1000)).toBe(400);
    // The minimum wins when the window is too narrow for both limits.
    expect(clampWidth(5000, 16, 300)).toBe(MIN_WIDTH_REM * 16);
  });
});

describe('applyLayout', () => {
  it('sets and clears the variables and attributes the CSS reads', () => {
    const root = fakeRoot();
    applyLayout(root, { left: 240, leftCollapsed: false, rightCollapsed: true });
    expect(root.properties.get('--lld-left-width')).toBe('240px');
    expect(root.properties.has('--lld-right-width')).toBe(false);
    expect(root.dataset.lldRight).toBe('collapsed');
    expect(root.dataset.lldLeft).toBeUndefined();

    applyLayout(root, defaultLayout());
    expect(root.properties.size).toBe(0);
    expect(root.dataset.lldRight).toBeUndefined();
  });
});

describe('LAYOUT_INIT_SCRIPT', () => {
  const run = (stored: string | null, throwOnRead = false) => {
    const root = fakeRoot();
    const localStorage = {
      getItem: (key: string) => {
        if (throwOnRead) throw new Error('SecurityError');
        return key === LAYOUT_KEY ? stored : null;
      },
    };
    new Function('localStorage', 'document', LAYOUT_INIT_SCRIPT)(localStorage, {
      documentElement: root,
    });
    return root;
  };

  it('applies the same state as parseLayout and applyLayout', () => {
    const stored = '{"left":260,"right":280,"leftCollapsed":false,"rightCollapsed":true}';
    const expected = fakeRoot();
    applyLayout(expected, parseLayout(stored));
    const actual = run(stored);
    expect(actual.properties).toEqual(expected.properties);
    expect(actual.dataset).toEqual(expected.dataset);
  });

  it('does not throw for blocked storage or bad values', () => {
    expect(run(null).properties.size).toBe(0);
    expect(run('{bad').properties.size).toBe(0);
    expect(run('{"left":"wide"}').properties.size).toBe(0);
    expect(run('x', true).properties.size).toBe(0);
  });
});
