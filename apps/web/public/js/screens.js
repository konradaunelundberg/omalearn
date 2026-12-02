// One renderer per screen kind of spec/screens.md. A renderer takes the screen and the app
// ({answer, proceed, begin, topicTitle, now}) and returns a view: {node, primary?, digit?,
// letter?, back?, hints, stop?}. main.js routes the keys to it.
import { h, kbd, button } from './dom.js';
import { fill } from './text.js';
import { answerBox } from './item.js';
import { t, tn } from './i18n.js';

const md = (text, tag = 'div', cls = 'md') => fill(h(tag, { class: cls }), text);
const RATINGS = ['again', 'hard', 'good', 'easy'];
const CONFIDENCE = [['sure', 'Sure'], ['unsure', 'Unsure'], ['guessing', 'Guessing']];
const RATING_LABEL = { again: 'Again', hard: 'Hard', good: 'Good', easy: 'Easy' };

function taskBar(s, app, extra) {
  const task = s.task;
  if (!task) return null;
  const kind = { lesson: t('Lesson'), review: t('Review'), quiz: t('Quiz') }[task.kind] || '';
  let progress = '';
  if (task.points) progress = t('%1 of %2', task.point + 1, task.points);
  if (task.questions && s.kind !== 'summary') progress = t('Question %1 of %2', task.question, task.questions);
  return h('div', { class: 'taskbar' },
    h('span', { class: 'tag' }, kind), h('span', { class: 'title' }, task.title || ''),
    h('span', { class: 'progress' }, progress), extra);
}

const rated = (r) => t(RATING_LABEL[r] || String(r)).toLowerCase();
const issue = (s) => (s.issue ? h('p', { class: 'issue', role: 'alert' }, s.issue) : null);
const page = (cls, ...children) => h('section', { class: `screen ${cls}` }, ...children);
const actions = (...b) => h('div', { class: 'actions' }, ...b);

/** A screen that asks nothing: Enter continues. */
/** A knowledge point's worked example, or null without one. */
function worked(ex) {
  return ex ? h('div', { class: 'worked' },
    h('h3', {}, t('Worked example')), md(ex.problem, 'div', 'md problem'),
    h('ol', { class: 'steps' }, (ex.steps || []).map((st) => h('li', {}, st.goal ? fill(h('b', { class: 'goal' }), st.goal, true) : null, md(st.text)))),
    h('div', { class: 'answer' }, h('span', { class: 'tag' }, t('Answer')), md(ex.answer))) : null;
}

function onward(cls, label, app, ...body) {
  return {
    node: page(cls, ...body, actions(button(t(label), 'Enter', () => app.proceed(), 'primary'))),
    primary: () => app.proceed(),
    hints: [['Enter', t(label).toLowerCase()]],
  };
}

/**
 * A question: the answer first, then how sure you are, then it goes. confidence=false for
 * placement. Extra letter keys: {d: don't know, e: example, s: stop}.
 */
function asking(s, app, { cls, confidence = true, extras = [], bar }) {
  let stage = 'answer';
  const box = answerBox(s.item, () => next());
  const sureRow = h('div', { class: 'confidence', hidden: true },
    h('p', { class: 'hint' }, t('How sure are you?')),
    h('div', { class: 'row' }, CONFIDENCE.map(([v, label], i) => button(t(label), String(i + 1), () => send(v)))));
  const note = h('p', { class: 'hint wait', hidden: true });
  const answerRow = actions(
    button(t('Answer'), 'Enter', () => next(), 'primary'),
    extras.map(([label, key, fn]) => button(t(label), key.toUpperCase(), fn, 'quiet')));
  function next() {
    if (stage !== 'answer') return;
    const v = box.value();
    if (v === undefined) {
      note.hidden = false;
      note.textContent = s.item.kind === 'choice' ? t('Choose an answer first.') : t('Type an answer first.');
      return;
    }
    if (!confidence) return app.answer({ answer: v });
    stage = 'sure';
    box.lock();
    document.activeElement?.blur();
    answerRow.hidden = true;
    note.hidden = true;
    sureRow.hidden = false;
    sureRow.querySelector('button').focus({ preventScroll: true });
  }
  function send(c) { if (stage === 'sure') app.answer({ answer: box.value(), confidence: c }); }
  function back() {
    if (stage !== 'sure') return false;
    stage = 'answer';
    box.unlock();
    sureRow.hidden = true;
    answerRow.hidden = false;
    box.focus();
    return true;
  }
  const keys = Object.fromEntries(extras.map(([, key, fn]) => [key, fn]));
  setTimeout(() => box.focus(), 0);
  return {
    node: page(cls, bar ?? taskBar(s, app), issue(s), box.node, note, answerRow, sureRow),
    primary: next,
    digit: (n) => (stage === 'sure' ? (n <= 3 && send(CONFIDENCE[n - 1][0]), true) : box.digit(n)),
    letter: (c) => (stage === 'answer' && keys[c] ? (keys[c](), true) : false),
    back,
    hints: [
      ...(s.item.kind === 'choice' ? [['1-9', t('choose')]] : []),
      ['Enter', t('answer')],
      ...(confidence ? [['1-3', t('how sure')]] : []),
      ...extras.map(([l, k]) => [k.toUpperCase(), t(l).toLowerCase()]),
    ],
  };
}

