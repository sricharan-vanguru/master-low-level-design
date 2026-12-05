// Draws <Diagram> figures with Mermaid. Mermaid is self-hosted (npm) and
// imported only when a diagram approaches the viewport (decision D-005).
// Diagrams are redrawn when the reader switches between light and dark themes.

type Mermaid = (typeof import('mermaid'))['default'];

let mermaidPromise: Promise<Mermaid> | undefined;
let renderCount = 0;

function currentTheme(): 'default' | 'dark' {
  return document.documentElement.dataset.theme === 'light' ? 'default' : 'dark';
}

async function loadMermaid(): Promise<Mermaid> {
  mermaidPromise ??= import('mermaid').then((module) => module.default);
  return mermaidPromise;
}

function sourceOf(figure: HTMLElement): string {
  return figure.querySelector('.lld-diagram__source code')?.textContent ?? '';
}

async function draw(figure: HTMLElement): Promise<void> {
  const target = figure.querySelector<HTMLElement>('.lld-diagram__render');
  const status = figure.querySelector<HTMLElement>('.lld-diagram__status');
  const text = figure.querySelector<HTMLDetailsElement>('.lld-diagram__text');
  if (!target || !status || !text) return;
  try {
    const mermaid = await loadMermaid();
    mermaid.initialize({
      startOnLoad: false,
      securityLevel: 'strict',
      theme: currentTheme(),
      fontFamily: getComputedStyle(document.body).fontFamily,
    });
    renderCount += 1;
    const { svg } = await mermaid.render(
      `${target.dataset.diagramId}-svg-${renderCount}`,
      sourceOf(figure),
    );
    target.innerHTML = svg;
    target.hidden = false;
    status.hidden = true;
    // The drawing is available, so the text description can start collapsed.
    if (!figure.dataset.drawn) text.open = false;
    figure.dataset.drawn = 'true';
  } catch {
    target.hidden = true;
    status.hidden = false;
    status.textContent =
      'The diagram could not be drawn. The text description below contains the same information.';
    text.open = true;
  }
}

export function initDiagrams(): void {
  const figures = [...document.querySelectorAll<HTMLElement>('figure.lld-diagram')];
  if (figures.length === 0) return;

  const observer = new IntersectionObserver(
    (entries) => {
      for (const entry of entries) {
        if (!entry.isIntersecting) continue;
        observer.unobserve(entry.target);
        void draw(entry.target as HTMLElement);
      }
    },
    { rootMargin: '400px 0px' },
  );
  for (const figure of figures) observer.observe(figure);

  new MutationObserver(() => {
    for (const figure of figures) if (figure.dataset.drawn) void draw(figure);
  }).observe(document.documentElement, { attributes: true, attributeFilter: ['data-theme'] });
}
