// "Continue reading" on the home page: given the lessons in reading order
// and the pages the reader has marked as read, finds the next unread one.

export interface ResumeLesson {
  pageId: string;
  title: string;
  href: string;
  section: string;
}

export interface ResumeSummary {
  read: number;
  total: number;
  /** The first unread lesson after the furthest one read, or else the first unread one; undefined if all are read. */
  next?: ResumeLesson;
}

/**
 * Returns undefined when nothing published has been read, so a first-time
 * reader sees no "welcome back" message. Pages read that are no longer
 * published are ignored.
 */
export function resumeSummary(
  lessons: readonly ResumeLesson[],
  read: Readonly<Record<string, unknown>>,
): ResumeSummary | undefined {
  const isRead = (l: ResumeLesson) => Object.hasOwn(read, l.pageId);
  const count = lessons.filter(isRead).length;
  if (count === 0) return undefined;
  let last = -1;
  lessons.forEach((l, i) => {
    if (isRead(l)) last = i;
  });
  // Prefer the next unread lesson after the furthest one read; if the
  // reader skipped ahead and everything after is read, go back to the
  // first gap.
  const next = lessons.slice(last + 1).find((l) => !isRead(l)) ?? lessons.find((l) => !isRead(l));
  return { read: count, total: lessons.length, next };
}
