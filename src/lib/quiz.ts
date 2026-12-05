// Quiz data types, validation, and scoring (Phase 9). Pure functions, shared
// by the Quiz component (build time and browser) and the unit tests.

export interface QuizOption {
  /** Short ID, unique within its question, such as "a". */
  id: string;
  /** Option text. Backticks mark inline code. */
  text: string;
  /**
   * For a "fact" question, whether the option is right. For a "judgement"
   * question with one answer to choose, whether the option can be defended.
   */
  correct: boolean;
  /** Why this option is right or wrong, in a sentence or two. */
  explanation: string;
}

export interface QuizLesson {
  /** Curriculum page ID of the lesson, such as "CPP-05". */
  pageId: string;
  /** Site route without the base, optionally with an anchor: "/cpp/raii/#raii-the-destructor-does-the-cleanup". */
  route: string;
  /** Link text, such as "References, pointers, and ownership: Owners and observers". */
  label: string;
}

export interface QuizQuestion {
  /** Unique within the quiz, such as "q01". */
  id: string;
  /**
   * "fact": one answer follows from the rules on the lesson page.
   * "judgement": the answer depends on trade-offs stated in the question.
   */
  kind: 'fact' | 'judgement';
  /** "one": radio buttons. "many": checkboxes, choose every right option. */
  select: 'one' | 'many';
  prompt: string;
  options: QuizOption[];
  lesson: QuizLesson;
  /** Judgement questions with several defensible options: what decides between them. */
  note?: string;
}

export interface Quiz {
  /** Stable ID used in storage keys and element IDs, such as "cpp-and-modeling". */
  id: string;
  title: string;
  questions: QuizQuestion[];
}

const idPattern = /^[a-z0-9][a-z0-9-]*$/;

