// The page: opens a course, shows the runtime's screens, the topic map and the library,
// and routes the keys. All learning decisions are the core's.
import { loadCore, today } from './core.js';
import { Session } from './session.js';
import * as store from './store.js';
import { render, gravityMarks } from './screens.js';
import { drawGraph, STATES } from './graph.js';
import { t, tn, useLanguage } from './i18n.js';
import { fromInput, fromDrop, fromUrl, download } from './courses.js';
import { h, kbd, button } from './dom.js';

const $ = (id) => document.getElementById(id);
const main = $('main');
let core = null;
let session = null;
let view = null;
let mode = 'study';
let busy = false;

if ('serviceWorker' in navigator && location.protocol !== 'file:') navigator.serviceWorker.register('sw.js').catch(() => {});

const topicTitle = (id) => session?.pack.topics.find((t) => t.id === id)?.title ?? id;

const app = {
  answer: (input) => act('answer', input),
  proceed: () => act('proceed'),
  begin: (task) => act('begin', task),
  set: (input) => setting(input),
  topicTitle,
  now: today,
  get status() { return session?.status; },
  get description() { return session?.pack.description; },
};

function notice(text) {
  const n = $('notice');
  n.textContent = text || '';
  n.hidden = !text;
  clearTimeout(notice.t);
  if (text) notice.t = setTimeout(() => (n.hidden = true), 8000);
}

async function act(name, arg) {
  if (busy || !session) return;
  busy = true;
  try {
    await session.call(name, arg);
    notice('');
    showStudy();
  } catch (e) {
    notice(e.message);
  } finally {
    busy = false;
  }
}

/** What the core refused in a setting, in the interface language (XP.24, GRAPH.38, GRAPH.40, SEL.27, SEL.29). */
function settingIssue(input, issue) {
  if (!issue) return '';
  if ('goal' in input) return t('The daily goal is a whole number of XP, 1 or more.');
  if ('holistic' in input) return t('This course has no holistic mode.');
  if ('gravity' in input) {
    return issue.startsWith('A course holds')
      ? t('At most 5 topics can be wanted sooner. Take a mark off first.')
      : t('Only a topic of this course can be wanted sooner.');
  }
  if (issue === 'Finish the open task first.') return t('Finish the open task first.');
  if ('refresher' in input) return t('Finish the placement test on the menu first.'); // PLACE.5
  return t('This course is reached only by finishing the one before it.');
}

/** A setting: the daily goal, leagues, the course of the package, holistic mode, gravity marks, test-prep mode. */
async function setting(input, then = showStudy) {
  if (busy || !session) return;
  busy = true;
  try {
    const st = await session.set(input);
    notice(settingIssue(input, st.issue));
    then();
  } catch (e) {
    notice(e.message);
  } finally {
    busy = false;
  }
}

function show(v, m) {
  view?.stop?.();
  view = v;
  mode = m;
  main.replaceChildren(v.node);
  $('hints').replaceChildren(...(v.hints || []).flatMap(([k, label]) => [h('span', {}, kbd(k), ' ', label)]), h('span', {}, kbd('?'), ' ', t('keys')));
  $('nav-map').hidden = !session;
  $('course-title').textContent = session?.pack.title ?? '';
  document.title = session ? `${session.pack.title} · OmaLearn` : 'OmaLearn';
  window.scrollTo(0, 0);
  if (!main.contains(document.activeElement)) main.focus({ preventScroll: true });
}

function showStudy() {
  if (!session) return showLibrary();
  show(render(session.screen, app), 'study');
}

function showMap(picked = null) {
  if (!session) return;
  const info = h('p', { class: 'hint' }, t('Select a topic to see where it stands.'));
  const graph = session.graph();
  // SEL.27: a mark set or taken off on the map shows the map again, the topic still picked.
  const marking = { set: (input) => setting(input, () => showMap(picked)) };
  const panel = h('div', {}, gravityMarks(session.status, graph, picked, marking));
  const topics = new Map((session.status.topics || []).map((x) => [x.id, x]));
  const pick = (topic) => {
    const st = topics.get(topic.id) || {};
    const parts = [topic.title, t(STATES.find(([s]) => s === topic.state)?.[1] ?? topic.state).toLowerCase()];
    if (st.dueAt != null) {
      const days = Math.round(st.dueAt - today());
      parts.push(days <= 0 ? t('review due') : tn('review in %n day(s)', days));
    }
    info.textContent = parts.join(' · ');
    picked = topic.id;
    panel.replaceChildren(gravityMarks(session.status, graph, picked, marking) || '');
  };
  show({
    node: h('section', { class: 'screen map' }, h('h1', {}, t('Topic map')), drawGraph(graph, pick), info, panel,
      h('div', { class: 'actions' }, button(t('Back'), 'Esc', showStudy, 'primary'))),
    back: showStudy,
    primary: showStudy,
    hints: [['Esc', t('back')]],
  }, 'map');
}

