import { describe, expect, it } from 'vitest';
import {
  STORAGE_KEY,
  emptyState,
  isMarked,
  loadState,
  resetState,
  saveState,
  toggle,
  type StorageLike,
} from '../src/scripts/storage.ts';

function memoryStorage(): StorageLike & { data: Map<string, string> } {
  const data = new Map<string, string>();
  return {
    data,
    getItem: (k) => data.get(k) ?? null,
    setItem: (k, v) => void data.set(k, v),
    removeItem: (k) => void data.delete(k),
  };
}

const throwing: StorageLike = {
  getItem: () => {
    throw new Error('SecurityError');
  },
  setItem: () => {
    throw new Error('QuotaExceededError');
  },
  removeItem: () => {
    throw new Error('SecurityError');
  },
};

describe('reader state storage', () => {
  it('round-trips read marks and bookmarks under one versioned key', () => {
    const storage = memoryStorage();
    let state = toggle(emptyState(), 'read', 'CPP-01', 'Classes', new Date('2026-01-01'));
    state = toggle(state, 'bookmarks', 'CPP-02', 'Lifetime');
    expect(saveState(storage, state)).toBe(true);
    expect([...storage.data.keys()]).toEqual([STORAGE_KEY]);
    const loaded = loadState(storage);
    expect(isMarked(loaded, 'read', 'CPP-01')).toBe(true);
    expect(loaded.read['CPP-01']!.at).toBe('2026-01-01T00:00:00.000Z');
    expect(isMarked(loaded, 'bookmarks', 'CPP-02')).toBe(true);
  });

  it('toggles off and does not mutate the previous state', () => {
    const on = toggle(emptyState(), 'read', 'CPP-01', 'Classes');
    const off = toggle(on, 'read', 'CPP-01', 'Classes');
    expect(isMarked(on, 'read', 'CPP-01')).toBe(true);
    expect(isMarked(off, 'read', 'CPP-01')).toBe(false);
  });

  it('falls back to empty state for corrupted, wrong-shape, or other-version data', () => {
    const storage = memoryStorage();
    for (const raw of [
      '{not json',
      '[]',
      '{"version":2,"read":{},"bookmarks":{}}',
      '{"version":1,"read":{"A":1},"bookmarks":{}}',
    ]) {
      storage.data.set(STORAGE_KEY, raw);
      expect(loadState(storage)).toEqual(emptyState());
    }
  });

  it('tolerates disabled or throwing storage', () => {
    expect(loadState(null)).toEqual(emptyState());
    expect(saveState(null, emptyState())).toBe(false);
    expect(resetState(null)).toBe(false);
    expect(loadState(throwing)).toEqual(emptyState());
    expect(saveState(throwing, emptyState())).toBe(false);
    expect(resetState(throwing)).toBe(false);
  });

  it('reset removes all stored state', () => {
    const storage = memoryStorage();
    saveState(storage, toggle(emptyState(), 'bookmarks', 'X-01', 'X'));
    expect(resetState(storage)).toBe(true);
    expect(storage.data.size).toBe(0);
    expect(loadState(storage)).toEqual(emptyState());
  });
});