/** Returns every problem found in the quiz data; an empty list means valid. */
export function validateQuiz(quiz: Quiz): string[] {
  const errors: string[] = [];
  if (!idPattern.test(quiz.id)) errors.push(`quiz id "${quiz.id}" must be lower-case kebab-case`);
  if (quiz.questions.length === 0) errors.push(`${quiz.id}: no questions`);
  const questionIds = new Set<string>();
  for (const q of quiz.questions) {
    const where = `${quiz.id}/${q.id}`;
    if (!idPattern.test(q.id)) errors.push(`${where}: question id must be kebab-case`);
    if (questionIds.has(q.id)) errors.push(`${where}: duplicate question id`);
    questionIds.add(q.id);
    if (!q.prompt.trim()) errors.push(`${where}: empty prompt`);
    if (q.options.length < 2) errors.push(`${where}: needs at least two options`);
    const optionIds = new Set<string>();
    for (const o of q.options) {
      if (!idPattern.test(o.id)) errors.push(`${where}/${o.id}: option id must be kebab-case`);
      if (optionIds.has(o.id)) errors.push(`${where}/${o.id}: duplicate option id`);
      optionIds.add(o.id);
      if (!o.text.trim()) errors.push(`${where}/${o.id}: empty option text`);
      if (!o.explanation.trim()) errors.push(`${where}/${o.id}: option has no explanation`);
    }
    const right = q.options.filter((o) => o.correct).length;
    if (q.select === 'one' && q.kind === 'fact' && right !== 1) {
      errors.push(
        `${where}: a one-answer fact question needs exactly one correct option, has ${right}`,
      );
    }
    if (q.select === 'one' && q.kind === 'judgement') {
      if (right < 1) errors.push(`${where}: needs at least one defensible option`);
      if (right > 1 && !q.note?.trim()) {
        errors.push(`${where}: several defensible options need a note saying what decides`);
      }
    }
    if (q.select === 'many') {
      if (q.kind !== 'fact') errors.push(`${where}: choose-many questions must be fact questions`);
      if (right < 1 || right === q.options.length) {
        errors.push(`${where}: a choose-many question needs both right and wrong options`);
      }
    }
    if (!/^[A-Z]{2,3}-\d{2}$/.test(q.lesson.pageId)) {
      errors.push(`${where}: lesson pageId "${q.lesson.pageId}" is not a page ID`);
    }
    if (!/^\/[a-z0-9-/]*\/(#[a-z0-9_-]+)?$/.test(q.lesson.route)) {
      errors.push(
        `${where}: lesson route "${q.lesson.route}" must look like /section/page/#anchor`,
      );
    }
    if (!q.lesson.label.trim()) errors.push(`${where}: lesson link has no label`);
    const texts = [q.prompt, q.note ?? '', ...q.options.flatMap((o) => [o.text, o.explanation])];
    if (texts.some((t) => (t.split('`').length - 1) % 2 !== 0)) {
      errors.push(`${where}: unbalanced backticks`);
    }
  }
  return errors;
}

/** The parts of a question that scoring needs (also sent to the browser). */
export interface ScorableQuestion {
  kind: QuizQuestion['kind'];
  select: QuizQuestion['select'];
  options: readonly Pick<QuizOption, 'id' | 'correct'>[];
}

/** True when several options can be defended, so the page must say so. */
export function hasSeveralDefensible(q: ScorableQuestion): boolean {
  return q.kind === 'judgement' && q.options.filter((o) => o.correct).length > 1;
}

export interface QuestionResult {
  correct: boolean;
  /** Plain-language feedback, without the leading "Correct." or "Not quite." */
  message: string;
}

/** Scores one answer. `selected` holds option IDs; unknown IDs are ignored. */
export function scoreQuestion(q: ScorableQuestion, selected: readonly string[]): QuestionResult {
  const chosen = q.options.filter((o) => selected.includes(o.id));
  const rightIds = q.options.filter((o) => o.correct).map((o) => o.id);
  if (q.select === 'one') {
    const pick = chosen[0];
    if (!pick || chosen.length !== 1) {
      return { correct: false, message: 'Choose one answer first.' };
    }
    if (pick.correct) {
      return {
        correct: true,
        message: hasSeveralDefensible(q)
          ? 'Your answer can be defended. Other answers can be too; read why below.'
          : 'Read the explanations below to see why the other options do not fit.',
      };
    }
    return { correct: false, message: 'Read why each option is right or wrong below.' };
  }
  const rightChosen = chosen.filter((o) => o.correct).length;
  const wrongChosen = chosen.length - rightChosen;
  if (rightChosen === rightIds.length && wrongChosen === 0) {
    return { correct: true, message: `You chose all ${rightIds.length} right options.` };
  }
  if (chosen.length === 0) return { correct: false, message: 'Choose at least one option first.' };
  const parts = [`You chose ${rightChosen} of the ${rightIds.length} right options`];
  if (wrongChosen > 0)
    parts.push(`and ${wrongChosen} that ${wrongChosen === 1 ? 'is' : 'are'} not right`);
  return { correct: false, message: `${parts.join(' ')}. Read why below.` };
}

export interface StoredAnswer {
  selected: string[];
  correct: boolean;
}

/**
 * Checks saved answers against the current quiz: drops answers to removed
 * questions, option IDs that no longer exist, and answers that no longer fit
 * the question (empty, or several picks for a one-answer question), and
 * rescores the rest, so a changed answer key never leaves a stale verdict.
 */
export function reconcileAnswers(
  questions: readonly (ScorableQuestion & { id: string })[],
  answers: Readonly<Record<string, StoredAnswer>>,
): Record<string, StoredAnswer> {
  const result: Record<string, StoredAnswer> = {};
  for (const q of questions) {
    const answer = Object.hasOwn(answers, q.id) ? answers[q.id] : undefined;
    if (!answer) continue;
    const selected = q.options.map((o) => o.id).filter((id) => answer.selected.includes(id));
    if (selected.length === 0 || (q.select === 'one' && selected.length !== 1)) continue;
    result[q.id] = { selected, correct: scoreQuestion(q, selected).correct };
  }
  return result;
}

/** The parts of a question that the summary needs (also sent to the browser). */
export interface SummaryQuestion {
  id: string;
  lesson: Pick<QuizLesson, 'route' | 'label'>;
}

export interface QuizSummary {
  total: number;
  answered: number;
  correct: number;
  /** Lesson sections to revisit for questions answered wrongly, each listed once, in quiz order. */
  revisit: Pick<QuizLesson, 'route' | 'label'>[];
}

/** Summarizes saved answers; answers to questions no longer in the quiz are ignored. */
export function summarize(
  questions: readonly SummaryQuestion[],
  answers: Readonly<Record<string, StoredAnswer>>,
): QuizSummary {
  let answered = 0;
  let correct = 0;
  const revisit: QuizSummary['revisit'] = [];
  const seen = new Set<string>();
  for (const q of questions) {
    const answer = Object.hasOwn(answers, q.id) ? answers[q.id] : undefined;
    if (!answer) continue;
    answered += 1;
    if (answer.correct) {
      correct += 1;
    } else if (!seen.has(q.lesson.route)) {
      seen.add(q.lesson.route);
      revisit.push({ route: q.lesson.route, label: q.lesson.label });
    }
  }
  return { total: questions.length, answered, correct, revisit };
}

function escapeHtml(text: string): string {
  return text
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;');
}

/** Escapes text and turns `backtick` spans into <code> elements. */
export function inlineMarkup(text: string): string {
  return text
    .split('`')
    .map((part, i) => (i % 2 === 1 ? `<code>${escapeHtml(part)}</code>` : escapeHtml(part)))
    .join('');
}

/** Words shown next to an option once answers are revealed. */
export function optionVerdict(q: Pick<ScorableQuestion, 'kind'>, correct: boolean): string {
  if (q.kind === 'judgement') return correct ? 'Can be defended' : 'Hard to defend';
  return correct ? 'Right' : 'Not right';
}
