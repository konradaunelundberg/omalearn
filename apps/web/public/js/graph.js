// The topic graph as a layered drawing: prerequisites above, what they unlock below.
// The states are the core's (spec/screens.md, "Topic states"): grey not started, an accent
// outline in progress, light accent learned, full accent mastered.
import { h } from './dom.js';
import { t } from './i18n.js';

export const STATES = [['not-started', 'Not started'], ['in-progress', 'In progress'], ['learned', 'Learned'], ['mastered', 'Mastered']];
const stateName = (state) => t(STATES.find(([s]) => s === state)?.[1] ?? state);

const NS = 'http://www.w3.org/2000/svg';
const W = 168, H = 44, GX = 24, GY = 56;

function svg(tag, attrs = {}, ...children) {
  const el = document.createElementNS(NS, tag);
  for (const [k, v] of Object.entries(attrs)) el.setAttribute(k, v);
  el.append(...children);
  return el;
}

/** Layers by longest prerequisite chain; within a layer, ordered by where the parents sit. */
export function layout(graph) {
  const ids = graph.topics.map((t) => t.id);
  const parents = new Map(ids.map((id) => [id, []]));
  for (const l of graph.links) parents.get(l.to)?.push(l.from);
  const depth = new Map();
  const visit = (id, seen = new Set()) => {
    if (depth.has(id)) return depth.get(id);
    if (seen.has(id)) return 0;
    seen.add(id);
    const d = Math.max(-1, ...parents.get(id).map((p) => visit(p, seen))) + 1;
    depth.set(id, d);
    return d;
  };
  ids.forEach((id) => visit(id));
  const layers = [];
  for (const id of ids) (layers[depth.get(id)] ??= []).push(id);
  const x = new Map();
  layers.forEach((layer, d) => {
    if (d > 0) {
      const at = (id) => {
        const ps = parents.get(id);
        return ps.length ? ps.reduce((a, p) => a + x.get(p), 0) / ps.length : 0;
      };
      layer.sort((a, b) => at(a) - at(b));
    }
    layer.forEach((id, i) => x.set(id, i - (layer.length - 1) / 2));
  });
  const widest = Math.max(...layers.map((l) => l.length));
  const pos = new Map(ids.map((id) => [id, {
    x: (x.get(id) + (widest - 1) / 2) * (W + GX),
    y: depth.get(id) * (H + GY),
  }]));
  return { pos, width: widest * (W + GX) - GX, height: layers.length * (H + GY) - GY };
}

/** graph: Runtime.graph(). */
export function drawGraph(graph, onPick) {
  if (!graph.topics.length) return h('p', {}, t('This course has no topics.'));
  const { pos, width, height } = layout(graph);
  const pad = 8;
  const root = svg('svg', { viewBox: `${-pad} ${-pad} ${width + 2 * pad} ${height + 2 * pad}`, width: width + 2 * pad, role: 'img', 'aria-label': t('Topic map'), class: 'graph' });
  for (const l of graph.links) {
    const a = pos.get(l.from), b = pos.get(l.to);
    if (!a || !b) continue;
    const x1 = a.x + W / 2, y1 = a.y + H, x2 = b.x + W / 2, y2 = b.y;
    // A link that skips layers bends aside so it does not run behind the topics between.
    const skip = Math.round((y2 - y1) / (H + GY)) - 1;
    const o = skip > 0 ? 0.8 * W : 0, dy = (y2 - y1) * 0.35;
    const d = `M${x1},${y1} C${x1 + o},${y1 + dy} ${x2 + o},${y2 - dy} ${x2},${y2}`;
    root.append(svg('path', { d, class: `link${l.weight > 0 && l.weight < 1 ? ' partial' : ''}` }));
  }
  for (const topic of graph.topics) {
    const p = pos.get(topic.id);
    const label = topic.title.length > 22 ? topic.title.slice(0, 21) + '…' : topic.title;
    // REP.27: a learned topic is shaded by its progress towards mastery, light to dark.
    const shaded = typeof topic.progress === 'number';
    const g = svg('g', { class: `node ${topic.state}${shaded ? ' shaded' : ''}${shaded && topic.progress >= 0.6 ? ' dark' : ''}`, transform: `translate(${p.x},${p.y})`, tabindex: 0 },
      svg('title', {}, shaded ? t('%1 · %2% of the way to mastery', topic.title, Math.round(topic.progress * 100)) : `${topic.title} (${stateName(topic.state)})`),
      svg('rect', { width: W, height: H, rx: 10, ...(shaded ? { style: `fill-opacity: ${0.2 + 0.8 * topic.progress}` } : {}) }),
      svg('text', { x: W / 2, y: H / 2 + 5, 'text-anchor': 'middle' }, label));
    if (onPick) g.addEventListener('click', () => onPick(topic));
    root.append(g);
  }
  const key = h('p', { class: 'legend' }, STATES.map(([state, name]) => h('span', { class: state }, t(name))));
  const shading = h('p', { class: 'legend' }, t('A learned topic darkens as its reviews take it towards mastery.'));
  return h('div', { class: 'graph-view' }, key, shading, h('div', { class: 'graph-scroll' }, root));
}