function rating(app, field = 'rating') {
  return {
    row: h('div', { class: 'row ratings' }, RATINGS.map((r, i) => button(t(RATING_LABEL[r]), String(i + 1), () => app.answer({ [field]: RATINGS[i] }), `rate-${RATINGS[i]}`))),
    digit: (n) => (n >= 1 && n <= 4 ? (app.answer({ [field]: RATINGS[n - 1] }), true) : false),
  };
}

function clock(deadline, app, onTimeUp) {
  const el = h('span', { class: 'timer', 'aria-live': 'off' });
  let done = false;
  const tick = () => {
    const left = Math.max(0, (deadline - app.now()) * 86400);
    const m = Math.floor(left / 60), sec = Math.floor(left % 60);
    el.textContent = `${m}:${String(sec).padStart(2, '0')}`;
    el.classList.toggle('low', left < 60);
    if (left <= 0 && !done) {
      done = true;
      onTimeUp();
    }
  };
  tick();
  const id = setInterval(tick, 1000);
  return { el, stop: () => clearInterval(id) };
}

/** [tag, title] for a menu task, built from its kind and parameters (spec/screens.md). */
export function taskLabel(task, app) {
  switch (task.kind) {
    case 'lesson': return [t('Lesson'), task.topicTitle];
    case 'review': return [t('Review'), task.topicTitles ? task.topicTitles.join(', ') : task.mixWith ? t('%1, mixed with %2', task.topicTitle, task.mixWithTitle) : task.topicTitle];
    case 'quiz': return [t('Quiz'), task.practice ? t('Practice quiz') : (task.topics || []).map(app.topicTitle).join(', ') || tn('%n question(s)', task.questions)];
    case 'placement': return [t('Placement'), t('Find out where I should start')];
    case 'start': return ['', t('Start from the beginning')];
    default: return ['', task.title];
  }
}

