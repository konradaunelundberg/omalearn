// A small element builder: h('p', {class: 'x', onclick}, 'text', child).
export function h(tag, attrs = {}, ...children) {
  const el = document.createElement(tag);
  for (const [k, v] of Object.entries(attrs || {})) {
    if (v == null || v === false) continue;
    if (k.startsWith('on')) el.addEventListener(k.slice(2), v);
    else if (k === 'class') el.className = v;
    else el.setAttribute(k, v === true ? '' : v);
  }
  for (const c of children.flat()) if (c != null && c !== false) el.append(c);
  return el;
}

/** A key cap, as shown beside buttons. */
export const kbd = (k) => h('kbd', {}, k);

/** A button with its key: button('Continue', 'Enter', fn). */
export const button = (label, key, onclick, cls = '') =>
  h('button', { class: cls, onclick, type: 'button' }, label, key ? kbd(key) : null);
