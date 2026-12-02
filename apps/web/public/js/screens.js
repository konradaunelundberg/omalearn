// One renderer per screen kind of spec/screens.md. A renderer takes the screen and the app
// ({answer, proceed, begin, topicTitle, now, status, description}) and returns a view: {node,
// primary?, digit?, letter?, back?, hints, stop?}. main.js routes the keys to it.
import { h, kbd, button } from './dom.js';
import { fill } from './text.js';
import { answerBox, partsList } from './item.js';
import { t, tn } from './i18n.js';

const md = (text, tag = 'div', cls = 'md') => fill(h(tag, { class: cls }), text);
// XP.10: the band a finished task's award came from.
const bandLabel = (band) => ({ bonus: t('Bonus XP'), full: t('Full XP'), most: t('Most of the XP'), little: t('A little XP'), zero: t('No XP'), penalty: t('XP penalty') })[band] ?? band;

function taskBar(s, app, extra) {
  const task = s.task;
  if (!task) return null;
  const kind = task.exam ? examName(task.exam) // QUIZ.42: a course exam, run as a quiz
    : task.practice ? t('Practice test') // QUIZ.49: a practice test, run as a quiz
    : { lesson: t('Lesson'), review: t('Review'), quiz: t('Quiz'), multistep: t('Multistep task') }[task.kind] || '';
  let progress = '';
  if (task.points) progress = t('%1 of %2', task.point + 1, task.points);
  if (task.questions && s.kind !== 'summary') progress = t('Question %1 of %2', task.question, task.questions);
  // REP.7: a review of another course names it.
  const from = task.courseTitle ? h('span', { class: 'from' }, t('from %1', task.courseTitle)) : null;
  return h('div', { class: 'taskbar' },
    h('span', { class: 'tag' }, kind), h('span', { class: 'title' }, task.title || ''), from,
    h('span', { class: 'progress' }, progress), extra);
}

// LES.27, LES.28: what the core refuses when looking aside, in the interface language.
const ASIDE_ISSUES = {
  'only a topic already learned can be read here': 'Only a topic you have learned can be read here.',
  'the course has no such topic': 'The course has no such topic.',
  'say what could be explained better': 'Say what could be explained better.',
  'that is not on this screen': 'That is not on this screen.',
};
const issue = (s) => (s.issue ? h('p', { class: 'issue', role: 'alert' }, ASIDE_ISSUES[s.issue] ? t(ASIDE_ISSUES[s.issue]) : s.issue) : null);
const page = (cls, ...children) => h('section', { class: `screen ${cls}` }, ...children);
const actions = (...b) => h('div', { class: 'actions' }, ...b);
const signed = (xp) => `${xp > 0 ? '+' : ''}${xp ?? 0}`;

/** A knowledge point's worked example, or null without one. */
function worked(ex) {
  return ex ? h('div', { class: 'worked' },
    h('h3', {}, t('Worked example')), md(ex.problem, 'div', 'md problem'),
    h('ol', { class: 'steps' }, (ex.steps || []).map((st) => h('li', {}, st.goal ? fill(h('b', { class: 'goal' }), st.goal, true) : null, md(st.text)))),
    h('div', { class: 'answer' }, h('span', { class: 'tag' }, t('Answer')), md(ex.answer))) : null;
}

/** A topic's introduction and its points' explanations and worked examples (LES.9, LES.27). */
const pointsOf = (s) =>
  [md(s.intro, 'div', 'md lead'), ...(s.points || []).map((p) => h('div', {}, h('h2', {}, p.title || ''), md(p.explanation), worked(p.example)))];

/** What a flag names, as the learner reads it (LES.28). */
function flagName(f, i, flags) {
  const n = flags.slice(0, i + 1).filter((g) => g.about === f.about).length;
  if (f.about === 'intro') return t('The introduction');
  if (f.about === 'example') return t('Worked example: %1', f.title || '');
  return f.about === 'question' ? t('Question %1', n) : t('Solution %1', n);
}

/**
 * Below a lesson's screen: the topics it builds on, each opened in reference mode (LES.27,
 * GRAPH.15), its look-back (LES.9) and a flag on what the screen shows (LES.28). The core says
 * what is offered: `task.prerequisites` and `flags`.
 */
