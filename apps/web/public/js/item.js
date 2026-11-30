// The answer area for one item: choice options, a text or number field, or free text.
import { h, kbd } from './dom.js';
import { fill } from './text.js';
import { t } from './i18n.js';

/**
 * Returns {node, value(), digit(n), focus(), lock()}. value() is the answer as the runtime
 * takes it, or undefined while there is none. onSubmit runs on Enter in a field.
 */
export function answerBox(item, onSubmit) {
  const prompt = fill(h('div', { class: 'prompt' }), item.prompt);
  if (item.kind === 'choice') return choices(item, prompt, onSubmit);
  const free = item.kind === 'selfrated';
  const field = free
    ? h('textarea', { rows: 4, placeholder: t('Your answer'), 'aria-label': t('Your answer') })
    : h('input', {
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

function choices(item, prompt, onSubmit) {
  const chosen = new Set();
  let locked = false;
  const buttons = item.options.map((o, i) =>
    h('button', { type: 'button', class: 'option', role: item.multiple ? 'checkbox' : 'radio', 'aria-checked': 'false', onclick: () => pick(i) },
      kbd(String(i + 1)), fill(h('span', {}), o, true)),
  );
  function pick(i) {
    if (locked || i >= buttons.length) return false;
    if (item.multiple) chosen.has(i) ? chosen.delete(i) : chosen.add(i);
    else {
      chosen.clear();
      chosen.add(i);
    }
    buttons.forEach((b, k) => b.setAttribute('aria-checked', String(chosen.has(k))));
    return true;
  }
  const list = h('div', { class: 'options', role: item.multiple ? 'group' : 'radiogroup' }, buttons);
  return {
    node: h('div', { class: 'item' }, prompt, item.multiple ? h('p', { class: 'hint' }, t('Choose every right answer.')) : null, list),
    value: () => (chosen.size === 0 ? undefined : item.multiple ? [...chosen].sort((a, b) => a - b) : [...chosen][0]),
    digit: (n) => pick(n - 1),
    focus: () => {},
    lock: () => { locked = true; list.classList.add('locked'); },
    unlock: () => { locked = false; list.classList.remove('locked'); },
  };
}
