// WCAG contrast ratios for the project colour tokens against Starlight's
// backgrounds. Text needs 4.5:1; focus indicators need 3:1 (non-text).
import { readFileSync } from 'node:fs';
import { describe, expect, it } from 'vitest';

const css = readFileSync(new URL('../src/styles/tokens.css', import.meta.url), 'utf8');
const [darkBlock, lightBlock] = css.split(":root[data-theme='light']");

function token(block: string, name: string): string {
  const match = new RegExp(`--${name}:\\s*(#[0-9a-fA-F]{6})`).exec(block);
  if (!match) throw new Error(`token --${name} not found`);
  return match[1]!;
}

function hslToHex(h: number, s: number, l: number): string {
  s /= 100;
  l /= 100;
  const f = (n: number) => {
    const k = (n + h / 30) % 12;
    const c = l - s * Math.min(l, 1 - l) * Math.max(-1, Math.min(k - 3, 9 - k, 1));
    return Math.round(c * 255)
      .toString(16)
      .padStart(2, '0');
  };
  return `#${f(0)}${f(8)}${f(4)}`;
}

function luminance(hex: string): number {
  const [r, g, b] = [1, 3, 5].map((i) => {
    const c = parseInt(hex.slice(i, i + 2), 16) / 255;
    return c <= 0.03928 ? c / 12.92 : ((c + 0.055) / 1.055) ** 2.4;
  });
  return 0.2126 * r! + 0.7152 * g! + 0.0722 * b!;
}

function ratio(a: string, b: string): number {
  const [hi, lo] = [luminance(a), luminance(b)].sort((x, y) => y - x);
  return (hi! + 0.05) / (lo! + 0.05);
}

// Starlight 0.43 backgrounds (dist/style/props.css): content and sidebar/nav.
const backgrounds = {
  dark: [hslToHex(224, 10, 10), hslToHex(224, 14, 16)],
  light: [hslToHex(0, 0, 100), hslToHex(224, 19, 97)],
};

describe('colour contrast', () => {
  for (const [theme, block] of [
    ['dark', darkBlock!],
    ['light', lightBlock!],
  ] as const) {
    for (const bg of backgrounds[theme]) {
      for (const level of ['beginner', 'intermediate', 'advanced']) {
        it(`${theme}: difficulty ${level} text on ${bg} is at least 4.5:1`, () => {
          expect(ratio(token(block, `lld-difficulty-${level}`), bg)).toBeGreaterThanOrEqual(4.5);
        });
      }
      it(`${theme}: focus ring on ${bg} is at least 3:1`, () => {
        expect(ratio(token(block, 'lld-focus-color'), bg)).toBeGreaterThanOrEqual(3);
      });
    }
  }
  it('link colours meet 4.5:1 (dark: accent-high, light: accent)', () => {
    expect(
      ratio(token(darkBlock!, 'sl-color-accent-high'), backgrounds.dark[0]!),
    ).toBeGreaterThanOrEqual(4.5);
    expect(
      ratio(token(lightBlock!, 'sl-color-accent'), backgrounds.light[0]!),
    ).toBeGreaterThanOrEqual(4.5);
  });
  // Muted text ("coming later", breadcrumbs) uses Starlight's gray-3. It only
  // passes on the content background (dark sidebar: 4.49:1), so do not use
  // gray-3 for text in the sidebar or header.
  it('muted gray-3 text meets 4.5:1 on the content background', () => {
    const gray3 = { dark: hslToHex(224, 6, 56), light: hslToHex(224, 7, 36) };
    for (const theme of ['dark', 'light'] as const) {
      expect(ratio(gray3[theme], backgrounds[theme][0]!)).toBeGreaterThanOrEqual(4.5);
    }
  });
});