let flagSent = false; // the next lesson screen thanks the learner for the flag just sent
function asides(s, app) {
  // Only while the lesson is open: its screens then carry `flags`, and its summary has none.
  const flags = s.flags || [];
  if (!flags.length) return null;
  const prereqs = s.task?.prerequisites || [];
  const links = prereqs.length
    ? h('p', { class: 'prerequisites' }, h('span', { class: 'tag' }, t('Builds on:')),
        prereqs.map((p) => h('button', { type: 'button', class: 'quiet', onclick: () => app.answer({ reference: p.topic }) }, p.title)))
    : null;
  const what = h('select', { 'aria-label': t('What it is about') }, flags.map((f, i) => h('option', { value: String(i) }, flagName(f, i, flags))));
  const words = h('textarea', { rows: 3, placeholder: t('What could be explained better?'), 'aria-label': t('What could be explained better?') });
  const send = () => {
    const f = flags[Number(what.value) || 0];
    if (!f || !words.value.trim()) return;
    flagSent = true;
    app.answer({ flag: { item: f.id, text: words.value } });
  };
  const form = h('details', { class: 'flag' }, h('summary', {}, t('Flag something')), what, words,
    h('div', { class: 'actions' }, button(t('Send'), null, send, 'quiet')));
  const thanks = flagSent && !s.issue ? h('p', { class: 'hint', role: 'status' }, t('Thank you. The authors will read it.')) : null;
  flagSent = false;
  return h('aside', { class: 'asides' }, links,
    s.kind !== 'look-back' ? button(t('Look back'), 'B', () => app.answer({ lookBack: true }), 'quiet') : null, form, thanks);
}

/** A screen that asks nothing: Enter continues. */
function onward(cls, label, app, ...body) {
  return {
    node: page(cls, ...body, actions(button(t(label), 'Enter', () => app.proceed(), 'primary'))),
    primary: () => app.proceed(),
    hints: [['Enter', t(label).toLowerCase()]],
  };
}

/**
 * A question: the answer goes as soon as it is given; only right or wrong counts (LES.7).
 * extras: [label, letter key, fn] buttons beside Answer; above: shown between the bar and the question.
 */
function asking(s, app, { cls, extras = [], bar, above }) {
  const box = answerBox(s.item, () => next());
  const note = h('p', { class: 'hint wait', hidden: true });
  const choosing = ['choice', 'select'].includes((s.item.kind === 'stepped' ? s.item.parts[s.item.part] : s.item).kind);
  function next() {
    const v = box.value();
    if (v === undefined) {
      note.hidden = false;
      note.textContent = choosing ? t('Choose an answer first.') : t('Type an answer first.');
      return;
    }
    app.answer({ answer: v });
  }
  const keys = Object.fromEntries(extras.map(([, key, fn]) => [key, fn]));
  setTimeout(() => box.focus(), 0);
  return {
    node: page(cls, bar ?? taskBar(s, app), above, issue(s), box.node, note,
      actions(button(t('Answer'), 'Enter', () => next(), 'primary'),
        extras.map(([label, key, fn]) => button(t(label), key.toUpperCase(), fn, 'quiet')))),
    primary: next,
    digit: (n) => box.digit(n),
    letter: (c) => (keys[c] ? (keys[c](), true) : false),
    hints: [
      ...(choosing ? [['1-9', t('choose')]] : []),
      ['Enter', t('answer')],
      ...extras.map(([l, k]) => [k.toUpperCase(), t(l).toLowerCase()]),
    ],
  };
}

function clock(deadline, app, onTimeUp) {
  const el = h('span', { class: 'timer', 'aria-live': 'off' });
  let done = false;
  let id = null;
  const tick = () => {
    const left = Math.max(0, (deadline - app.now()) * 86400);
    const m = Math.floor(left / 60), sec = Math.floor(left % 60);
    el.textContent = `${m}:${String(sec).padStart(2, '0')}`;
    el.classList.toggle('low', left < 60);
    if (left <= 0 && !done) {
      done = true;
      clearInterval(id);
      setTimeout(onTimeUp, 0); // after the screen on show has finished rendering
    }
  };
  tick();
  if (!done) id = setInterval(tick, 1000);
  return { el, stop: () => clearInterval(id) };
}

/** A local day number (days from 1970-01-01) as a date in the interface language. */
function dateOf(day) {
  const lang = globalThis.document?.documentElement?.lang || 'en';
  return new Date(day * 86400000).toLocaleDateString(lang, { timeZone: 'UTC', year: 'numeric', month: 'long', day: 'numeric' });
}

