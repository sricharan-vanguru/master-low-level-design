import { readFileSync } from 'node:fs';
import { join, relative } from 'node:path';
import { describe, expect, it } from 'vitest';
import { routeForFile } from '../scripts/lib/coverage.ts';
import { listPages } from '../scripts/lib/content-files.ts';
import { architectureAdvancedTestingQuiz } from '../src/data/quizzes/architecture-advanced-testing.ts';
import { cppAndModelingQuiz } from '../src/data/quizzes/cpp-and-modeling.ts';
import { requirementsPrinciplesPatternsQuiz } from '../src/data/quizzes/requirements-principles-patterns.ts';
import {
  hasSeveralDefensible,
  inlineMarkup,
  optionVerdict,
  reconcileAnswers,
  scoreQuestion,
  summarize,
  validateQuiz,
  type Quiz,
  type QuizQuestion,
} from '../src/lib/quiz.ts';
import {
  QUIZ_STORAGE_KEY,
  answersFor,
  emptyQuizState,
  loadQuizState,
  recordAnswer,
  resetAllQuizzes,
  resetQuiz,
  saveQuizState,
  withQuizAnswers,
} from '../src/scripts/quiz-storage.ts';
import { STORAGE_KEY, type StorageLike } from '../src/scripts/storage.ts';

const quizzes: Quiz[] = [
  cppAndModelingQuiz,
  requirementsPrinciplesPatternsQuiz,
  architectureAdvancedTestingQuiz,
];

const docs = join(process.cwd(), 'src/content/docs');
// Route → pageId and contentStatus for every content page.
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

