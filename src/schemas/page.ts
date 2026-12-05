import { z } from 'astro/zod';
import { sectionIds } from '../data/sections.ts';

// Project-specific frontmatter fields, merged into Starlight's docs schema.
// Field meanings: docs/technical-plan.md §4 and docs/content-standard.md §9.

// Section IDs come from src/data/sections.ts (single source of truth).
export const sections = sectionIds;

export const pageIdPattern = /^(ORI|CPP|MOD|REQ|PRN|PAT|ARC|ADV|TST|PRC|CS|SUP|DEV)-\d{2}$/;

const pageId = z.string().regex(pageIdPattern, 'pageId must look like "CPP-05"');

export const provenance = z.object({
  sources: z.array(
    z.object({
      title: z.string().min(1),
      url: z.url().optional(),
      note: z.string().optional(),
    }),
  ),
  notes: z.string().optional(),
});

export const pageMetadata = z.object({
  pageId,
  section: z.enum(sections),
  difficulty: z.enum(['beginner', 'intermediate', 'advanced']),
  prerequisites: z.array(pageId).default([]),
  related: z.array(pageId).default([]),
  concepts: z.array(z.string().min(1)).default([]),
  contentStatus: z.enum(['not-started', 'draft', 'review', 'complete']),
  reviewStatus: z.enum(['not-reviewed', 'reviewed', 'needs-changes']),
  cppStatus: z.enum(['n/a', 'not-validated', 'partial', 'validated']),
  provenance,
  fixture: z.boolean().default(false),
});

export type PageMetadata = z.infer<typeof pageMetadata>;