/** A course exam's name (QUIZ.40, QUIZ.41). */
const examName = (exam) => (exam === 'final' ? t('Final exam') : t('Midterm exam'));

/** A moment (days from 1970-01-01, UTC) as its local date in the interface language. */
function momentDate(at) {
  const lang = globalThis.document?.documentElement?.lang || 'en';
  return new Date(at * 86400000).toLocaleDateString(lang, { year: 'numeric', month: 'long', day: 'numeric' });
}

/** [tag, title] for a menu task, built from its kind and parameters (spec/screens.md). */
export function taskLabel(task) {
  switch (task.kind) {
    case 'lesson': return [task.remedial ? t('Lesson again') : t('Lesson'), task.topicTitle];
    // SEL.30: an early review, while test-prep mode is on.
    case 'review': return [task.remedial ? t('Extra review') : task.early ? t('Early review') : t('Review'), task.topicTitle];
    case 'quiz': return [task.retake ? t('Quiz retake') : t('Quiz'), tn('%n question(s)', task.questions)];
    // QUIZ.40, QUIZ.41, QUIZ.45: a course exam, or its retake.
    case 'exam': return [task.retake ? (task.exam === 'final' ? t('Final exam retake') : t('Midterm exam retake')) : examName(task.exam),tn('%n question(s)', task.questions)];
    // QUIZ.48: the course's practice test.
    case 'practice': return [t('Practice test'), tn('%n question(s)', task.questions)];
    // PLACE.36: a refresher the learner asked for.
    case 'placement': return task.refresher ? [t('Refresher'), t('Bring my place up to date')] : [t('Placement'), t('Find out where I should start')];
    // CONT.43, CONT.49: one longer task in steps; a required one counts toward finishing the course.
    case 'multistep': return [task.required ? t('Required multistep task') : t('Multistep task'), task.title];
    default: return ['', task.title];
  }
}

/** What a menu task is worth, a quiz's time limit and a multistep's length (XP.4-7, QUIZ.17, CONT.44). */
function taskSize(task) {
  const parts = [];
  if (task.courseTitle) parts.push(t('from %1', task.courseTitle)); // REP.7
  if (task.kind === 'multistep') parts.push(tn('%n question(s)', task.questions));
  if (task.xp) parts.push(t('%1 XP', task.xp));
  if ((task.kind === 'quiz' || task.kind === 'exam' || task.kind === 'practice') && task.minutes) parts.push(t('%1 min', Math.round(task.minutes)));
  // QUIZ.43: an exam outside its window waits for it.
  if (task.kind === 'exam' && task.startable === false && task.window) {
    parts.push(t('can be started from %1 to %2', momentDate(task.window.from), momentDate(task.window.until)));
  }
  return parts.join(' · ');
}

/** G-REP.11: the learner's other courses whose content is gone; their reviews wait for them. */
function missingCourses(st) {
  const missing = (st.graphs || []).filter((g) => g.missing);
  if (!missing.length) return null;
  return h('ul', { class: 'plain missing' },
    missing.map((g) => h('li', {}, t('Reviews from %1 are skipped until the course is added again.', g.title))));
}

/** XP.24: the daily goal, a setting the core checks; a refused one comes back as a notice. */
function goalForm(st, app) {
  const field = h('input', { type: 'number', min: '1', step: '1', value: String(st.xp?.goal ?? ''), 'aria-label': t('Daily goal') });
  return h('form', { class: 'stats goal', onsubmit: (e) => { e.preventDefault(); app.set({ goal: Number(field.value) }); } },
    h('label', {}, t('Daily goal'), ' ', field, ' XP'), ' ', h('button', { type: 'submit' }, t('Set goal')),
    st.xp?.goalMet ? h('span', { class: 'met' }, t('Goal met today')) : null);
}

/** XP.29-31: the league's tier and this week's leaderboard, or the way back in for one opted out. */
function league(lg, app) {
  if (!lg) return null;
  if (!lg.takingPart) {
    return h('div', { class: 'league' },
      h('p', { class: 'stats' }, t('Not in a league (tier %1 kept)', lg.tier), ' ',
        h('button', { type: 'button', onclick: () => app.set({ leagues: true }) }, t('Join leagues'))));
  }
  const rows = (lg.leaderboard || []).map((r) =>
    h('li', { class: r.you ? 'you' : null }, h('b', {}, String(r.rank)), ' ', r.you ? t('You') : (r.name || '–'), ' · ', t('%1 XP', r.weekXp)));
  return h('div', { class: 'league' },
    h('h3', {}, t('League, tier %1', lg.tier)),
    h('ol', { class: 'plain leaderboard' }, rows),
    h('button', { type: 'button', onclick: () => app.set({ leagues: false }) }, t('Leave leagues')));
}