export const screens = {
  'menu': (s, app) => {
    const st = app.status || {};
    const head = st.enrolled
      ? h('p', { class: 'stats' },
          h('span', {}, h('b', {}, String(st.learned ?? 0)), ' ', tn('of %n topic(s)', st.taught ?? 0)),
          h('span', {}, h('b', {}, String(st.due ?? 0)), ' ', tn('review(s) due', st.due ?? 0)),
          h('span', {}, h('b', {}, String(st.xp?.today ?? 0)), ' ', t('XP today')))
      : md(app.description || t('Take a short placement test so you start where you are, or begin at the start.'), 'div', 'md lead');
    const tasks = s.tasks || [];
    const list = h('ol', { class: 'tasks' }, tasks.map((t, i) => {
      const [tag, title] = taskLabel(t, app);
      return h('li', {}, h('button', { type: 'button', class: 'task', onclick: () => app.begin(t) },
        kbd(String(i + 1)), h('span', { class: 'tag' }, tag), h('span', { class: 'title' }, title),
        t.minutes ? h('span', { class: 'mins' }, t('%1 min', Math.round(t.minutes))) : null));
    }));
    return {
      node: page('menu', h('h1', {}, st.enrolled ? t('Next up') : t('Welcome')), head,
        tasks.length ? list : h('p', { class: 'empty' }, t('Nothing to do right now. Come back later for your reviews.'))),
      primary: () => tasks[0] && app.begin(tasks[0]),
      digit: (n) => (tasks[n - 1] ? (app.begin(tasks[n - 1]), true) : false),
      hints: [['Enter', t('start the first')], ['1-9', t('pick a task')], ['M', t('map')]],
    };
  },

  'placement-question': (s, app) => {
    const bar = h('div', { class: 'taskbar' }, h('span', { class: 'tag' }, t('Placement')),
      h('span', { class: 'title' }, t('Question %1', s.number)), h('span', { class: 'progress' }, t('Answer what you can; skip what you don\'t know.')));
    if (s.item.kind === 'selfrated') {
      const r = rating(app);
      return {
        node: page('placement', bar, issue(s), md(s.item.prompt, 'div', 'prompt'),
          s.answer ? h('div', { class: 'model' }, h('h3', {}, t('Model answer')), md(s.answer)) : null,
          s.rubric?.length ? h('div', {}, h('h3', {}, t('Check for')), h('ul', { class: 'rubric' }, s.rubric.map((x) => fill(h('li'), x, true)))) : null,
          h('p', { class: 'hint' }, t('How well would you have answered?')), r.row,
          actions(button(t('Don\'t know'), 'D', () => app.answer({ dontKnow: true }), 'quiet'), button(t('Stop the test'), 'S', () => app.answer({ stop: true }), 'quiet'))),
        digit: r.digit,
        letter: (c) => {
          if (c === 'd') app.answer({ dontKnow: true });
          else if (c === 's') app.answer({ stop: true });
          else return false;
          return true;
        },
        hints: [['1-4', t('rate')], ['D', t('Don\'t know').toLowerCase()], ['S', t('stop')]],
      };
    }
    return asking(s, app, {
      cls: 'placement', confidence: false, bar,
      extras: [['Don\'t know', 'd', () => app.answer({ dontKnow: true })], ['Stop the test', 's', () => app.answer({ stop: true })]],
    });
  },

  'placed': (s, app) =>
    onward('placed', 'Continue', app,
      h('h1', {}, t('Placement done')),
      h('p', { class: 'lead' }, s.learned ? t('You know %1 of %2 topics already. They count as learned.', s.learned, s.topics) : t('You start at the beginning.')),
      s.ready?.length ? h('div', {}, h('h3', {}, t('Ready to learn')), h('ul', { class: 'plain' }, s.ready.map((r) => h('li', {}, r.title)))) : null),

  'lesson-intro': (s, app) =>
    onward('intro', 'Start', app, taskBar(s, app), h('h1', {}, s.task?.title || ''), md(s.intro, 'div', 'md lead'),
      s.points?.length ? h('div', {}, h('h3', {}, t('In this lesson')), h('ol', { class: 'points' }, s.points.map((p) => fill(h('li'), p, true)))) : null),

  'example': (s, app) =>
    onward('example', 'Try one', app, taskBar(s, app), h('h2', {}, s.title || ''), md(s.explanation), worked(s.example)),

  // A review's look at its topic's lesson; proceeding goes back to the question.
  'reference': (s, app) =>
    onward('example', 'Continue', app, taskBar(s, app), h('h1', {}, s.title || ''), md(s.intro, 'div', 'md lead'),
      ...(s.points || []).map((p) => h('div', {}, h('h2', {}, p.title || ''), md(p.explanation), worked(p.example)))),

  'question': (s, app) =>
    asking(s, app, {
      cls: 'question',
      extras: [['Don\'t know', 'd', () => app.answer({ dontKnow: true })],
        ...(s.canShowExample ? [['Show example', 'e', () => app.answer({ showExample: true })]] : [])],
    }),

  'selfrate': (s, app) => {
    const r = rating(app);
    return {
      node: page('selfrate', taskBar(s, app), issue(s), md(s.item.prompt, 'div', 'prompt'),
        h('div', { class: 'compare' },
          h('div', {}, h('h3', {}, t('Your answer')), h('p', { class: 'response' }, s.response || '')),
          h('div', {}, h('h3', {}, t('Model answer')), md(s.answer))),
        s.rubric?.length ? h('div', {}, h('h3', {}, t('Check for')), h('ul', { class: 'rubric' }, s.rubric.map((x) => fill(h('li'), x, true)))) : null,
        h('p', { class: 'hint' }, t('How did you do?')), r.row),
      digit: r.digit,
      hints: RATINGS.map((r, i) => [String(i + 1), t(RATING_LABEL[r]).toLowerCase()]),
    };
  },

  'quiz-question': (s, app) => {
    const timer = clock(s.task.deadline, app, () => app.answer({ dontKnow: true }));
    const view = asking(s, app, { cls: 'quiz', bar: taskBar(s, app, timer.el), extras: [['Don\'t know', 'd', () => app.answer({ dontKnow: true })]] });
    view.stop = timer.stop;
    return view;
  },

  'feedback': (s, app) => {
    const keep = s.canKeep ? () => app.answer({ keep: true }) : null;
    const op = s.secondOpinion;
    const view = onward('feedback', 'Continue', app, taskBar(s, app),
      h('p', { class: `verdict ${s.correct ? 'right' : 'wrong'}`, role: 'status' }, s.correct ? t('Right') : t('Not this time')),
      md(s.item.prompt, 'div', 'prompt small'),
      h('dl', { class: 'answers' },
        s.response != null ? [h('dt', {}, t('You said')), fill(h('dd'), s.response || '—', true)] : null,
        s.expected ? [h('dt', {}, t('Answer')), fill(h('dd'), s.expected, true)] : null,
        s.rating ? [h('dt', {}, t('Rating')), h('dd', {}, s.selfRating && s.selfRating !== s.rating ? t('%1 (you said %2)', rated(s.rating), rated(s.selfRating)) : rated(s.rating))] : null),
      s.misconception ? h('div', { class: 'misconception' }, md(s.misconception)) : null,
      op ? h('div', { class: 'opinion' }, h('h3', {}, t('Second opinion: %1', rated(op.rating))), op.reason ? md(op.reason) : null) : null,
      h('div', { class: 'solution' }, h('h3', {}, t('Solution')), md(s.solution)),
      keep ? actions(button(t('Keep my rating'), 'K', keep, 'quiet')) : null);
    if (keep) {
      view.letter = (c) => (c === 'k' ? (keep(), true) : false);
      view.hints.push(['K', t('Keep my rating').toLowerCase()]);
    }
    return view;
  },

  'summary': (s, app) => {
    const quiz = Array.isArray(s.questions);
    let head = s.passed ? t('Well done') : t('Not passed yet');
    if (quiz) head = s.timeUp ? t('Time is up') : t('Quiz done');
    return onward('summary', 'Continue', app, taskBar(s, app), h('h1', {}, head),
      h('p', { class: 'stats' },
        quiz ? h('span', {}, h('b', {}, t('%1 of %2', s.right, s.questions.length)), ' ', t('right')) : null,
        h('span', {}, h('b', {}, `+${s.xp ?? 0}`), ' XP')),
      !quiz && !s.passed ? h('p', { class: 'lead' }, t('This one comes back soon, with more help.')) : null,
      quiz ? h('ol', { class: 'results' }, s.questions.map((q) =>
        h('li', { class: q.correct ? 'right' : 'wrong' },
          md(q.prompt, 'div', 'prompt small'),
          h('dl', { class: 'answers' }, h('dt', {}, t('You said')), fill(h('dd'), q.response || '—', true), h('dt', {}, t('Answer')), fill(h('dd'), q.expected || '', true)),
          h('details', { open: !q.correct }, h('summary', {}, t('Solution')), md(q.solution))))) : null);
  },
};

/** The view for a screen, or a plain notice for a kind this version does not know. */
export function render(s, app) {
  const r = screens[s.kind];
  if (r) return r(s, app);
  return onward('unknown', 'Continue', app, h('p', {}, t('This screen (%1) needs a newer OmaLearn.', s.kind)));
}