async function showLibrary() {
  const known = await store.courses();
  const pickers = h('div', { class: 'row' },
    button(t('Open a course pack'), 'P', () => $('pick-pack').click()),
    button(t('Open a course folder'), 'F', () => $('pick-folder').click()));
  const list = h('ol', { class: 'tasks' }, known.map((c, i) =>
    h('li', {}, h('button', { type: 'button', class: 'task', onclick: () => openStored(c.id) },
      kbd(String(i + 1)), h('span', { class: 'title' }, c.title), session?.pack.id === c.id ? h('span', { class: 'mins' }, t('open')) : null))));
  const record = session
    ? h('div', { class: 'record' },
        h('h2', {}, t('Your record')),
        h('p', {}, t('Everything you have done in %1 is kept in this browser, and nowhere else. Export it to keep a copy or to move to another device.', session.pack.title)),
        h('div', { class: 'row' },
          button(t('Export record'), 'X', exportRecord),
          button(t('Import record'), 'I', () => $('pick-record').click()),
          button(t('Forget this course'), null, forgetCourse, 'quiet')))
    : null;
  show({
    node: h('section', { class: 'screen library' },
      h('h1', {}, t('Courses')),
      known.length ? list : h('p', { class: 'lead' }, t('Open a course to begin. OmaLearn works offline once a course is open; nothing you do leaves this device.')),
      pickers,
      h('p', { class: 'hint drop' }, t('Or drop a course pack or a course folder anywhere on this page.')),
      record),
    primary: () => (session ? showStudy() : $('pick-pack').click()),
    digit: (n) => (known[n - 1] ? (openStored(known[n - 1].id), true) : false),
    letter: (c) => {
      const keys = { p: () => $('pick-pack').click(), f: () => $('pick-folder').click() };
      if (session) Object.assign(keys, { x: exportRecord, i: () => $('pick-record').click() });
      return keys[c] ? (keys[c](), true) : false;
    },
    back: () => session && showStudy(),
    hints: [['1-9', t('open')], ['P', t('pack')], ['F', t('folder')], ['Esc', t('back')]],
  }, 'library');
}

async function openCourse(pack) {
  const s = await Session.open(core, pack, await store.courseStore(pack.id));
  session?.close();
  session = s;
  await useLanguage(pack.language);
  await store.savePack(pack);
  showStudy();
}

async function openStored(id) {
  if (session?.pack.id === id) return showStudy();
  await load(store.pack(id));
}

async function load(packPromise) {
  try {
    await openCourse(await packPromise);
  } catch (e) {
    const issues = (e.issues || []).filter((i) => i.error).slice(0, 5).map((i) => i.text);
    notice([e.message, ...issues].join('\n'));
  }
}

function exportRecord() {
  const date = new Date().toISOString().slice(0, 10);
  download(`${session.pack.id}-record-${date}.jsonl`, session.exportRecord());
}

async function forgetCourse() {
  if (!confirm(t('Forget %1 and your record in it? Export the record first if you want to keep it.', session.pack.title))) return;
  await store.forget(session.pack.id);
  session.close();
  session = null;
  showLibrary();
}

function toggleHelp(open = $('help').hidden) {
  $('help').hidden = !open;
  if (open) $('help-close').focus();
  else main.focus({ preventScroll: true });
}

document.addEventListener('keydown', (e) => {
  if (e.ctrlKey || e.metaKey || e.altKey || e.isComposing) return;
  if (!$('help').hidden) {
    if (['Escape', '?', 'Enter', ' '].includes(e.key)) {
      e.preventDefault();
      toggleHelp(false);
    }
    return;
  }
  const typing = e.target.matches?.('input, textarea, select');
  if (typing) {
    if (e.key === 'Escape') e.target.blur();
    return;
  }
  if (!view) return;
  let done = true;
  if (e.key === '?') toggleHelp(true);
  else if (e.key === 'Escape') view.back?.();
  else if (e.key === 'Enter' || e.key === ' ') view.primary?.();
  else if (/^[1-9]$/.test(e.key)) done = !!view.digit?.(Number(e.key));
  else if (e.key.length === 1) {
    const c = e.key.toLowerCase();
    done = !!view.letter?.(c);
    if (!done && c === 'm' && session) done = (mode === 'map' ? showStudy() : showMap(), true);
    else if (!done && c === 'c') done = (mode === 'library' ? showStudy() : showLibrary(), true);
  } else done = false;
  if (done) e.preventDefault();
});

$('nav-home').onclick = () => showStudy();
$('nav-map').onclick = () => showMap();
$('nav-courses').onclick = () => showLibrary();
$('nav-help').onclick = () => toggleHelp(true);
$('help-close').onclick = () => toggleHelp(false);
$('help').onclick = (e) => e.target === $('help') && toggleHelp(false);
$('pick-pack').onchange = (e) => load(fromInput(core, e.target)).finally(() => (e.target.value = ''));
$('pick-folder').onchange = (e) => load(fromInput(core, e.target)).finally(() => (e.target.value = ''));
$('pick-record').onchange = async (e) => {
  const file = e.target.files[0];
  e.target.value = '';
  if (!file || !session) return;
  try {
    await session.importRecord(await file.text());
    notice(t('Record imported.'));
    showStudy();
  } catch (err) {
    notice(t('That record does not fit this course: %1', err.message));
  }
};
document.addEventListener('dragover', (e) => e.preventDefault());
document.addEventListener('drop', (e) => {
  e.preventDefault();
  if (core) load(fromDrop(core, e.dataTransfer));
});
document.addEventListener('visibilitychange', () => {
  if (document.visibilityState === 'visible' && session && mode === 'study' && session.screen.kind === 'menu') {
    session.refresh();
    showStudy();
  }
});

// Start: ?course=URL (or "fixture"), else the last course, else the library.
try {
  await useLanguage();
  core = await loadCore();
  const url = new URLSearchParams(location.search).get('course');
  if (url) {
    await load(fromUrl(core, url));
    history.replaceState(null, '', location.pathname);
  }
  if (!session) {
    const last = await store.lastCourse();
    const pack = last && (await store.pack(last));
    if (pack) await load(Promise.resolve(pack));
  }
  if (!session) showLibrary();
} catch (e) {
  main.replaceChildren(h('p', { class: 'issue' }, t('OmaLearn could not start: %1', e.message)));
}