/**
 * PLACE.38: a way to ask for a clean slate on the course the learner is in, confirmed before the
 * core is asked; cancelling changes nothing.
 */
function cleanSlate(app) {
  const confirm = h('span', { class: 'clean-slate-confirm', hidden: true },
    t('This forgets everything that counts as learned in this course and the courses that share its topics, with their reviews and unfinished tasks. Your XP is kept. Then a placement test finds where to start.'),
    ' ', h('button', { type: 'button', class: 'clean-slate-yes', onclick: () => app.set({ cleanSlate: true }) }, t('Wipe and start again')),
    ' ', h('button', { type: 'button', class: 'clean-slate-no', onclick: () => { confirm.setAttribute('hidden', ''); ask.removeAttribute('hidden'); } }, t('Cancel')));
  const ask = h('button', { type: 'button', class: 'clean-slate', onclick: () => { ask.setAttribute('hidden', ''); confirm.removeAttribute('hidden'); } },
    t('Start over with a clean slate…'));
  return [' ', ask, ' ', confirm];
}

/**
 * GRAPH.37, GRAPH.38: the package's courses, when it has more than one, with a way into each the
 * learner may choose; GRAPH.40: holistic mode of the one they are in; SEL.29: test-prep mode of
 * each course they could choose (once enrolled, so also of a package's only course). The core
 * refuses the rest.
 */
function courses(st, app) {
  const list = st.courses || [];
  if (list.length < 2 && !(st.enrolled && list.length)) return null;
  const current = list.find((c) => c.enrolled);
  const state = (c) => [c.enrolled ? t('studying now') : null, c.complete ? t('finished') : null,
    c.promotionOnly && !c.enrolled ? t('reached by finishing the one before') : null,
    c.exams?.reviewPeriod ? t('review period before the final exam') : null].filter(Boolean).join(' · '); // SEL.31
  return h('div', { class: 'courses' },
    h('h3', {}, t('Courses')),
    h('ul', { class: 'plain' }, list.map((c) => h('li', { class: c.enrolled ? 'you' : null, 'data-course': c.id },
      c.title, state(c) ? h('span', { class: 'hint' }, ' · ', state(c)) : null,
      !c.enrolled && !c.promotionOnly ? [' ', h('button', { type: 'button', onclick: () => app.set({ course: c.id }) }, t('Study this course'))] : null,
      st.enrolled && (c.enrolled || !c.promotionOnly)
        ? [' ', h('label', { class: 'test-prep' },
            h('input', { type: 'checkbox', checked: !!c.testPrep, onchange: (e) => app.set({ testPrep: { course: c.id, on: e.target.checked } }) }),
            ' ', t('Test prep: stay in this course and review all of it'))]
        : null,
      // QUIZ.39, QUIZ.46: the course ends in a final exam after a review period.
      st.enrolled && c.enrolled
        ? [' ', h('label', { class: 'final-exam' },
            h('input', { type: 'checkbox', checked: !!c.exams?.final, onchange: (e) => app.set({ exams: { course: c.id, final: e.target.checked } }) }),
            ' ', t('Final exam: end the course with a review period and an exam'))]
        : null,
      // PLACE.36: the learner asks for a refresher on the course; it goes on the menu.
      st.enrolled && c.enrolled && !st.placing
        ? [' ', h('button', { type: 'button', class: 'refresher', onclick: () => app.set({ refresher: true }) }, t('Take a refresher test'))]
        : null,
      st.enrolled && c.enrolled ? cleanSlate(app) : null))),
    st.enrolled && current?.holisticAllowed
      ? h('label', { class: 'holistic' },
          h('input', { type: 'checkbox', checked: !!current.holistic, onchange: (e) => app.set({ holistic: e.target.checked }) }),
          ' ', t('Holistic mode: also learn what the courses before this one teach'))
      : null);
}

/** GRAPH.37: the task finished the course, and the learner is in the next one. */
const promoted = (s) => (s.promoted ? h('p', { class: 'lead promoted' }, t('Course finished. You are now in %1.', s.promoted.title)) : null);

