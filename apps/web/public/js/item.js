// The answer area for one item (spec/screens.md, "Item"): choice options, drop-downs in a select
// question's blanks, or a field for text,
// number and expression answers; a stepped item shows its parts so far and the one to answer.
import { h, kbd } from './dom.js';
import { fill } from './text.js';
import { t } from './i18n.js';

/**
 * Returns {node, value(), digit(n), focus(), lock(), unlock()}. value() is the answer as the
 * runtime takes it, or undefined while there is none. onSubmit runs on Enter in a field.
 */
export function answerBox(item, onSubmit) {
  if (item.kind === 'stepped') return stepped(item, onSubmit);
  const prompt = fill(h('div', { class: 'prompt' }), item.prompt);
  if (item.kind === 'choice') return choices(item, prompt);
  if (item.kind === 'select') return selects(item, prompt);
  // Text, number and expression answers are typed (an expression is shown like text).
  const field = h('input', {
    type: 'text',
    autocomplete: 'off',
    autocapitalize: 'off',
    spellcheck: 'false',
    inputmode: item.kind === 'number' ? 'decimal' : null,
    placeholder: item.kind === 'number' ? t('e.g. %1', item.decimalMark === ',' ? '2,5' : '2.5') : t('Your answer'),
    'aria-label': t('Your answer'),
  });
  field.addEventListener('keydown', (e) => {
    if (e.key === 'Enter' && !e.shiftKey) {
      e.preventDefault();
      e.stopPropagation();
      onSubmit();
    }
  });
  const row = h('div', { class: 'field' }, field, item.unit ? h('span', { class: 'unit' }, item.unit) : null);
  return {
    node: h('div', { class: 'item' }, prompt, row),
    value: () => (field.value.trim() ? field.value.trim() : undefined),
    digit: () => false,
    focus: () => field.focus(),
    lock: () => (field.disabled = true),
    unlock: () => (field.disabled = false),
  };
}

function choices(item, prompt) {
  let chosen;
  let locked = false;
  const buttons = item.options.map((o, i) =>
    h('button', { type: 'button', class: 'option', role: 'radio', 'aria-checked': 'false', onclick: () => pick(i) },
      kbd(String(i + 1)), fill(h('span', {}), o, true)),
  );
  function pick(i) {
    if (locked || i >= buttons.length) return false;
    chosen = i;
    buttons.forEach((b, k) => b.setAttribute('aria-checked', String(k === chosen)));
    return true;
  }
  const list = h('div', { class: 'options', role: 'radiogroup' }, buttons);
  return {
    node: h('div', { class: 'item' }, prompt, list),
    value: () => chosen,
    digit: (n) => pick(n - 1),
    focus: () => {},
    lock: () => { locked = true; list.classList.add('locked'); },
    unlock: () => { locked = false; list.classList.remove('locked'); },
  };
}

/**
 * CONT.42: a drop-down in each blank of the prompt, all answered at once; the answer is the
 * option index picked in each blank. Digits fill the blanks in turn.
 */
function selects(item, prompt) {
  const plain = (o) => fill(h('span'), o, true).textContent;
  const boxes = (item.blanks || []).map((b, k) =>
    h('select', { class: 'blank', 'aria-label': t('Blank %1', k + 1) },
      h('option', { value: '', disabled: true, selected: true }, `(${k + 1})`),
      b.options.map((o, i) => h('option', { value: String(i) }, plain(o)))));
  const placed = new Set();
  for (const span of prompt.querySelectorAll('span.blank')) {
    const box = boxes[Number(span.dataset.blank) - 1];
    if (box && !placed.has(box)) {
      span.replaceWith(box);
      placed.add(box);
    }
  }
  let next = 0;
  for (const [k, box] of boxes.entries())
    box.addEventListener('change', () => (next = (k + 1) % boxes.length));
  const missing = boxes.filter((b) => !placed.has(b)); // a prompt without its marker (validation refuses one)
  return {
    node: h('div', { class: 'item select' }, prompt, missing.length ? h('p', {}, missing) : null),
    value: () => (boxes.length && boxes.every((b) => b.value !== '') ? boxes.map((b) => Number(b.value)) : undefined),
    digit: (n) => {
      const box = boxes[next];
      if (!box || box.disabled || n < 1 || n > item.blanks[next].options.length) return false;
      box.value = String(n - 1);
      next = (next + 1) % boxes.length;
      return true;
    },
    focus: () => {},
    lock: () => boxes.forEach((b) => (b.disabled = true)),
    unlock: () => boxes.forEach((b) => (b.disabled = false)),
  };
}

/**
 * A stepped item's parts as a list: each part's prompt and the answer given to it, and, when
 * marks are allowed and the part carries one, whether it was right (CONT.27).
 */
export function partsList(parts, marks) {
  if (!parts.length) return null;
  return h('ol', { class: 'parts' }, parts.map((p) => {
    const mark = marks && typeof p.correct === 'boolean';
    return h('li', { class: mark ? (p.correct ? 'right' : 'wrong') : null },
      fill(h('div', { class: 'md' }), p.prompt),
      p.response != null ? h('p', { class: 'response' }, h('span', { class: 'hint' }, `${t('You said')} `), fill(h('span'), p.response || '—', true),
        mark ? h('span', { class: 'mark' }, p.correct ? ` · ${t('Right')}` : ` · ${t('Not this time')}`) : null) : null);
  }));
}

/**
 * CONT.27: the question as a whole, the parts answered so far, then the part to answer now. A
 * question shows no part right or wrong, in a lesson or review as in a quiz or the diagnostic
 * (QUIZ.20, PLACE.2, G-CONT.27); only feedback does.
 */
function stepped(item, onSubmit) {
  const parts = item.parts || [];
  const box = answerBox(parts[item.part], onSubmit);
  return {
    ...box,
    node: h('div', { class: 'item stepped' },
      fill(h('div', { class: 'prompt' }), item.prompt),
      partsList(parts.slice(0, item.part), false),
      h('p', { class: 'tag' }, t('Part %1', item.part + 1)),
      box.node),
  };
}
