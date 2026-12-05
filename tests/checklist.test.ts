import { readFileSync } from 'node:fs';
import { join, relative } from 'node:path';
import { describe, expect, it } from 'vitest';
import { routeForFile } from '../scripts/lib/coverage.ts';
import { listPages } from '../scripts/lib/content-files.ts';
import { designReadinessChecklist } from '../src/data/checklists/design-readiness.ts';
import {
  allItems,
  isRating,
  reconcileRatings,
  summarizeChecklist,
  validateChecklist,
  type Checklist,
  type SummaryItem,
} from '../src/lib/checklist.ts';
import {
  CHECKLIST_STORAGE_KEY,
  emptyChecklistState,
  loadChecklistState,
  ratingsFor,
  recordRating,
  resetAllChecklists,
  resetChecklist,
  saveChecklistState,
  withRatings,
} from '../src/scripts/checklist-storage.ts';
import { QUIZ_STORAGE_KEY } from '../src/scripts/quiz-storage.ts';
import { STORAGE_KEY, type StorageLike } from '../src/scripts/storage.ts';

const docs = join(process.cwd(), 'src/content/docs');
const pages = new Map(
  listPages(docs).map((file) => {
    const text = readFileSync(file, 'utf8');
    return [
      routeForFile(relative(docs, file)),
      {
        pageId: /^pageId:\s*(\S+)/m.exec(text)?.[1],
        status: /^contentStatus:\s*(\S+)/m.exec(text)?.[1],
      },
    ];
  }),
);

describe('design-readiness checklist data', () => {
  const list = designReadinessChecklist;

  it('passes validation', () => {
    expect(validateChecklist(list)).toEqual([]);
  });

  it('links every item to a section of an existing, finished lesson with the right page ID', () => {
    for (const item of allItems(list)) {
      const route = item.lesson.route.split('#')[0]!;
      const page = pages.get(route);
      expect(page, `${item.id}: ${route} is not a content page`).toBeDefined();
      expect(page!.pageId, `${item.id}: ${route}`).toBe(item.lesson.pageId);
      expect(page!.status, `${item.id}: ${route} is not complete`).toBe('complete');
    }
  });

  it('covers the workflow stages with a few items each', () => {
    expect(list.groups.map((g) => g.id)).toEqual([
      'requirements',
      'modelling',
      'responsibilities',
      'ownership',
      'errors',
      'patterns',
      'concurrency',
      'testing',
      'change',
    ]);
    for (const g of list.groups) {
      expect(g.items.length, g.id).toBeGreaterThanOrEqual(3);
      expect(g.items.length, g.id).toBeLessThanOrEqual(6);
    }
  });

  it('has no lone one-letter words that break the search check', () => {
    for (const item of allItems(list)) {
      const text = [item.statement, item.check].join(' ').replace(/`[^`]*`/g, ' ');
      expect(text, item.id).not.toMatch(/(^|[^\w’'])[qjzvwk]([^\w’']|$)/i);
    }
  });

  it('states items as things the reader can do, not as feelings of understanding', () => {
    for (const item of allItems(list)) {
      expect(item.statement, item.id).toMatch(/^(I|My|For|Given|When|Before|From)\b/);
      expect(item.statement, item.id).not.toMatch(/\bI (understand|know about)\b/);
    }
  });
});

function sample(): Checklist {
  return {
    id: 'sample',
    groups: [
      {
        id: 'g',
        title: 'Group',
        items: [
          {
            id: 'one',
            statement: 'I can do one.',
            check: 'Try it.',
            lesson: { pageId: 'CPP-06', route: '/cpp/raii/#x', label: 'RAII' },
          },
        ],
      },
    ],
  };
}

describe('validateChecklist', () => {
  it('accepts well-formed data', () => {
    expect(validateChecklist(sample())).toEqual([]);
  });

  it('reports duplicate items, empty text, and routes without an anchor', () => {
    const list = sample();
    const item = list.groups[0]!.items[0]!;
    list.groups[0]!.items.push({
      ...item,
      statement: ' ',
      lesson: { ...item.lesson, route: '/cpp/raii/' },
    });
    expect(validateChecklist(list)).toEqual([
      'sample/one: duplicate item id',
      'sample/one: empty statement',
      'sample/one: lesson route "/cpp/raii/" must look like /section/page/#anchor',
    ]);
  });

  it('reports ids that would make the same HTML id twice', () => {
    const list = sample();
    const item = list.groups[0]!.items[0]!;
    list.groups[0]!.items.push({ ...item, id: 'one-hint' }, { ...item, id: 'summary' });
    list.groups.push({ id: 'one-confident', title: 'Clash', items: [{ ...item, id: 'two' }] });
    expect(validateChecklist(list)).toEqual([
      'sample: HTML id "sample-one-confident" is used by group "one-confident" and item "one"',
      'sample: HTML id "sample-one-hint" is used by item "one" and item "one-hint"',
      'sample: HTML id "sample-summary" is used by the summary heading and item "summary"',
    ]);
  });

  it('reports a group with no items', () => {
    expect(
      validateChecklist({ id: 'sample', groups: [{ id: 'g', title: 'G', items: [] }] }),
    ).toEqual(['sample/g: no items']);
  });
});

describe('ratings and summary', () => {
  const items: SummaryItem[] = ['a', 'b', 'c', 'd'].map((id) => ({
    id,
    statement: `Item ${id}`,
    lesson: { route: `/x/${id}/#s`, label: `Lesson ${id}` },
  }));

  it('recognizes only the three ratings', () => {
    expect(isRating('not-yet')).toBe(true);
    expect(isRating('sometimes')).toBe(true);
    expect(isRating('confident')).toBe(true);
    expect(isRating('yes')).toBe(false);
    expect(isRating(1)).toBe(false);
  });

  it('drops marks for removed items and unknown values', () => {
    expect(reconcileRatings(['a', 'b'], { a: 'sometimes', b: 'maybe', gone: 'confident' })).toEqual(
      {
        a: 'sometimes',
      },
    );
  });

  it('counts marks and lists "not yet" before "sometimes", in checklist order', () => {
    const s = summarizeChecklist(items, {
      d: 'not-yet',
      a: 'sometimes',
      b: 'not-yet',
      c: 'confident',
    });
    expect(s.total).toBe(4);
    expect(s.unmarked).toBe(0);
    expect(s.counts).toEqual({ 'not-yet': 2, sometimes: 1, confident: 1 });
    expect(s.notYet.map((i) => i.id)).toEqual(['b', 'd']);
    expect(s.sometimes.map((i) => i.id)).toEqual(['a']);
  });

  it('does not list unmarked items as weak areas', () => {
    const s = summarizeChecklist(items, { a: 'confident' });
    expect(s.unmarked).toBe(3);
    expect(s.notYet).toEqual([]);
    expect(s.sometimes).toEqual([]);
  });
});