export const screens = {
  'menu': (s, app) => {
    const st = app.status || {};
    const stat = (value, label) => h('span', {}, h('b', {}, String(value)), ' ', label);
    // XP.24: today's XP against the daily goal; XP.27: progress; XP.25: pace; XP.26: completion.
    const head = st.enrolled
      ? h('div', {},
          h('p', { class: 'stats' },
            stat(st.learned ?? 0, tn('of %n topic(s)', st.taught ?? 0)),
            stat(st.due ?? 0, tn('review(s) due', st.due ?? 0)),
            stat(`${st.xp?.today ?? 0}/${st.xp?.goal ?? 0}`, t('XP today'))),
          h('p', { class: 'stats course' },
            // QUIZ.50: a course with practice tests shows the estimated score in place of progress.
            st.estimate === undefined ? stat(`${Math.round((st.progress ?? 0) * 100)}%`, t('of the course'))
              : st.estimate === null ? h('span', {}, t('No estimate yet'))
              : stat(st.estimate, t('estimated score')),
            stat(Math.round(st.pace ?? 0), t('XP a weekday')),
            st.completion != null ? h('span', {}, t('Done around %1', dateOf(st.completion))) : null),
          goalForm(st, app), league(st.league, app), courses(st, app), missingCourses(st))
      : h('div', {}, md(app.description || t('Take a short placement test so you start where you are.'), 'div', 'md lead'), courses(st, app));
    // LES.27, G-LES.10: from the menu, a learned topic opens in reference mode.
    const learned = (st.topics || []).filter((x) => x.state === 'learned' || x.state === 'mastered');
    const reading = learned.length
      ? h('details', { class: 'reading' }, h('summary', {}, t('Read a topic you have learned')),
          h('ul', { class: 'plain' }, learned.map((x) =>
            h('li', {}, h('button', { type: 'button', class: 'quiet', onclick: () => app.answer({ reference: x.id }) }, x.title)))))
      : null;
    const tasks = s.tasks || [];
    const list =h('ol', { class: 'tasks' }, tasks.map((task, i) => {
      const [tag, title] = taskLabel(task);
      const size = taskSize(task);
      const blocked = task.startable === false; // QUIZ.43: outside its window
      return h('li', {}, h('button', { type: 'button', class: 'task', disabled: blocked, onclick: () => app.begin(task) },
        kbd(String(i + 1)), h('span', { class: 'tag' }, tag), h('span', { class: 'title' }, title),
        size ? h('span', { class: 'mins' }, size) : null));
    }));
    return {
      node: page('menu', h('h1', {}, st.enrolled ? t('Next up') : t('Welcome')), head,
        tasks.length ? list : h('p', { class: 'empty' }, t('Nothing to do right now. Come back later for your reviews.')), reading),
      primary: () => tasks[0] && tasks[0].startable !== false && app.begin(tasks[0]),
      digit: (n) => (tasks[n - 1] && tasks[n - 1].startable !== false ? (app.begin(tasks[n - 1]), true) : false),
      hints: [['Enter', t('start the first')], ['1-9', t('pick a task')], ['M', t('map')]],
    };
  },

  // PLACE.14: only the diagnostic has "I don't know"; PLACE.33: it can be stopped.
  'placement-question': (s, app) => {
    const bar = h('div', { class: 'taskbar' }, h('span', { class: 'tag' }, s.refresher ? t('Refresher') : t('Placement')),
      h('span', { class: 'title' }, t('Question %1', s.number)), h('span', { class: 'progress' }, t('Answer what you can; skip what you don\'t know.')));
    return asking(s, app, {
      cls: 'placement', bar,
      extras: [['Don\'t know', 'd', () => app.answer({ dontKnow: true })], ['Stop the test', 's', () => app.answer({ stop: true })]],
    });
  },

  'placed': (s, app) =>
    onward('placed', 'Continue', app,
      h('h1', {}, s.refresher ? t('Refresher done') : t('Placement done')), promoted(s),
      h('p', { class: 'lead' }, s.learned ? t('You know %1 of %2 topics already: %3% of the course. They count as learned.', s.learned, s.topics, Math.round((s.progress ?? 0) * 100)) : t('You start at the beginning.')),
      s.ready?.length ? h('div', {}, h('h3', {}, t('Ready to learn')), h('ul', { class: 'plain' }, s.ready.map((r) => h('li', {}, r.title)))) : null),

  'lesson-intro': (s, app) =>
    onward('intro', 'Start', app, taskBar(s, app), h('h1', {}, s.task?.title || ''), md(s.intro, 'div', 'md lead'),
      s.points?.length ? h('div', {}, h('h3', {}, t('In this lesson')), h('ol', { class: 'points' }, s.points.map((p) => fill(h('li'), p, true)))) : null),

  'example': (s, app) =>
    onward('example', 'Try one', app, taskBar(s, app), h('h2', {}, s.title || ''), md(s.explanation), worked(s.example)),

  // LES.27, REV.10, CONT.44: a topic in reference mode, with no question; proceeding goes back to
  // the screen under it.
  'reference': (s, app) =>
    onward('example', 'Back', app, taskBar(s, app), h('h1', {}, s.title || ''), ...pointsOf(s)),

  // LES.9: everything earlier in the lesson's attempt, and the solutions answered so far.
  'look-back': (s, app) =>
    onward('example', 'Back', app, taskBar(s, app), h('h1', {}, t('Looking back')), ...pointsOf(s),
      s.answered?.length ? h('div', {}, h('h2', {}, t('Your answers so far')), h('ol', { class: 'results' }, s.answered.map((q) =>
        h('li', { class: q.correct ? 'right' : 'wrong' },
          md(q.prompt, 'div', 'prompt small'),
          h('dl', { class: 'answers' }, h('dt', {}, t('You said')), fill(h('dd'), String(q.response || '—'), true), h('dt', {}, t('Answer')), fill(h('dd'), q.expected || '', true)),
          h('div', { class: 'solution' }, h('h3', {}, t('Solution')), md(q.solution)),
          q.misconception ? h('div', { class: 'misconception' }, md(q.misconception)) : null)))) : null),

  // CONT.44: a multistep begun shows its shared situation, then its questions in order.
  'multistep-context': (s, app) =>
    onward('intro', 'Begin', app, taskBar(s, app), h('h1', {}, s.title || s.task?.title || ''),
      h('h3', {}, t('The situation')), md(s.context, 'div', 'md lead')),

  // LES.9, REV.9: no "I don't know" here. A lesson may look back at the example (LES.9); a
  // review may open its lesson (REV.10), and so may a multistep question (CONT.44), whose
  // situation stays above it.
  'question': (s, app) =>
    asking(s, app, {
      cls: 'question',
      above: s.context ? md(s.context, 'div', 'md context') : null,
      extras: [
        ...(s.canShowExample ? [['Show example', 'e', () => app.answer({ showExample: true })]] : []),
        ...(['review', 'multistep'].includes(s.task?.kind) ? [['Open the lesson', 'o', () => app.answer({ openLesson: true })]] : []),
      ],
    }),

  // QUIZ.19: no "I don't know". When the time is up, an answer ends the quiz (QUIZ.23).
  'quiz-question': (s, app) => {
    const timer = clock(s.task.deadline, app, () => app.answer({ answer: '' }));
    const view = asking(s, app, { cls: 'quiz', bar: taskBar(s, app, timer.el) });
    view.stop = timer.stop;
    return view;
  },

  'feedback': (s, app) =>
    onward('feedback', 'Continue', app, taskBar(s, app),
      h('p', { class: `verdict ${s.correct ? 'right' : 'wrong'}`, role: 'status' }, s.correct ? t('Right') : t('Not this time')),
      md(s.item.prompt, 'div', 'prompt small'),
      // CONT.27: a stepped question's parts, each marked, once it has ended.
      s.item.kind === 'stepped' ? partsList(s.item.parts || [], true) : null,
      h('dl', { class: 'answers' },
        s.response != null ? [h('dt', {}, t('You said')), fill(h('dd'), s.response || '—', true)] : null,
        s.expected ? [h('dt', {}, t('Answer')), fill(h('dd'), s.expected, true)] : null),
      h('div', { class: 'solution' }, h('h3', {}, t('Solution')), md(s.solution)),
      // CONT.41: a note on the wrong answer given, beside the solution.
      s.misconception ? h('div', { class: 'misconception' }, h('h3', {}, t('About your answer')), md(s.misconception)) : null),

  'summary': (s, app) => {
    const quiz = Array.isArray(s.questions);
    const head = s.passed ? t('Well done') : t('Not passed yet');
    return onward('summary', 'Continue', app, taskBar(s, app), h('h1', {}, head), promoted(s),
      h('p', { class: 'stats' },
        quiz ? h('span', {}, h('b', {}, t('%1 of %2', s.right, s.questions.length)), ' ', t('right')) : null,
        quiz && typeof s.score === 'number' ? h('span', {}, h('b', {}, `${Math.round(s.score * 100)}%`)) : null,
        // QUIZ.50: a practice test's estimated score.
        s.practice && typeof s.estimate === 'number' ? h('span', { class: 'estimate' }, h('b', {}, String(s.estimate)), ' ', t('estimated score')) : null,
        h('span', {}, h('b', {}, `${signed(s.xp)} XP`)),
        s.band ? h('span', { class: 'band' }, bandLabel(s.band)) : null),
      // XP.14, XP.17: a failed task with rushed answers says so, with the XP it cost.
      s.blownOff ? h('p', { class: 'issue' }, t('Too many answers were rushed, so this task costs XP. Take your time.')) : null,
      quiz && s.timeUp ? h('p', { class: 'lead' }, t('The time ran out. The questions not answered count as wrong.')) : null,
      !quiz && !s.passed ? h('p', { class: 'lead' }, t('This one comes back soon, with more help.')) : null,
      // CONT.52: a required multistep not passed comes back later, from its first question.
      s.required && !s.passed ? h('p', { class: 'lead' }, t('You can take it again later, from the start.')) : null,
      quiz ? h('ol', { class: 'results' }, s.questions.map((q) =>
        h('li', { class: q.correct ? 'right' : 'wrong' },
          md(q.prompt, 'div', 'prompt small'),
          h('dl', { class: 'answers' }, h('dt', {}, t('You said')), fill(h('dd'), q.response || '—', true), h('dt', {}, t('Answer')), fill(h('dd'), q.expected || '', true)),
          h('details', { open: !q.correct }, h('summary', {}, t('Solution')), md(q.solution),
            q.misconception ? h('div', { class: 'misconception' }, md(q.misconception)) : null)))) : null); // CONT.41
  },
};