describe('quiz data', () => {
  for (const quiz of quizzes) {
    it(`${quiz.id} passes validation`, () => {
      expect(validateQuiz(quiz)).toEqual([]);
    });

    it(`${quiz.id} links every question to an existing, finished lesson with the right page ID`, () => {
      for (const q of quiz.questions) {
        const route = q.lesson.route.split('#')[0]!;
        const page = pages.get(route);
        expect(page, `${q.id}: ${route} is not a content page`).toBeDefined();
        expect(page!.pageId, `${q.id}: ${route}`).toBe(q.lesson.pageId);
        expect(page!.status, `${q.id}: ${route} is not complete`).toBe('complete');
        expect(q.lesson.route, `${q.id}: link to the section, not only the page`).toContain('#');
      }
    });

    it(`${quiz.id} has no lone one-letter words that break the search check`, () => {
      // Pagefind falls back to prefix matches; see scripts/check-search.ts.
      for (const q of quiz.questions) {
        const text = [q.prompt, q.note ?? '', ...q.options.flatMap((o) => [o.text, o.explanation])]
          .join(' ')
          .replace(/`[^`]*`/g, ' ');
        expect(text, q.id).not.toMatch(/(^|[^\w’'])[qjzvwk]([^\w’']|$)/i);
      }
    });
  }

  it('the C++ and modeling quiz covers both sections with about twenty questions', () => {
    const ids = cppAndModelingQuiz.questions.map((q) => q.lesson.pageId);
    expect(ids.length).toBeGreaterThanOrEqual(18);
    expect(ids.length).toBeLessThanOrEqual(24);
    expect(ids.some((id) => id.startsWith('CPP-'))).toBe(true);
    expect(ids.some((id) => id.startsWith('MOD-'))).toBe(true);
  });

  it('the requirements, principles, and patterns quiz covers all three sections', () => {
    const qs = requirementsPrinciplesPatternsQuiz.questions;
    expect(qs.length).toBeGreaterThanOrEqual(20);
    expect(qs.length).toBeLessThanOrEqual(28);
    for (const prefix of ['REQ-', 'PRN-', 'PAT-']) {
      expect(
        qs.some((q) => q.lesson.pageId.startsWith(prefix)),
        prefix,
      ).toBe(true);
    }
    // Judgement questions that accept more than one defended answer.
    expect(qs.filter((q) => hasSeveralDefensible(q)).length).toBeGreaterThanOrEqual(3);
  });

  it('the architecture, advanced design, and testing quiz covers all three sections', () => {
    const qs = architectureAdvancedTestingQuiz.questions;
    expect(qs.length).toBeGreaterThanOrEqual(18);
    expect(qs.length).toBeLessThanOrEqual(24);
    for (const prefix of ['ARC-', 'ADV-', 'TST-']) {
      expect(
        qs.some((q) => q.lesson.pageId.startsWith(prefix)),
        prefix,
      ).toBe(true);
    }
  });

  it('quiz ids are unique across quizzes', () => {
    const ids = quizzes.map((quiz) => quiz.id);
    expect(new Set(ids).size).toBe(ids.length);
  });
});

function question(overrides: Partial<QuizQuestion>): QuizQuestion {
  return {
    id: 'q01',
    kind: 'fact',
    select: 'one',
    prompt: 'Which?',
    lesson: { pageId: 'CPP-06', route: '/cpp/raii/#x', label: 'RAII' },
    options: [
      { id: 'a', text: 'Right', correct: true, explanation: 'Because.' },
      { id: 'b', text: 'Wrong', correct: false, explanation: 'Because not.' },
    ],
    ...overrides,
  };
}

const quizOf = (...questions: QuizQuestion[]): Quiz => ({ id: 'test', title: 'Test', questions });

describe('quiz validation', () => {
  it('rejects a missing explanation and a wrong number of correct options', () => {
    const noExplanation = question({
      options: [
        { id: 'a', text: 'Right', correct: true, explanation: ' ' },
        { id: 'b', text: 'Wrong', correct: false, explanation: 'No.' },
      ],
    });
    const twoRight = question({
      id: 'q02',
      options: [
        { id: 'a', text: 'One', correct: true, explanation: 'Yes.' },
        { id: 'b', text: 'Two', correct: true, explanation: 'Yes.' },
      ],
    });
    expect(validateQuiz(quizOf(noExplanation, twoRight))).toEqual([
      'test/q01/a: option has no explanation',
      'test/q02: a one-answer fact question needs exactly one correct option, has 2',
    ]);
  });

  it('allows several defensible options only in a judgement question with a note', () => {
    const options = [
      { id: 'a', text: 'One', correct: true, explanation: 'Yes.' },
      { id: 'b', text: 'Two', correct: true, explanation: 'Also.' },
      { id: 'c', text: 'Three', correct: false, explanation: 'No.' },
    ];
    expect(validateQuiz(quizOf(question({ kind: 'judgement', options })))).toEqual([
      'test/q01: several defensible options need a note saying what decides',
    ]);
    expect(
      validateQuiz(quizOf(question({ kind: 'judgement', options, note: 'Depends.' }))),
    ).toEqual([]);
  });

  it('rejects choose-many questions with no wrong option, duplicate IDs, and bad routes', () => {
    const allRight = question({
      select: 'many',
      options: [
        { id: 'a', text: 'One', correct: true, explanation: 'Yes.' },
        { id: 'a', text: 'Two', correct: true, explanation: 'Yes.' },
      ],
      lesson: { pageId: 'CPP-06', route: 'cpp/raii', label: 'RAII' },
    });
    expect(validateQuiz(quizOf(allRight))).toEqual([
      'test/q01/a: duplicate option id',
      'test/q01: a choose-many question needs both right and wrong options',
      'test/q01: lesson route "cpp/raii" must look like /section/page/#anchor',
    ]);
  });

  it('rejects unbalanced backticks', () => {
    expect(validateQuiz(quizOf(question({ prompt: 'Is `int a key?' })))).toEqual([
      'test/q01: unbalanced backticks',
    ]);
  });
});

