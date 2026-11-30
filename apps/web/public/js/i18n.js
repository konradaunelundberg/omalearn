// The interface in the learner's language, from i18n/<language>.json: English source text to its
// translation, or to {one, other} for text with a count (%n). Missing text stays English. The
// language is the course's when there is a table for it, else the browser's, else English.
const LANGUAGES = ['en', 'nb'];
const tables = {};
let language = 'en';

/** Installs a language's table (for tests; the page fetches them in useLanguage). */
export function setTable(lang, table) { tables[lang] = table; }

const base = (tag) => {
  const l = String(tag || '').toLowerCase().split('-')[0];
  return l === 'no' ? 'nb' : l;
};

/** The language for a course in `courseLanguage`, given the browser's preferences. */
export function pickLanguage(courseLanguage, browser = globalThis.navigator?.languages ?? []) {
  return [courseLanguage, ...browser].map(base).find((l) => LANGUAGES.includes(l)) ?? 'en';
}

/** Switches to the language for this course (or, with none, the browser's). */
export async function useLanguage(courseLanguage) {
  const lang = pickLanguage(courseLanguage);
  for (const l of new Set(['en', lang])) {
    tables[l] ??= await fetch(`i18n/${l}.json`).then((r) => (r.ok ? r.json() : {})).catch(() => ({}));
  }
  language = lang;
  document.documentElement.lang = lang;
  for (const el of document.querySelectorAll('[data-t]')) {
    el.dataset.t ||= el.firstChild.nodeValue.trim();
    el.firstChild.nodeValue = t(el.dataset.t) + (el.childNodes.length > 1 ? ' ' : '');
  }
}

/** `text` in the current language, with %1, %2 … replaced by `args`. */
export function t(text, ...args) {
  const found = tables[language]?.[text];
  const s = typeof found === 'string' ? found : text;
  return s.replace(/%(\d)/g, (m, i) => (args[i - 1] ?? m));
}

/** Text with a count: `text` holds %n and has a {one, other} entry; %1 … are `args`. */
export function tn(text, n, ...args) {
  const forms = tables[language]?.[text] ?? tables.en?.[text];
  const rule = new Intl.PluralRules(language).select(n) === 'one' ? 'one' : 'other';
  const s = typeof forms === 'object' && forms ? forms[rule] : text;
  return s.replace(/%n/g, String(n)).replace(/%(\d)/g, (m, i) => (args[i - 1] ?? m));
}
