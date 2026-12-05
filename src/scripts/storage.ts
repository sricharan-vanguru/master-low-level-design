// Reader state (read pages, bookmarks) kept only in this browser's
// localStorage under one versioned key (decision D-007). Every function
// tolerates missing, blocked, full, or corrupted storage.

export const STORAGE_KEY = 'lld:reader-state:v1';

export interface PageRef {
  title: string;
  /** ISO timestamp of when the reader marked the page. */
  at: string;
}

export interface ReaderState {
  version: 1;
  read: Record<string, PageRef>;
  bookmarks: Record<string, PageRef>;
}

export type Kind = 'read' | 'bookmarks';

export type StorageLike = Pick<Storage, 'getItem' | 'setItem' | 'removeItem'>;

export function emptyState(): ReaderState {
  return { version: 1, read: {}, bookmarks: {} };
}

/** Returns usable storage, or null when it is disabled or blocked. */
export function getStorage(): StorageLike | null {
  try {
    const storage = globalThis.localStorage;
    if (!storage) return null;
    const probe = `${STORAGE_KEY}:probe`;
    storage.setItem(probe, '1');
    storage.removeItem(probe);
    return storage;
  } catch {
    return null;
  }
}

function isPageRefMap(value: unknown): value is Record<string, PageRef> {
  if (typeof value !== 'object' || value === null || Array.isArray(value)) return false;
  return Object.values(value).every(
    (ref) =>
      typeof ref === 'object' &&
      ref !== null &&
      typeof (ref as PageRef).title === 'string' &&
      typeof (ref as PageRef).at === 'string',
  );
}

/** Reads state; unknown versions or corrupted data fall back to empty state. */
export function loadState(storage: StorageLike | null): ReaderState {
  if (!storage) return emptyState();
  try {
    const raw = storage.getItem(STORAGE_KEY);
    if (!raw) return emptyState();
    const parsed: unknown = JSON.parse(raw);
    if (
      typeof parsed === 'object' &&
      parsed !== null &&
      (parsed as ReaderState).version === 1 &&
      isPageRefMap((parsed as ReaderState).read) &&
      isPageRefMap((parsed as ReaderState).bookmarks)
    ) {
      return parsed as ReaderState;
    }
  } catch {
    // Corrupted JSON or blocked access: start fresh.
  }
  return emptyState();
}

/** Returns false if the state could not be written (blocked or full). */
export function saveState(storage: StorageLike | null, state: ReaderState): boolean {
  if (!storage) return false;
  try {
    storage.setItem(STORAGE_KEY, JSON.stringify(state));
    return true;
  } catch {
    return false;
  }
}

export function isMarked(state: ReaderState, kind: Kind, pageId: string): boolean {
  return Object.hasOwn(state[kind], pageId);
}

/** Returns a new state with the page added to or removed from `kind`. */
export function toggle(
  state: ReaderState,
  kind: Kind,
  pageId: string,
  title: string,
  now: Date = new Date(),
): ReaderState {
  const entries = { ...state[kind] };
  if (Object.hasOwn(entries, pageId)) delete entries[pageId];
  else entries[pageId] = { title, at: now.toISOString() };
  return { ...state, [kind]: entries };
}

export function resetState(storage: StorageLike | null): boolean {
  if (!storage) return false;
  try {
    storage.removeItem(STORAGE_KEY);
    return true;
  } catch {
    return false;
  }
}

/** Event fired on window after this page changes the reader state. */
export const CHANGE_EVENT = 'lld:reader-state-change';
