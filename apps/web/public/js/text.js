// Course text: Markdown with $…$ and $$…$$ TeX. Raw HTML in a course is shown as text, and
// links keep to safe schemes. KaTeX loads the first time a text has math; until then, and
// if it cannot load, the TeX shows as monospace.
import { Marked } from '../vendor/marked/marked.esm.js';

const escape = (s) => String(s).replace(/[&<>"']/g, (c) => `&#${c.charCodeAt(0)};`);
const safe = (href) => (/^(https?:|mailto:|#|[^:]*$)/i.test(href || '') ? href : '#');

const marked = new Marked({
  gfm: true,
  renderer: {
    html: ({ text }) => escape(text),
    link({ href, title, tokens }) {
      const t = title ? ` title="${escape(title)}"` : '';
      return `<a href="${escape(safe(href))}"${t} target="_blank" rel="noopener">${this.parser.parseInline(tokens)}</a>`;
    },
  },
});

let katex = null;
let loading = null;

function loadKatex() {
  loading ??= new Promise((resolve) => {
    const css = document.createElement('link');
    css.rel = 'stylesheet';
    css.href = 'vendor/katex/katex.min.css';
    document.head.append(css);
    const js = document.createElement('script');
    js.src = 'vendor/katex/katex.min.js';
    js.onload = () => resolve((katex = window.katex));
    js.onerror = () => resolve(null);
    document.head.append(js);
  }).then((k) => {
    if (k) for (const el of document.querySelectorAll('.tex[data-tex]')) typeset(el);
    return k;
  });
  return loading;
}

function typeset(el) {
  try {
    katex.render(el.dataset.tex, el, { displayMode: el.classList.contains('display'), throwOnError: false });
    el.removeAttribute('data-tex');
  } catch {
    /* stays monospace */
  }
}

const MATH = /\$\$([\s\S]+?)\$\$|\$((?:\\\$|[^$\n])+?)\$/g;
const BLANK = /\[\[(\d+)\]\]/g;

/** Markdown (and math) to HTML. */
export function html(text, inline = false) {
  if (text == null || text === '') return '';
  const tex = [];
  const src = String(text).replace(MATH, (_, display, inl) => {
    tex.push({ display: display != null, tex: display ?? inl });
    return `\uE000${tex.length - 1}\uE001`;
  }).replace(BLANK, '\uE002$1\uE003');
  let out = inline ? marked.parseInline(src) : marked.parse(src);
  // A select question's blanks (CONT.42) show as their numbers; its answer box puts a
  // drop-down in each.
  out = out.replace(/\uE002(\d+)\uE003/g, '<span class="blank" data-blank="$1">($1)</span>');
  out = out.replace(/\uE000(\d+)\uE001/g, (_, i) => {
    const m = tex[i];
    return `<span class="tex${m.display ? ' display' : ''}" data-tex="${escape(m.tex)}">${escape(m.tex)}</span>`;
  });
  if (tex.length && !katex) loadKatex();
  return out;
}

/** Fills an element with course text and typesets its math. */
export function fill(el, text, inline = false) {
  el.innerHTML = html(text, inline);
  if (katex) for (const t of el.querySelectorAll('.tex[data-tex]')) typeset(t);
  return el;
}
