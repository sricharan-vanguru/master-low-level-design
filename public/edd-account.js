/* Engineering Deep Dive accounts and synced progress (canonical: hub/switcher/edd-account.js; copy it verbatim
   into each site's public/ as edd-account.js). Needs edd-theme.css for its colours.

   Load with: <script src="/edd-account.js" data-site="dsa|lld|sd|hub" defer></script>

   - Header: a "Sign in" link after the theme button ([data-edd-theme-toggle]); when signed in, the avatar with a
     small menu (My progress, Sign out).
   - Signed out, everything works from this browser's localStorage, exactly as before.
   - Signed in, each site's own localStorage progress is kept in step with the account (api.engineeringdeepdive.com):
     the first time a browser signs in, what it already stored is merged into the account; after that the account is
     the source of truth and every mark, unmark and bookmark is sent as it happens.
   - DSA has no progress UI of its own, so this script adds "Mark as read" / "Bookmark" bars at the top and end of each
     lesson and read ticks in the sidebar. LLD keeps its own buttons and gets sidebar ticks. System Design keeps its own
     buttons and ticks.
   Nothing here is needed for reading: any failure (offline, blocked storage, API down) leaves the page as it was. */
(() => {
	'use strict';
	if (window.__eddAccount) return;
	window.__eddAccount = true;

	const script = document.currentScript;
	const SITE = (script && script.dataset.site) || guessSite();
	const host = location.hostname;
	const LOCAL = host === 'localhost' || host === '127.0.0.1';
	const PREVIEW = /\.(workers|pages)\.dev$/.test(host);
	const API = (script && script.dataset.api) || (LOCAL ? 'http://localhost:8787' : 'https://api.engineeringdeepdive.com');
	const HUB = (script && script.dataset.hub) ||
		(LOCAL ? 'http://localhost:4404' : PREVIEW ? 'https://edd-hub-preview.vangurusricharan22.workers.dev' : 'https://engineeringdeepdive.com');
	// Anonymous visitor analytics (the API serves /t.js; it skips previews, Do Not Track and bots). Loaded here so every site
	// that has this script is counted, even without the Ask AI widget.
	if (!window.__eddT && !PREVIEW) { const t = document.createElement('script'); t.src = API + '/t.js'; t.defer = true; document.head.appendChild(t); }
	const USER_KEY = 'edd-user'; // {id, name, image}: shows the avatar before the session check returns
	const SYNCED_KEY = 'edd-sync-user'; // id of the account this browser's progress was last merged into

	function guessSite() {
		const h = location.hostname;
		if (h.startsWith('dsa')) return 'dsa';
		if (h.startsWith('lld') || h.includes('low-level-design')) return 'lld';
		if (h.startsWith('sysdesign') || h.includes('preview-sd')) return 'sd';
		return 'hub';
	}

	// ---------- small helpers ----------
	const store = {
		get(k) { try { return JSON.parse(localStorage.getItem(k) || 'null'); } catch { return null; } },
		set(k, v) { try { localStorage.setItem(k, JSON.stringify(v)); return true; } catch { return false; } },
		del(k) { try { localStorage.removeItem(k); } catch {} },
	};
	const normPath = (href) => {
		try {
			const u = new URL(href, location.href);
			if (u.origin !== location.origin) return null;
			let p = decodeURI(u.pathname);
			if (!p.endsWith('/') && !/\.[a-z0-9]+$/i.test(p)) p += '/';
			return encodeURI(p);
		} catch { return null; }
	};
	const here = () => normPath(location.href);
	const toMs = (v) => (typeof v === 'number' ? v : Date.parse(v) || Date.now());
	const el = (tag, attrs = {}, ...kids) => {
		const n = document.createElement(tag);
		for (const [k, v] of Object.entries(attrs)) {
			if (v == null || v === false) continue;
			if (k === 'class') n.className = v;
			else if (k.startsWith('on')) n.addEventListener(k.slice(2), v);
			else n.setAttribute(k, v === true ? '' : v);
		}
		for (const k of kids) if (k != null) n.append(k);
		return n;
	};
	const svg = (d) => {
		const s = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
		s.setAttribute('viewBox', '0 0 24 24'); s.setAttribute('fill', 'none'); s.setAttribute('stroke', 'currentColor');
		s.setAttribute('stroke-width', '2'); s.setAttribute('stroke-linecap', 'round'); s.setAttribute('stroke-linejoin', 'round');
		s.setAttribute('aria-hidden', 'true'); s.innerHTML = d; return s;
	};
	const ICON = {
		check: '<path d="M20 6 9 17l-5-5"/>',
		circle: '<circle cx="12" cy="12" r="9"/>',
		bookmark: '<path d="M19 21l-7-4-7 4V5a2 2 0 0 1 2-2h10a2 2 0 0 1 2 2z"/>',
		user: '<circle cx="12" cy="8" r="4"/><path d="M4 21a8 8 0 0 1 16 0"/>',
	};

	async function api(method, path, body) {
		const res = await fetch(API + path, {
			method, credentials: 'include', mode: 'cors',
			headers: body ? { 'Content-Type': 'application/json' } : undefined,
			body: body ? JSON.stringify(body) : undefined,
		});
		if (!res.ok) throw Object.assign(new Error('API ' + res.status), { status: res.status });
		return res.status === 204 ? null : res.json();
	}

	// ---------- per-site progress stores (the sites' own localStorage formats) ----------
	// Common shape: { read: Map(path -> {title, at}), bookmarks: Map(path -> {title, at}), last: {path, title, at} | null }
	const ADAPTERS = {
		// DSA: kept by this script.
		dsa: {
			key: 'edd-progress:dsa', event: 'edd-progress-change',
			async load() {
				const s = store.get(this.key) || {};
				return { read: new Map(Object.entries(s.read || {})), bookmarks: new Map(Object.entries(s.bookmarks || {})), last: s.last || null };
			},
			async save(m) {
				return store.set(this.key, { v: 1, read: Object.fromEntries(m.read), bookmarks: Object.fromEntries(m.bookmarks), last: m.last });
			},
		},
		// System Design: { read: [path], last: {path, title}, bookmarks: {path: {title, at}} } under "sd-progress".
		sd: {
			key: 'sd-progress', event: 'progress-change',
			async load() {
				const s = store.get(this.key) || {};
				const read = new Map((Array.isArray(s.read) ? s.read : []).map((p) => [p, { title: '', at: 0 }]));
				return { read, bookmarks: new Map(Object.entries(s.bookmarks || {})), last: s.last || null };
			},
			async save(m) {
				const s = store.get(this.key) || {};
				return store.set(this.key, { ...s, read: [...m.read.keys()], bookmarks: Object.fromEntries(m.bookmarks), last: m.last || s.last });
			},
		},
		// LLD: { version: 1, read: {pageId: {title, at}}, bookmarks: {...} } under "lld:reader-state:v1", keyed by page ID
		// (e.g. "MD-04"). /edd-page-ids.json maps page IDs to paths.
		lld: {
			key: 'lld:reader-state:v1', event: 'lld:reader-state-change', ids: null,
			async map() {
				if (!this.ids) this.ids = fetch('/edd-page-ids.json').then((r) => (r.ok ? r.json() : {})).catch(() => ({}));
				return this.ids;
			},
			async load() {
				const ids = await this.map();
				const s = store.get(this.key) || {};
				const conv = (o) => new Map(Object.entries(o || {}).filter(([id]) => ids[id]).map(([id, r]) => [ids[id], { title: r.title || '', at: toMs(r.at) }]));
				return { read: conv(s.read), bookmarks: conv(s.bookmarks), last: null };
			},
			async save(m) {
				const ids = await this.map();
				const back = Object.fromEntries(Object.entries(ids).map(([id, p]) => [p, id]));
				const s = store.get(this.key) || { version: 1, read: {}, bookmarks: {} };
				const conv = (map, prev) => {
					const out = {};
					// keep entries for pages this script cannot map (e.g. drafts), so nothing is lost
					for (const [id, r] of Object.entries(prev || {})) if (!ids[id]) out[id] = r;
					for (const [p, r] of map) if (back[p]) out[back[p]] = { title: r.title || '', at: new Date(r.at || Date.now()).toISOString() };
					return out;
				};
				return store.set(this.key, { ...s, version: 1, read: conv(m.read, s.read), bookmarks: conv(m.bookmarks, s.bookmarks) });
			},
		},
	};
	const adapter = ADAPTERS[SITE] || null;

	// ---------- header button ----------
	let user = store.get(USER_KEY);
	let menuOpen = false;
	const slot = el('div', { class: 'edd-acct' });

	function renderHeader() {
		slot.replaceChildren();
		if (!user) {
			const ret = encodeURIComponent(location.href);
			slot.append(el('a', { class: 'edd-acct-signin', href: `${HUB}/signin/?return=${ret}`, 'aria-label': 'Sign in' }, svg(ICON.user), el('span', {}, 'Sign in')));
			return;
		}
		const avatar = user.image
			? el('img', { class: 'edd-acct-img', src: user.image, alt: '', referrerpolicy: 'no-referrer', width: 28, height: 28 })
			: el('span', { class: 'edd-acct-initial', 'aria-hidden': 'true' }, (user.name || '?').trim().charAt(0).toUpperCase());
		const btn = el('button', {
			type: 'button', class: 'edd-hbtn edd-acct-btn', 'aria-haspopup': 'menu', 'aria-expanded': String(menuOpen),
			'aria-label': `Account: ${user.name || 'signed in'}`, title: user.name || 'Account',
			onclick: (e) => { e.stopPropagation(); menuOpen = !menuOpen; renderHeader(); if (menuOpen) slot.querySelector('[role=menuitem]')?.focus(); },
		}, avatar);
		slot.append(btn);
		if (menuOpen) {
			const menu = el('div', { class: 'edd-acct-menu', role: 'menu' },
				el('div', { class: 'edd-acct-who' }, el('b', {}, user.name || ''), user.email ? el('span', {}, user.email) : null),
				el('a', { role: 'menuitem', href: `${HUB}/me/` }, 'My progress'),
				el('button', { type: 'button', role: 'menuitem', onclick: signOut }, 'Sign out'),
			);
			menu.addEventListener('keydown', (e) => {
				if (e.key === 'Escape') { menuOpen = false; renderHeader(); slot.querySelector('button')?.focus(); }
			});
			slot.append(menu);
		}
	}
	document.addEventListener('click', (e) => { if (menuOpen && !slot.contains(e.target)) { menuOpen = false; renderHeader(); } });

	function mountHeader() {
		const theme = document.querySelector('[data-edd-theme-toggle]');
		if (!theme) return false;
		if (!slot.isConnected) theme.after(slot);
		renderHeader();
		return true;
	}

	async function signOut() {
		try { await api('POST', '/api/auth/sign-out', {}); } catch {}
		store.del(USER_KEY); store.del(SYNCED_KEY);
		user = null; menuOpen = false; renderHeader();
		location.reload();
	}

	// ---------- sync ----------
	let snapshot = null; // what the account holds for this site, as last synced
	let applying = false;
	let queue = Promise.resolve();
	const keys = (m) => new Set(m.keys());

	function currentTitle() {
		const h1 = document.querySelector('main h1, h1');
		return ((h1 && h1.textContent) || document.title.split(/ [|·–-] /)[0] || '').replace(/\s+/g, ' ').trim().slice(0, 200);
	}

	async function startSync() {
		if (!adapter || !user) return;
		const site = SITE;
		const local = await adapter.load();
		if (store.get(SYNCED_KEY) !== user.id) {
			const items = [];
			for (const [path, r] of local.read) items.push({ kind: 'read', site, path, title: r.title, at: r.at || undefined });
			for (const [path, r] of local.bookmarks) items.push({ kind: 'bookmark', site, path, title: r.title, at: r.at || undefined });
			if (local.last && local.last.path) items.push({ kind: 'last', site, path: local.last.path, title: local.last.title, at: local.last.at || Date.now() });
			if (items.length) await api('POST', '/api/progress/import', { items });
			store.set(SYNCED_KEY, user.id);
		}
		const [p, b] = await Promise.all([api('GET', `/api/progress?site=${site}`), api('GET', `/api/bookmarks?site=${site}`)]);
		const server = {
			read: new Map(p.read.map((r) => [r.path, { title: r.title || local.read.get(r.path)?.title || '', at: r.readAt }])),
			bookmarks: new Map(b.bookmarks.map((r) => [r.path, { title: r.title, at: r.createdAt }])),
			last: local.last,
		};
		snapshot = { read: keys(server.read), bookmarks: keys(server.bookmarks) };
		applying = true;
		await adapter.save(server);
		window.dispatchEvent(new Event(adapter.event));
		applying = false;
		paintTicks(server.read);
		window.addEventListener(adapter.event, onLocalChange);
		window.addEventListener('storage', (e) => { if (e.key === adapter.key) onLocalChange(); });
	}

	// Send what changed locally since the last sync.
	function onLocalChange() {
		if (applying || !snapshot || !user) return;
		queue = queue.then(async () => {
			const m = await adapter.load();
			paintTicks(m.read);
			const calls = [];
			for (const [kind, route] of [['read', '/api/progress'], ['bookmarks', '/api/bookmarks']]) {
				const now = keys(m[kind]), was = snapshot[kind];
				for (const path of now) if (!was.has(path)) calls.push(['PUT', route, { site: SITE, path, title: m[kind].get(path).title || (path === here() ? currentTitle() : '') }]);
				for (const path of was) if (!now.has(path)) calls.push(['DELETE', route, { site: SITE, path }]);
				snapshot[kind] = now;
			}
			for (const [method, route, body] of calls) await api(method, route, body).catch(() => {});
		});
	}

	// ---------- read ticks in Starlight sidebars (DSA, LLD); System Design draws its own ----------
	function paintTicks(read) {
		if (SITE !== 'dsa' && SITE !== 'lld') return;
		const set = read instanceof Map ? read : new Map();
		for (const a of document.querySelectorAll('#starlight__sidebar a[href], nav.sidebar a[href], .sidebar-content a[href]')) {
			const p = normPath(a.getAttribute('href'));
			a.classList.toggle('edd-read', !!p && set.has(p));
		}
	}

	// ---------- DSA lesson bars ----------
	function isLesson() {
		return SITE === 'dsa' && !!document.querySelector('.sl-markdown-content') && !document.querySelector('[data-has-hero]') && here() !== '/';
	}

	function mountLessonBars() {
		if (!isLesson() || !adapter) return;
		const path = here();
		const content = document.querySelector('.sl-markdown-content');
		const make = (where) => {
			const read = el('button', { type: 'button', class: 'edd-pbtn', 'data-kind': 'read', 'aria-pressed': 'false' });
			const mark = el('button', { type: 'button', class: 'edd-pbtn', 'data-kind': 'bookmarks', 'aria-pressed': 'false' });
			const bar = el('div', { class: `edd-pbar edd-pbar--${where}`, role: 'group', 'aria-label': 'Your progress on this page' },
				where === 'end' ? el('span', { class: 'edd-pbar-q' }, 'Finished this page?') : null, read, mark);
			for (const b of [read, mark]) b.addEventListener('click', () => toggle(b.dataset.kind));
			return bar;
		};
		const top = make('top'), end = make('end');
		const h1 = document.querySelector('.content-panel h1, main h1');
		const header = h1 && h1.closest('.content-panel');
		if (header && header.parentElement) header.append(top); else content.before(top);
		content.after(end);

		async function render() {
			const m = await adapter.load();
			for (const b of document.querySelectorAll('.edd-pbtn')) {
				const on = m[b.dataset.kind].has(path);
				b.setAttribute('aria-pressed', String(on));
				const read = b.dataset.kind === 'read';
				b.replaceChildren(svg(read ? (on ? ICON.check : ICON.circle) : ICON.bookmark),
					read ? (on ? 'Read' : 'Mark as read') : (on ? 'Bookmarked' : 'Bookmark'));
			}
			paintTicks(m.read);
		}
		async function toggle(kind) {
			const m = await adapter.load();
			if (m[kind].has(path)) m[kind].delete(path); else m[kind].set(path, { title: currentTitle(), at: Date.now() });
			await adapter.save(m);
			window.dispatchEvent(new Event(adapter.event));
		}
		window.addEventListener(adapter.event, render);
		window.addEventListener('storage', (e) => { if (e.key === adapter.key) render(); });
		render();
	}

	// "Continue where you left off": remember the lesson opened last (DSA locally; every site on the account).
	async function rememberLast() {
		const path = here();
		const isArticle = (SITE === 'dsa' && isLesson()) ||
			(SITE === 'lld' && !!document.querySelector('lld-reader-controls')) ||
			(SITE === 'sd' && /^\/[^/]+\/[^/]+\/$/.test(path) && !!document.querySelector('article h1, main h1'));
		if (!isArticle) return;
		const title = currentTitle();
		if (SITE === 'dsa') {
			const m = await adapter.load();
			m.last = { path, title, at: Date.now() };
			await adapter.save(m);
		}
		if (user) api('PUT', '/api/progress/last', { site: SITE, path, title }).catch(() => {});
	}

	// ---------- start ----------
	async function checkSession() {
		try {
			const s = await api('GET', '/api/auth/get-session');
			const u = s && s.user;
			user = u ? { id: u.id, name: u.name, email: u.email, image: u.image || null } : null;
		} catch (e) {
			// API unreachable: keep showing what we knew; signed-out reading is unaffected.
			return;
		}
		if (user) store.set(USER_KEY, user); else { store.del(USER_KEY); store.del(SYNCED_KEY); }
		renderHeader();
	}

	async function init() {
		injectStyles();
		// System Design is React: touching its header before hydration makes React throw the server HTML away.
		// Wait until the page has loaded and the browser is idle, then add the button.
		if (SITE === 'sd') await new Promise((ok) => {
			const idle = () => (window.requestIdleCallback ? requestIdleCallback(() => ok(), { timeout: 1500 }) : setTimeout(ok, 200));
			if (document.readyState === 'complete') idle(); else window.addEventListener('load', idle, { once: true });
		});
		mountHeader();
		// Keep the button in place if a framework re-renders the header (or renders it late).
		let pending = false;
		new MutationObserver(() => {
			if (pending || slot.isConnected) return;
			pending = true;
			requestAnimationFrame(() => { pending = false; if (!slot.isConnected) mountHeader(); });
		}).observe(document.body, { childList: true, subtree: true });
		mountLessonBars();
		if (adapter) adapter.load().then((m) => paintTicks(m.read));
		await checkSession();
		await rememberLast();
		try { await startSync(); } catch (e) { /* offline or signed out: local progress keeps working */ }
		watchNavigation();
	}

	// System Design is a single-page app: re-run per-page work after client-side navigation.
	function watchNavigation() {
		let last = location.pathname;
		const onNav = () => {
			if (location.pathname === last) return;
			last = location.pathname;
			setTimeout(() => { if (!slot.isConnected) mountHeader(); rememberLast(); }, 300);
		};
		for (const fn of ['pushState', 'replaceState']) {
			const orig = history[fn];
			history[fn] = function (...args) { const r = orig.apply(this, args); onNav(); return r; };
		}
		window.addEventListener('popstate', onNav);
	}

	function injectStyles() {
		if (document.getElementById('edd-account-css')) return;
		const css = `
.edd-acct { position: relative; display: inline-flex; align-items: center; margin-inline-start: 0.25rem; }
.edd-acct-signin {
	display: inline-flex; align-items: center; height: 34px; padding: 0 0.8rem; border-radius: 8px; white-space: nowrap;
	border: 1px solid var(--edd-border-strong); color: var(--edd-heading) !important; font: 600 14px/1 var(--edd-font-sans);
	text-decoration: none !important; background: transparent; transition: border-color .15s, background .15s;
}
.edd-acct-signin:hover { border-color: var(--edd-accent); background: var(--edd-accent-soft); }
.edd-acct-signin:focus-visible, .edd-acct-btn:focus-visible, .edd-acct-menu :focus-visible, .edd-pbtn:focus-visible {
	outline: var(--edd-focus-width, 2px) solid var(--edd-focus); outline-offset: 2px;
}
.edd-acct-btn { padding: 0 !important; width: 36px; height: 36px; border-radius: 999px !important; overflow: hidden; display: inline-grid; place-items: center; }
.edd-acct-img { width: 28px; height: 28px; border-radius: 999px; display: block; }
.edd-acct-initial {
	width: 28px; height: 28px; border-radius: 999px; display: grid; place-items: center;
	background: var(--edd-accent); color: var(--edd-on-accent); font: 700 13px/1 var(--edd-font-sans);
}
.edd-acct-menu {
	position: absolute; top: calc(100% + 8px); right: 0; z-index: 1000; min-width: 220px; padding: 6px;
	background: var(--edd-surface); border: 1px solid var(--edd-border); border-radius: 12px;
	box-shadow: 0 12px 32px -12px light-dark(rgb(15 23 42 / 0.25), rgb(0 0 0 / 0.7));
	font: 400 14px/1.4 var(--edd-font-sans);
}
.edd-acct-who { display: grid; gap: 2px; padding: 8px 10px 10px; border-bottom: 1px solid var(--edd-border); margin-bottom: 4px; }
.edd-acct-who b { color: var(--edd-heading); font-weight: 600; }
.edd-acct-who span { color: var(--edd-muted); font-size: 13px; overflow: hidden; text-overflow: ellipsis; }
.edd-acct-menu [role=menuitem] {
	display: block; width: 100%; padding: 8px 10px; border: 0; border-radius: 8px; background: none; text-align: left;
	color: var(--edd-text) !important; font: inherit; text-decoration: none !important; cursor: pointer;
}
.edd-acct-menu [role=menuitem]:hover { background: var(--edd-surface-2); color: var(--edd-heading) !important; }
.edd-acct-signin svg { display: none; width: 18px; height: 18px; }
@media (max-width: 49.99rem) {
	.edd-acct { margin-inline-start: 0; }
	.edd-acct-signin { width: 36px; height: 36px; padding: 0; justify-content: center; border-color: transparent; }
	.edd-acct-signin svg { display: block; }
	.edd-acct-signin span { display: none; }
}
@media print { .edd-acct, .edd-pbar { display: none !important; } }

.edd-pbar { display: flex; flex-wrap: wrap; align-items: center; gap: 0.5rem; font: 500 14px/1 var(--edd-font-sans); }
.edd-pbar--top { margin-top: 1rem; }
.edd-pbar--end {
	margin-top: 2.5rem; padding: 0.75rem 1rem; border: 1px solid var(--edd-border); border-radius: var(--edd-radius-lg, 12px);
	background: var(--edd-surface);
}
.edd-pbar-q { color: var(--edd-muted); margin-inline-end: auto; }
.edd-pbtn {
	display: inline-flex; align-items: center; gap: 0.4rem; height: 34px; padding: 0 0.75rem; border-radius: 8px; cursor: pointer;
	border: 1px solid var(--edd-border-strong); background: transparent; color: var(--edd-heading); font: inherit;
}
.edd-pbtn svg { width: 16px; height: 16px; }
.edd-pbtn:hover { border-color: var(--edd-accent); }
.edd-pbtn[aria-pressed=true] { border-color: var(--edd-accent); background: var(--edd-accent-soft); color: var(--edd-accent-strong); }
.edd-pbtn[data-kind=read][aria-pressed=true] { border-color: var(--edd-success-border); background: var(--edd-success-bg); color: var(--edd-success); }
.edd-pbtn[data-kind=bookmarks][aria-pressed=true] svg { fill: currentColor; }
a.edd-read::after {
	content: ''; flex: none; width: 0.85em; height: 0.85em; margin-inline-start: auto; padding-inline-start: 0.4em; background: var(--edd-success);
	-webkit-mask: url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' stroke='black' stroke-width='3' stroke-linecap='round' stroke-linejoin='round'%3E%3Cpath d='M20 6 9 17l-5-5'/%3E%3C/svg%3E") center / contain no-repeat;
	mask: url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' stroke='black' stroke-width='3' stroke-linecap='round' stroke-linejoin='round'%3E%3Cpath d='M20 6 9 17l-5-5'/%3E%3C/svg%3E") center / contain no-repeat;
}
a.edd-read { display: flex; align-items: center; }
`;
		document.head.append(el('style', { id: 'edd-account-css' }, css));
	}

	if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', init); else init();
	window.eddAccount = { api, get user() { return user; }, HUB, API, SITE };
})();