function memoryStorage(
  initial: Record<string, string> = {},
): StorageLike & { data: Map<string, string> } {
  const data = new Map(Object.entries(initial));
  return {
    data,
    getItem: (key) => data.get(key) ?? null,
    setItem: (key, value) => void data.set(key, value),
    removeItem: (key) => void data.delete(key),
  };
}

describe('checklist storage', () => {
  it('uses its own versioned key, separate from reader state and quiz answers', () => {
    expect(CHECKLIST_STORAGE_KEY).toBe('lld:checklist-state:v1');
    expect(CHECKLIST_STORAGE_KEY).not.toBe(STORAGE_KEY);
    expect(CHECKLIST_STORAGE_KEY).not.toBe(QUIZ_STORAGE_KEY);
  });

  it('round-trips recorded marks', () => {
    const storage = memoryStorage();
    const state = recordRating(emptyChecklistState(), 'list', 'one', 'sometimes');
    expect(saveChecklistState(storage, state)).toBe(true);
    expect(ratingsFor(loadChecklistState(storage), 'list')).toEqual({ one: 'sometimes' });
  });

  it('falls back to empty state for missing storage, bad JSON, other versions, or bad values', () => {
    expect(loadChecklistState(null)).toEqual(emptyChecklistState());
    for (const raw of [
      '{',
      JSON.stringify({ version: 2, checklists: {} }),
      JSON.stringify({ version: 1, checklists: { list: { one: 'maybe' } } }),
      JSON.stringify({ version: 1, checklists: [] }),
    ]) {
      expect(loadChecklistState(memoryStorage({ [CHECKLIST_STORAGE_KEY]: raw })), raw).toEqual(
        emptyChecklistState(),
      );
    }
  });

  it('reports a failed write instead of throwing', () => {
    const full: StorageLike = {
      getItem: () => null,
      setItem: () => {
        throw new Error('QuotaExceededError');
      },
      removeItem: () => {
        throw new Error('blocked');
      },
    };
    expect(saveChecklistState(full, emptyChecklistState())).toBe(false);
    expect(saveChecklistState(null, emptyChecklistState())).toBe(false);
    expect(resetAllChecklists(full)).toBe(false);
    expect(resetAllChecklists(null)).toBe(false);
  });

  it('resets one checklist and keeps the others', () => {
    const storage = memoryStorage();
    let state = withRatings(emptyChecklistState(), 'a', { one: 'confident' });
    state = recordRating(state, 'b', 'two', 'not-yet');
    saveChecklistState(storage, state);
    expect(resetChecklist(storage, 'a')).toBe(true);
    const after = loadChecklistState(storage);
    expect(ratingsFor(after, 'a')).toEqual({});
    expect(ratingsFor(after, 'b')).toEqual({ two: 'not-yet' });
  });

  it('the global reset removes only the checklist key', () => {
    const storage = memoryStorage({ [STORAGE_KEY]: 'reader', [QUIZ_STORAGE_KEY]: 'quiz' });
    saveChecklistState(storage, recordRating(emptyChecklistState(), 'a', 'one', 'sometimes'));
    expect(resetAllChecklists(storage)).toBe(true);
    expect(storage.data.has(CHECKLIST_STORAGE_KEY)).toBe(false);
    expect(storage.data.get(STORAGE_KEY)).toBe('reader');
    expect(storage.data.get(QUIZ_STORAGE_KEY)).toBe('quiz');
  });
});
