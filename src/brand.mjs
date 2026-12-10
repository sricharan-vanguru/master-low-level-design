// Engineering Deep Dive: the umbrella brand shared by the DSA, Low-Level Design and System Design sites.
// The same list is mirrored in the other two sites (dsa: src/brand.mjs, sysdesign: src/lib/brand.ts).
// Non-live entries render as a disabled "Soon" item instead of a broken link.
export const BRAND = {
	name: 'Engineering Deep Dive',
	short: 'EDD',
	hub: { href: 'https://engineeringdeepdive.com/', live: true }, // set to false until the hub is deployed
};

export const CURRENT_SITE = 'lld';

export const SITES = [
	{ id: 'dsa', label: 'DSA', name: 'Data Structures & Algorithms', href: 'https://dsa.engineeringdeepdive.com/', live: true },
	{ id: 'lld', label: 'LLD', name: 'Low-Level Design', href: 'https://lld.engineeringdeepdive.com/', live: true },
	{ id: 'sd', label: 'System Design', name: 'System Design', href: 'https://sysdesign.engineeringdeepdive.com/', live: true },
];
