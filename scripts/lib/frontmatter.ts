import { parse } from 'yaml';
import { pageMetadata } from '../../src/schemas/page.ts';
import type { PageRecord } from '../../src/schemas/cross-check.ts';

// Extracts YAML frontmatter and validates the project-specific fields.
export function parsePageFile(
  file: string,
  source: string,
): { page: PageRecord } | { errors: string[] } {
  const match = /^---\r?\n([\s\S]*?)\r?\n---/.exec(source);
  if (!match) return { errors: [`${file}: missing frontmatter`] };

  const data: unknown = parse(match[1]);
  const result = pageMetadata.safeParse(data);
  if (!result.success) {
    return {
      errors: result.error.issues.map(
        (issue) => `${file}: ${issue.path.join('.') || '(root)'}: ${issue.message}`,
      ),
    };
  }
  const draft = typeof data === 'object' && data !== null && 'draft' in data && data.draft === true;
  return { page: { file, draft, meta: result.data } };
}
