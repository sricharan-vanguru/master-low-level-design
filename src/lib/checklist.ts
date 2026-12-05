// Self-assessment checklists (Phase 9, PRC-11). Each item is an observable
// statement the reader marks "not yet", "sometimes", or "confidently". The
// logic here is pure so that it can be unit tested; storage lives in
// src/scripts/checklist-storage.ts.

export const RATINGS = ['not-yet', 'sometimes', 'confident'] as const;
export type Rating = (typeof RATINGS)[number];

export const RATING_LABELS: Record<Rating, string> = {
  'not-yet': 'Not yet',
  sometimes: 'Sometimes',
  confident: 'Confidently',
};

export interface ChecklistLesson {
  pageId: string;
  /** Site route without the base, with an anchor: "/cpp/raii/#raii-the-destructor-does-the-cleanup". */
  route: string;
  /** Link text, naming the lesson and the section. */
  label: string;
}

export interface ChecklistItem {
  /** Stable within the checklist; saved marks are keyed by it. */
  id: string;
  /** What the reader can do, as something another person could observe. Backticks mark code. */
  statement: string;
  /** How to check yourself honestly. Backticks mark code. */
  check: string;
  lesson: ChecklistLesson;
}

export interface ChecklistGroup {
  id: string;
  title: string;
  /** Optional one-line note shown under the group title. */
  note?: string;
  items: ChecklistItem[];
}

export interface Checklist {
  id: string;
  groups: ChecklistGroup[];
}

export function isRating(value: unknown): value is Rating {
  return typeof value === 'string' && (RATINGS as readonly string[]).includes(value);
}

/** Returns a list of problems; an empty list means the data is usable. */
export function validateChecklist(list: Checklist): string[] {
  const errors: string[] = [];
  if (!/^[a-z0-9-]+$/.test(list.id)) errors.push(`checklist id "${list.id}" must be kebab-case`);
  if (list.groups.length === 0) errors.push(`${list.id}: no groups`);
  const groupIds = new Set<string>();
  const itemIds = new Set<string>();
  for (const g of list.groups) {
    if (groupIds.has(g.id)) errors.push(`${list.id}: duplicate group id "${g.id}"`);
    groupIds.add(g.id);
    if (g.items.length === 0) errors.push(`${list.id}/${g.id}: no items`);
    for (const item of g.items) {
      const where = `${list.id}/${item.id}`;
      if (itemIds.has(item.id)) errors.push(`${where}: duplicate item id`);
      itemIds.add(item.id);
      if (!/^[a-z0-9-]+$/.test(item.id)) errors.push(`${where}: id must be kebab-case`);
      if (item.statement.trim() === '') errors.push(`${where}: empty statement`);
      if (item.check.trim() === '') errors.push(`${where}: empty check`);
      if (!/^\/[a-z0-9-/]*\/#[a-z0-9_-]+$/.test(item.lesson.route)) {
        errors.push(
          `${where}: lesson route "${item.lesson.route}" must look like /section/page/#anchor`,
        );
      }
      if (item.lesson.label.trim() === '') errors.push(`${where}: empty lesson label`);
    }
  }
  // Checklist.astro prefixes these with the checklist id to make HTML ids:
  // one per group, the summary heading, and per item the item, its hint, and
  // one radio button per rating. They must not collide on the page.
  const owners = new Map<string, string>([['summary', 'the summary heading']]);
  const claim = (suffix: string, owner: string) => {
    const previous = owners.get(suffix);
    if (previous !== undefined && previous !== owner) {
      errors.push(`${list.id}: HTML id "${list.id}-${suffix}" is used by ${previous} and ${owner}`);
    } else {
      owners.set(suffix, owner);
    }
  };
  for (const g of list.groups) claim(g.id, `group "${g.id}"`);
  for (const item of allItems(list)) {
    const owner = `item "${item.id}"`;
    for (const suffix of [item.id, `${item.id}-hint`, ...RATINGS.map((r) => `${item.id}-${r}`)]) {
      claim(suffix, owner);
    }
  }
  return errors;
}

/** Keeps only marks for items that still exist, with a known rating. */
export function reconcileRatings(
  itemIds: readonly string[],
  saved: Record<string, unknown>,
): Record<string, Rating> {
  const result: Record<string, Rating> = {};
  for (const id of itemIds) {
    if (Object.hasOwn(saved, id)) {
      const value = saved[id];
      if (isRating(value)) result[id] = value;
    }
  }
  return result;
}

export interface SummaryItem {
  id: string;
  statement: string;
  lesson: Pick<ChecklistLesson, 'route' | 'label'>;
}

export interface ChecklistSummary {
  total: number;
  counts: Record<Rating, number>;
  unmarked: number;
  /** Items marked "not yet", in checklist order. */
  notYet: SummaryItem[];
  /** Items marked "sometimes", in checklist order. */
  sometimes: SummaryItem[];
}

/** Counts the marks and lists the items, with their lessons, to revisit. */
export function summarizeChecklist(
  items: readonly SummaryItem[],
  ratings: Record<string, Rating>,
): ChecklistSummary {
  const counts: Record<Rating, number> = { 'not-yet': 0, sometimes: 0, confident: 0 };
  const notYet: SummaryItem[] = [];
  const sometimes: SummaryItem[] = [];
  for (const item of items) {
    const rating = Object.hasOwn(ratings, item.id) ? ratings[item.id] : undefined;
    if (!rating) continue;
    counts[rating] += 1;
    if (rating === 'not-yet') notYet.push(item);
    else if (rating === 'sometimes') sometimes.push(item);
  }
  const marked = counts['not-yet'] + counts.sometimes + counts.confident;
  return { total: items.length, counts, unmarked: items.length - marked, notYet, sometimes };
}

/** Every item of a checklist, in page order. */
export function allItems(list: Checklist): ChecklistItem[] {
  return list.groups.flatMap((g) => g.items);
}
