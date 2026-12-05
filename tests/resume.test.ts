import { describe, expect, it } from 'vitest';
import { resumeSummary, type ResumeLesson } from '../src/lib/resume.ts';

const lesson = (pageId: string): ResumeLesson => ({
  pageId,
  title: `Title ${pageId}`,
  href: `/${pageId.toLowerCase()}/`,
  section: 'Section',
});

const lessons = ['A-01', 'A-02', 'A-03', 'B-01'].map(lesson);
const at = { title: 'x', at: '2026-01-01T00:00:00Z' };

describe('resumeSummary', () => {
  it('returns nothing for a reader who has read nothing', () => {
    expect(resumeSummary(lessons, {})).toBeUndefined();
  });

  it('ignores read marks for pages that are no longer published', () => {
    expect(resumeSummary(lessons, { 'Z-09': at })).toBeUndefined();
  });

  it('suggests the lesson after the furthest one read', () => {
    const s = resumeSummary(lessons, { 'A-01': at, 'A-03': at });
    expect(s).toEqual({ read: 2, total: 4, next: lessons[3] });
  });

  it('goes back to the first gap when everything after the furthest is read', () => {
    const s = resumeSummary(lessons, { 'A-01': at, 'A-03': at, 'B-01': at });
    expect(s?.next).toEqual(lessons[1]);
  });

  it('has no next lesson when all are read', () => {
    const all = Object.fromEntries(lessons.map((l) => [l.pageId, at]));
    expect(resumeSummary(lessons, all)).toEqual({ read: 4, total: 4, next: undefined });
  });
});
