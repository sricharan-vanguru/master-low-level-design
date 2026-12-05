import { defineCollection } from 'astro:content';
import { docsLoader, i18nLoader } from '@astrojs/starlight/loaders';
import { docsSchema, i18nSchema } from '@astrojs/starlight/schema';
import { pageMetadata } from './schemas/page';

export const collections = {
  docs: defineCollection({
    loader: docsLoader(),
    schema: docsSchema({ extend: pageMetadata }),
  }),
  // UI string overrides (src/content/i18n/en.json), e.g. the empty search state.
  i18n: defineCollection({ loader: i18nLoader(), schema: i18nSchema() }),
};
