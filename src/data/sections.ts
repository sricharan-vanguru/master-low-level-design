// Section order and labels for navigation. Reading order follows
// docs/curriculum.md ("Final reading order"). Pages declare their section in
// frontmatter; the sidebar, breadcrumbs, and previous/next links are derived
// from that metadata (src/route-data.ts).

export interface SectionInfo {
  id: string;
  label: string;
  /** Content folder under src/content/docs/. */
  directory: string;
  /** One sentence for the home page's section overview. */
  summary?: string;
  /** Only shown in the dev server (development fixtures). */
  devOnly?: boolean;
}

export const sectionList = [
  {
    id: 'orientation',
    label: 'Orientation',
    directory: 'orientation',
    summary:
      'What low-level design is, the five-step delivery framework, how to read the examples, and a reading path for your background.',
  },
  {
    id: 'cpp',
    label: 'C++ foundations',
    directory: 'cpp',
    summary:
      'The C++ that design depends on: object lifetime, explicit ownership, RAII, smart pointers, interfaces, and value semantics.',
  },
  {
    id: 'modeling',
    label: 'Modeling',
    directory: 'modeling',
    summary:
      'Finding classes, data members, and member functions; invariants, relationships, and lifecycles; outlines, traces, and state diagrams.',
  },
  {
    id: 'requirements',
    label: 'Requirements',
    directory: 'requirements',
    summary:
      'Turning a vague request into clarifying questions, assumptions, use cases, acceptance criteria, and a traceable list.',
  },
  {
    id: 'principles',
    label: 'Design principles',
    directory: 'principles',
    summary:
      'Cohesion, coupling, SOLID, DRY, KISS, and YAGNI, each with what it costs when it is pushed too far.',
  },
  {
    id: 'patterns',
    label: 'Design patterns',
    directory: 'patterns',
    summary:
      'The classic patterns in modern C++: the problem first, the pattern second, and when a plain function or value type is better.',
  },
  {
    id: 'architecture',
    label: 'Architecture',
    directory: 'architecture',
    summary:
      'From classes to components: layers, ports and adapters, composition roots, repositories, and choosing among them.',
  },
  {
    id: 'advanced',
    label: 'Advanced design',
    directory: 'advanced',
    summary:
      'Ownership graphs, thread safety, deadlocks, exception safety, idempotency, performance, and stable API boundaries.',
  },
  {
    id: 'testing',
    label: 'Testing and evolution',
    directory: 'testing',
    summary:
      'Testing strategy, test doubles and seams, and changing a design safely, in small steps, as requirements move.',
  },
  {
    id: 'practice',
    label: 'Practice',
    directory: 'practice',
    summary: 'Quizzes, guided design walkthroughs, and a design-readiness checklist.',
  },
  {
    id: 'case-studies',
    label: 'Case studies',
    directory: 'case-studies',
    summary:
      'Complete designs, from a one-line request to tested C++, with the changes that follow and how to present them in an interview.',
  },
  { id: 'support', label: 'Reference', directory: '' },
  { id: 'dev', label: 'Development fixtures', directory: 'dev', devOnly: true },
] as const satisfies readonly SectionInfo[];

export type SectionId = (typeof sectionList)[number]['id'];

export const sectionIds = sectionList.map((s) => s.id) as [SectionId, ...SectionId[]];

export function sectionInfo(id: string): SectionInfo | undefined {
  return sectionList.find((s) => s.id === id);
}