/** The view for a screen, or a plain notice for a kind this version does not know. */
export function render(s, app) {
  const r = screens[s.kind];
  if (r) {
    const view = r(s, app);
    // A refusal on a screen that asks nothing, and a lesson's asides below it.
    if (s.issue && !['question', 'placement-question', 'quiz-question'].includes(s.kind)) view.node.append(issue(s));
    const more = asides(s, app);
    if (more) view.node.append(more);
    if (more && s.kind !== 'look-back') {
      const letter = view.letter;
      view.letter = (c) => (letter?.(c) ? true : c === 'b' ? (app.answer({ lookBack: true }), true) : false);
      view.hints = [...(view.hints || []), ['B', t('look back')]];
    }
    return view;
  }
  return onward('unknown', 'Continue', app, h('p', {}, t('This screen (%1) needs a newer OmaLearn.', s.kind)));
}

/**
 * SEL.27: the gravity marks of the course the learner is in, each with a way to take it off, and
 * for the topic picked on the map a way to mark it, when it is the course's own and not learned.
 * The core keeps the marks and refuses a sixth; marked topics pull their lessons forward (SEL.28).
 */
export function gravityMarks(st, graph, picked, app) {
  const current = st.enrolled ? (st.courses || []).find((c) => c.enrolled) : null;
  if (!current) return null;
  const marks = current.gravity || [];
  const title = (id) => (graph.topics.find((x) => x.id === id) || { title: id }).title;
  const topic = picked && graph.topics.find((x) => x.id === picked);
  const markable = topic && (current.topics || []).includes(topic.id) && topic.state !== 'learned' && topic.state !== 'mastered';
  const on = markable && marks.includes(topic.id);
  return h('div', { class: 'gravity' },
    h('p', { class: 'hint' }, t('Want to reach a topic sooner? Pick one of this course you have not learned and mark it, up to 5: the lessons on the way to it come first.')),
    marks.length
      ? h('p', { class: 'row marks' }, t('Wanted sooner:'), marks.flatMap((id) => [' ',
          h('button', { type: 'button', class: 'mark', 'data-topic': id, onclick: () => app.set({ gravity: { topic: id, on: false } }) }, t('%1 · take off', title(id)))]))
      : null,
    markable
      ? h('button', { type: 'button', class: 'pick', onclick: () => app.set({ gravity: { topic: topic.id, on: !on } }) },
          on ? t('Take the mark off %1', topic.title) : t('Want %1 sooner', topic.title))
      : null);
}
