/* Engineering Deep Dive theme switch: one choice (auto | light | dark) shared by all four sites.
   Canonical copy: hub/switcher/edd-theme-toggle.js. Inline it in <head>, before the page paints, on every site.
   - Reads the cookie `edd-theme` (Domain=.engineeringdeepdive.com, so a choice on one subdomain carries to the
     others), then localStorage, then the site's old key (first visit after the switch), else auto.
   - Applies it to <html> in every form the sites read: data-theme="light|dark" (Starlight, the hub),
     class "dark" (System Design / Tailwind), style.colorScheme (light-dark() tokens), data-edd-theme="auto|light|dark"
     (which icon the button shows), and keeps Starlight's `starlight-theme` and System Design's `sd-theme` in step.
   - Any button with [data-edd-theme-toggle] cycles Auto -> Light -> Dark (delegated click, so no per-site JS).
   - Follows the OS in auto, re-reads the cookie when a tab comes back into view, prints light. */
(function () {
	var KEY = 'edd-theme', d = document, r = d.documentElement;
	var mq = window.matchMedia('(prefers-color-scheme: dark)');
	var NEXT = { auto: 'light', light: 'dark', dark: 'auto' };
	var NAME = { auto: 'Auto (follows your system)', light: 'Light', dark: 'Dark' };
	var ok = function (v) { return v === 'auto' || v === 'light' || v === 'dark'; };
	function read() {
		var m = d.cookie.match(/(?:^|;\s*)edd-theme=(auto|light|dark)/);
		if (m) return m[1];
		try {
			var v = localStorage.getItem(KEY);
			if (ok(v)) return v;
			v = localStorage.getItem('starlight-theme') || localStorage.getItem('sd-theme');
			if (v === 'light' || v === 'dark') return v;
		} catch (e) {}
		return 'auto';
	}
	function label(b, c) {
		var t = 'Theme: ' + NAME[c] + '. Switch to ' + NAME[NEXT[c]].split(' (')[0].toLowerCase();
		b.setAttribute('aria-label', t);
		b.title = t;
	}
	function apply(c) {
		var t = c === 'auto' ? (mq.matches ? 'dark' : 'light') : c;
		r.dataset.theme = t;
		r.dataset.eddTheme = c;
		r.classList.toggle('dark', t === 'dark');
		r.style.colorScheme = t;
		var bs = d.querySelectorAll('[data-edd-theme-toggle]');
		for (var i = 0; i < bs.length; i++) label(bs[i], c);
	}
	function save(c) {
		var h = location.hostname, dom = /(^|\.)engineeringdeepdive\.com$/.test(h) ? '; Domain=.engineeringdeepdive.com' : '';
		d.cookie = KEY + '=' + c + '; Path=/; Max-Age=31536000; SameSite=Lax' + dom + (location.protocol === 'https:' ? '; Secure' : '');
		try {
			localStorage.setItem(KEY, c);
			if (c === 'auto') localStorage.removeItem('starlight-theme'); else localStorage.setItem('starlight-theme', c);
			localStorage.setItem('sd-theme', c === 'auto' ? 'system' : c);
		} catch (e) {}
	}
	var choice = read();
	apply(choice);
	window.eddTheme = { get: function () { return choice; }, set: function (c) { if (ok(c)) { choice = c; save(c); apply(c); } } };
	d.addEventListener('click', function (e) {
		var b = e.target.closest && e.target.closest('[data-edd-theme-toggle]');
		if (b) window.eddTheme.set(NEXT[choice]);
	});
	// Label buttons once the markup exists, follow the OS while in auto, pick up a choice made on another site/tab.
	d.addEventListener('DOMContentLoaded', function () { apply(choice); });
	var onOs = function () { if (choice === 'auto') apply('auto'); };
	mq.addEventListener ? mq.addEventListener('change', onOs) : mq.addListener(onOs);
	var resync = function () { var c = read(); if (c !== choice) { choice = c; apply(c); } };
	d.addEventListener('visibilitychange', function () { if (!d.hidden) resync(); });
	window.addEventListener('pageshow', resync);
	window.addEventListener('storage', function (e) { if (e.key === KEY) resync(); });
	window.addEventListener('beforeprint', function () { apply('light'); });
	window.addEventListener('afterprint', function () { apply(choice); });
})();
