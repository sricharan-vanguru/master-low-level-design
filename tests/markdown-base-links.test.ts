import { describe, expect, it } from 'vitest';
import { baseLinksPlugin, prefixBase } from '../src/lib/markdown-base-links.ts';

describe('prefixBase', () => {
  it('adds a sub-path base to root-relative links only', () => {
    expect(prefixBase('/cpp/raii/', '/lld/')).toBe('/lld/cpp/raii/');
    expect(prefixBase('/patterns/bridge/#pimpl', '/lld')).toBe('/lld/patterns/bridge/#pimpl');
    expect(prefixBase('/lld/cpp/raii/', '/lld/')).toBe('/lld/cpp/raii/');
    expect(prefixBase('//example.com/x', '/lld/')).toBe('//example.com/x');
    expect(prefixBase('https://example.com/', '/lld/')).toBe('https://example.com/');
    expect(prefixBase('#section', '/lld/')).toBe('#section');
    expect(prefixBase('../raii/', '/lld/')).toBe('../raii/');
  });

  it('leaves links unchanged when the base is the root', () => {
    expect(prefixBase('/cpp/raii/', '/')).toBe('/cpp/raii/');
  });
});

describe('baseLinksPlugin', () => {
  it('sets the prefixed url on links and definitions, and only when it changes', () => {
    const plugin = baseLinksPlugin('/lld/');
    const calls: string[] = [];
    const context = {
      setProperty: (_node: unknown, _key: 'url', value: string) => calls.push(value),
    };
    plugin.link({ url: '/glossary/' }, context);
    plugin.definition({ url: '/about/' }, context);
    plugin.link({ url: 'https://example.com/' }, context);
    expect(calls).toEqual(['/lld/glossary/', '/lld/about/']);
  });
});
