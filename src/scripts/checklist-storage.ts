// Self-assessment marks kept only in this browser's localStorage under one
// versioned key (decision D-007), separate from the reader state and the
// quiz answers. Every function tolerates missing, blocked, full, or
// corrupted storage.
import { isRating, type Rating } from '../lib/checklist.ts';
import type { StorageLike } from './storage.ts';

export const CHECKLIST_STORAGE_KEY = 'lld:checklist-state:v1';

export interface ChecklistState {
  version: 1;
  /** Saved marks by checklist ID, then by item ID. */
  checklists: Record<string, Record<string, Rating>>;
}

export function emptyChecklistState(): ChecklistState {
  return { version: 1, checklists: {} };
}

function isRecord(value: unknown): value is Record<string, unknown> {
  return typeof value === 'object' && value !== null && !Array.isArray(value);
}

/** Reads state; unknown versions or corrupted data fall back to empty state. */
export function loadChecklistState(storage: StorageLike | null): ChecklistState {
  if (!storage) return emptyChecklistState();
  try {
    const raw = storage.getItem(CHECKLIST_STORAGE_KEY);
    if (!raw) return emptyChecklistState();
    const parsed: unknown = JSON.parse(raw);
    if (
      isRecord(parsed) &&
      parsed.version === 1 &&
      isRecord(parsed.checklists) &&
      Object.values(parsed.checklists).every((c) => isRecord(c) && Object.values(c).every(isRating))
    ) {
      return parsed as unknown as ChecklistState;
    }
  } catch {
    // Corrupted JSON or blocked access: start fresh.
  }
  return emptyChecklistState();
}

/** Returns false if the state could not be written (blocked or full). */
export function saveChecklistState(storage: StorageLike | null, state: ChecklistState): boolean {
  if (!storage) return false;
  try {
    storage.setItem(CHECKLIST_STORAGE_KEY, JSON.stringify(state));
    return true;
  } catch {
    return false;
  }
}

/** Saved marks for one checklist (empty if none). */
export function ratingsFor(state: ChecklistState, checklistId: string): Record<string, Rating> {
  return Object.hasOwn(state.checklists, checklistId) ? state.checklists[checklistId]! : {};
}

/** Returns a new state with one checklist's marks replaced. */
export function withRatings(
  state: ChecklistState,
  checklistId: string,
  ratings: Record<string, Rating>,
): ChecklistState {
  return { ...state, checklists: { ...state.checklists, [checklistId]: ratings } };
}

/** Returns a new state with one item's mark recorded. */
export function recordRating(
  state: ChecklistState,
  checklistId: string,
  itemId: string,
  rating: Rating,
): ChecklistState {
  return withRatings(state, checklistId, { ...ratingsFor(state, checklistId), [itemId]: rating });
}

/** Removes one checklist's marks. Returns false if storage could not be written. */
export function resetChecklist(storage: StorageLike | null, checklistId: string): boolean {
  const state = loadChecklistState(storage);
  const checklists = { ...state.checklists };
  delete checklists[checklistId];
  return saveChecklistState(storage, { ...state, checklists });
}

/** Removes every checklist's marks (used by the global reset on "My progress"). */
export function resetAllChecklists(storage: StorageLike | null): boolean {
  if (!storage) return false;
  try {
    storage.removeItem(CHECKLIST_STORAGE_KEY);
    return true;
  } catch {
    return false;
  }
}