describe('quiz scoring', () => {
  it('scores a one-answer question', () => {
    const q = question({});
    expect(scoreQuestion(q, ['a']).correct).toBe(true);
    expect(scoreQuestion(q, ['b']).correct).toBe(false);
    expect(scoreQuestion(q, [])).toEqual({ correct: false, message: 'Choose one answer first.' });
  });

  it('accepts any defensible option and says other answers can be defended', () => {
    const q = question({
      kind: 'judgement',
      note: 'Depends.',
      options: [
        { id: 'a', text: 'One', correct: true, explanation: 'Yes.' },
        { id: 'b', text: 'Two', correct: true, explanation: 'Also.' },
        { id: 'c', text: 'Three', correct: false, explanation: 'No.' },
      ],
    });
    expect(scoreQuestion(q, ['b'])).toEqual({
      correct: true,
      message: 'Your answer can be defended. Other answers can be too; read why below.',
    });
    expect(scoreQuestion(q, ['c']).correct).toBe(false);
    expect(optionVerdict(q, true)).toBe('Can be defended');
    expect(optionVerdict(question({}), false)).toBe('Not right');
  });

  it('needs exactly the right set in a choose-many question, and says what was missed', () => {
    const q = question({
      select: 'many',
      options: [
        { id: 'a', text: 'One', correct: true, explanation: 'Yes.' },
        { id: 'b', text: 'Two', correct: true, explanation: 'Yes.' },
        { id: 'c', text: 'Three', correct: false, explanation: 'No.' },
      ],
    });
    expect(scoreQuestion(q, ['b', 'a'])).toEqual({
      correct: true,
      message: 'You chose all 2 right options.',
    });
    expect(scoreQuestion(q, ['a'])).toEqual({
      correct: false,
      message: 'You chose 1 of the 2 right options. Read why below.',
    });
    expect(scoreQuestion(q, ['a', 'b', 'c'])).toEqual({
      correct: false,
      message: 'You chose 2 of the 2 right options and 1 that is not right. Read why below.',
    });
  });

  it('summarizes answers with the lesson sections to revisit, each once, in quiz order', () => {
    const lesson = (route: string) => ({ pageId: 'CPP-01', route, label: route });
    const qs = [
      question({ id: 'q1', lesson: lesson('/cpp/a/#x') }),
      question({ id: 'q2', lesson: lesson('/cpp/b/#y') }),
      question({ id: 'q3', lesson: lesson('/cpp/a/#x') }),
      question({ id: 'q4', lesson: lesson('/cpp/c/#z') }),
    ];
    const summary = summarize(qs, {
      q3: { selected: ['b'], correct: false },
      q2: { selected: ['a'], correct: true },
      q1: { selected: ['b'], correct: false },
      gone: { selected: ['a'], correct: false },
    });
    expect(summary).toEqual({
      total: 4,
      answered: 3,
      correct: 1,
      revisit: [{ route: '/cpp/a/#x', label: '/cpp/a/#x' }],
    });
  });

  it('escapes HTML and marks inline code', () => {
    expect(inlineMarkup('Use `std::vector<T>` & <b>')).toBe(
      'Use <code>std::vector&lt;T&gt;</code> &amp; &lt;b&gt;',
    );
  });
});

function memoryStorage(): StorageLike & { data: Map<string, string> } {
  const data = new Map<string, string>();
  return {
    data,
    getItem: (k) => data.get(k) ?? null,
    setItem: (k, v) => void data.set(k, v),
    removeItem: (k) => void data.delete(k),
  };
}

