// Engineering Deep Dive: which segment of the site switch (SiteTitle.astro) is this site.
// Canonical copy: hub/switcher/starlight/. Change only CURRENT_SITE per site: 'dsa' | 'lld' | 'sd'.
export const CURRENT_SITE = 'lld';

// Where the switch links. Production by default; a preview build can point them at preview deployments with
// EDD_URL_HUB / EDD_URL_DSA / EDD_URL_LLD / EDD_URL_SD (read at build time).
const env = (typeof process !== 'undefined' && process.env) || {};
export const SITE_URLS = {
	hub: env.EDD_URL_HUB || 'https://engineeringdeepdive.com/',
	dsa: env.EDD_URL_DSA || 'https://dsa.engineeringdeepdive.com/',
	lld: env.EDD_URL_LLD || 'https://lld.engineeringdeepdive.com/',
	sd: env.EDD_URL_SD || 'https://sysdesign.engineeringdeepdive.com/',
};
