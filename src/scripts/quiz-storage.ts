// Quiz answers kept only in this browser's localStorage under one versioned
// key (decision D-007), separate from the reader state in storage.ts. Every
// function tolerates missing, blocked, full, or corrupted storage.
import type { StoredAnswer } from '../lib/quiz.ts';
import type { StorageLike } from './storage.ts';

export const QUIZ_STORAGE_KEY = 'lld:quiz-state:v1';

export interface QuizState {
  version: 1;
  /** Saved answers by quiz ID, then by question ID. */
  quizzes: Record<string, Record<string, StoredAnswer>>;
}

export function emptyQuizState(): QuizState {
  return { version: 1, quizzes: {} };
}

function isRecord(value: unknown): value is Record<string, unknown> {
  return typeof value === 'object' && value !== null && !Array.isArray(value);
}

function isAnswer(value: unknown): value is StoredAnswer {
  return (
    isRecord(value) &&
    typeof value.correct === 'boolean' &&
    Array.isArray(value.selected) &&
    value.selected.every((s) => typeof s === 'string')
  );
}

/** Reads state; unknown versions or corrupted data fall back to empty state. */
export function loadQuizState(storage: StorageLike | null): QuizState {
  if (!storage) return emptyQuizState();
  try {
    const raw = storage.getItem(QUIZ_STORAGE_KEY);
    if (!raw) return emptyQuizState();
    const parsed: unknown = JSON.parse(raw);
    if (
      isRecord(parsed) &&
      parsed.version === 1 &&
      isRecord(parsed.quizzes) &&
      Object.values(parsed.quizzes).every((q) => isRecord(q) && Object.values(q).every(isAnswer))
    ) {
      return parsed as unknown as QuizState;
    }
  } catch {
    // Corrupted JSON or blocked access: start fresh.
  }
  return emptyQuizState();
}

/** Returns false if the state could not be written (blocked or full). */
export function saveQuizState(storage: StorageLike | null, state: QuizState): boolean {
  if (!storage) return false;
  try {
    storage.setItem(QUIZ_STORAGE_KEY, JSON.stringify(state));
    return true;
  } catch {
    return false;
  }
}

/** Returns a new state with one answer recorded. */
export function recordAnswer(
  state: QuizState,
  quizId: string,
  questionId: string,
  answer: StoredAnswer,
): QuizState {
  const quiz = Object.hasOwn(state.quizzes, quizId) ? state.quizzes[quizId]! : {};
  return { ...state, quizzes: { ...state.quizzes, [quizId]: { ...quiz, [questionId]: answer } } };
}

/** Returns a new state with one quiz's answers replaced. */
export function withQuizAnswers(
  state: QuizState,
  quizId: string,
  answers: Record<string, StoredAnswer>,
): QuizState {
  return { ...state, quizzes: { ...state.quizzes, [quizId]: answers } };
}

/** Saved answers for one quiz (empty if none). */
export function answersFor(state: QuizState, quizId: string): Record<string, StoredAnswer> {
  return Object.hasOwn(state.quizzes, quizId) ? state.quizzes[quizId]! : {};
}

/** Removes one quiz's answers. Returns false if storage could not be written. */
export function resetQuiz(storage: StorageLike | null, quizId: string): boolean {
  const state = loadQuizState(storage);
  const quizzes = { ...state.quizzes };
  delete quizzes[quizId];
  return saveQuizState(storage, { ...state, quizzes });
}

/** Removes every quiz's answers (used by the global reset on "My progress"). */
export function resetAllQuizzes(storage: StorageLike | null): boolean {
  if (!storage) return false;
  try {
    storage.removeItem(QUIZ_STORAGE_KEY);
    return true;
  } catch {
    return false;
  }
}