describe('quiz storage', () => {
  it('round-trips answers under one versioned key, separate from reader state', () => {
    const storage = memoryStorage();
    storage.data.set(STORAGE_KEY, '{"version":1,"read":{},"bookmarks":{}}');
    let state = recordAnswer(emptyQuizState(), 'one', 'q01', { selected: ['a'], correct: true });
    state = recordAnswer(state, 'two', 'q01', { selected: ['b'], correct: false });
    expect(saveQuizState(storage, state)).toBe(true);
    expect([...storage.data.keys()].sort()).toEqual([STORAGE_KEY, QUIZ_STORAGE_KEY].sort());
    expect(answersFor(loadQuizState(storage), 'one')).toEqual({
      q01: { selected: ['a'], correct: true },
    });
  });

  it('resets one quiz, or all quizzes, without touching reader state', () => {
    const storage = memoryStorage();
    storage.data.set(STORAGE_KEY, 'reader');
    let state = recordAnswer(emptyQuizState(), 'one', 'q01', { selected: ['a'], correct: true });
    state = recordAnswer(state, 'two', 'q01', { selected: ['b'], correct: false });
    saveQuizState(storage, state);
    expect(resetQuiz(storage, 'one')).toBe(true);
    expect(answersFor(loadQuizState(storage), 'one')).toEqual({});
    expect(answersFor(loadQuizState(storage), 'two')).not.toEqual({});
    expect(resetAllQuizzes(storage)).toBe(true);
    expect(storage.data.has(QUIZ_STORAGE_KEY)).toBe(false);
    expect(storage.data.get(STORAGE_KEY)).toBe('reader');
  });

  it('falls back to empty state for corrupted, wrong-shape, or other-version data', () => {
    const storage = memoryStorage();
    for (const raw of [
      '{not json',
      '[]',
      '{"version":2,"quizzes":{}}',
      '{"version":1,"quizzes":{"one":{"q01":{"selected":"a","correct":true}}}}',
    ]) {
      storage.data.set(QUIZ_STORAGE_KEY, raw);
      expect(loadQuizState(storage)).toEqual(emptyQuizState());
    }
  });

  it('tolerates missing or throwing storage', () => {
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
    expect(loadQuizState(null)).toEqual(emptyQuizState());
    expect(loadQuizState(throwing)).toEqual(emptyQuizState());
    expect(saveQuizState(throwing, emptyQuizState())).toBe(false);
    expect(resetQuiz(null, 'one')).toBe(false);
    expect(resetAllQuizzes(throwing)).toBe(false);
  });

  it('saving from current storage keeps another quiz’s answers and its reset', () => {
    const storage = memoryStorage();
    // Two quizzes on one page: each keeps its own answers in memory.
    let first = recordAnswer(emptyQuizState(), 'one', 'q01', { selected: ['a'], correct: true });
    saveQuizState(storage, first);
    let second = withQuizAnswers(loadQuizState(storage), 'two', {});
    second = recordAnswer(second, 'two', 'q01', { selected: ['b'], correct: false });
    saveQuizState(storage, second);
    resetQuiz(storage, 'two');
    first = recordAnswer(
      withQuizAnswers(loadQuizState(storage), 'one', answersFor(first, 'one')),
      'one',
      'q02',
      { selected: ['c'], correct: true },
    );
    saveQuizState(storage, first);
    const stored = loadQuizState(storage);
    expect(Object.keys(answersFor(stored, 'one')).sort()).toEqual(['q01', 'q02']);
    expect(answersFor(stored, 'two')).toEqual({});
  });
});

describe('reconciling saved answers', () => {
  const questions = [
    {
      id: 'q01',
      kind: 'fact' as const,
      select: 'one' as const,
      options: [
        { id: 'a', correct: false },
        { id: 'b', correct: true },
      ],
    },
    {
      id: 'q02',
      kind: 'fact' as const,
      select: 'many' as const,
      options: [
        { id: 'a', correct: true },
        { id: 'b', correct: true },
        { id: 'c', correct: false },
      ],
    },
  ];

  it('rescores against the current key and drops answers that no longer fit', () => {
    expect(
      reconcileAnswers(questions, {
        q01: { selected: ['b'], correct: false },
        q02: { selected: ['a', 'b', 'gone'], correct: false },
        removed: { selected: ['a'], correct: true },
      }),
    ).toEqual({
      q01: { selected: ['b'], correct: true },
      q02: { selected: ['a', 'b'], correct: true },
    });
    expect(
      reconcileAnswers(questions, {
        q01: { selected: ['a', 'b'], correct: true },
        q02: { selected: ['gone'], correct: true },
      }),
    ).toEqual({});
  });
});
