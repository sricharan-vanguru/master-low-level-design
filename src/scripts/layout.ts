// Sidebar widths and collapsed state, kept only in this browser's
// localStorage under one versioned key, like the reader state in
// storage.ts. Every function tolerates missing or corrupted values.
//
// LAYOUT_INIT_SCRIPT applies the stored state in <head>, before the page
// is painted, so the layout does not jump; LayoutControls.astro changes
// and saves it.

export const LAYOUT_KEY = 'lld:layout:v1';

export type Side = 'left' | 'right';

export interface LayoutState {
  /** Width in CSS pixels; absent means the default width. */
  left?: number;
  right?: number;
  leftCollapsed: boolean;
  rightCollapsed: boolean;
}

/** Narrowest and widest a sidebar may be dragged, in rem. */
export const MIN_WIDTH_REM = 12;
export const MAX_WIDTH_REM = 32;
/** Neither sidebar may take more than this share of the window. */
export const MAX_WINDOW_SHARE = 0.4;

export function defaultLayout(): LayoutState {
  return { leftCollapsed: false, rightCollapsed: false };
}

const isWidth = (value: unknown): value is number =>
  typeof value === 'number' && Number.isFinite(value) && value > 0;

export function parseLayout(raw: string | null): LayoutState {
  const state = defaultLayout();
  if (!raw) return state;
  try {
    const data: unknown = JSON.parse(raw);
    if (typeof data !== 'object' || data === null) return state;
    const record = data as Record<string, unknown>;
    if (isWidth(record.left)) state.left = record.left;
    if (isWidth(record.right)) state.right = record.right;
    state.leftCollapsed = record.leftCollapsed === true;
    state.rightCollapsed = record.rightCollapsed === true;
  } catch {
    // Corrupted value: use the defaults.
  }
  return state;
}

/** Limits a dragged width to the allowed range, in whole pixels. */
export function clampWidth(px: number, remPx: number, windowPx: number): number {
  const min = MIN_WIDTH_REM * remPx;
  const max = Math.max(min, Math.min(MAX_WIDTH_REM * remPx, windowPx * MAX_WINDOW_SHARE));
  return Math.round(Math.min(max, Math.max(min, px)));
}

type Root = Pick<HTMLElement, 'style' | 'dataset'>;

/** Sets the CSS variables and data attributes that src/styles/layout.css reads. */
export function applyLayout(root: Root, state: LayoutState): void {
  for (const side of ['left', 'right'] as const) {
    const width = state[side];
    const property = `--lld-${side}-width`;
    if (width === undefined) root.style.removeProperty(property);
    else root.style.setProperty(property, `${width}px`);
    const collapsed = side === 'left' ? state.leftCollapsed : state.rightCollapsed;
    const attribute = side === 'left' ? 'lldLeft' : 'lldRight';
    if (collapsed) root.dataset[attribute] = 'collapsed';
    else delete root.dataset[attribute];
  }
}

/**
 * The same as parseLayout and applyLayout, as a small inline script for
 * <head>. It must not throw: blocked storage or bad JSON leaves defaults.
 */
export const LAYOUT_INIT_SCRIPT = `try{var s=JSON.parse(localStorage.getItem(${JSON.stringify(
  LAYOUT_KEY,
)})||'{}'),r=document.documentElement,w=function(v){return typeof v==='number'&&isFinite(v)&&v>0};if(s&&typeof s==='object'){if(w(s.left))r.style.setProperty('--lld-left-width',s.left+'px');if(w(s.right))r.style.setProperty('--lld-right-width',s.right+'px');if(s.leftCollapsed===true)r.dataset.lldLeft='collapsed';if(s.rightCollapsed===true)r.dataset.lldRight='collapsed'}}catch(e){}`;
