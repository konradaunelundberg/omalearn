// The page's screens (screens version 2), rendered from real runtime screens into a small fake
// DOM: what each screen offers, how a stepped item unfolds, and what the summary and menu say.
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import { loadCore, readPackage, fixture, selectFixture, multistepFixture, sequenceFixture, web } from './node.mjs';
import { Session } from '../public/js/session.js';
import { setTable } from '../public/js/i18n.js';
import { html } from '../public/js/text.js';

// --- A fake DOM, just enough for dom.js, text.js and screens.js ----------------------------

class El {
  constructor(tag) {
    this.tagName = tag.toUpperCase();
    this.children = [];
    this.attrs = {};
    this.listeners = {};
    this.className = '';
    this.html = null;
    this.value = '';
    this.disabled = false;
    this.dataset = {};
  }
  append(...c) { this.html = null; this.children.push(...c); }
  setAttribute(k, v) { this.attrs[k] = String(v); }
  getAttribute(k) { return this.attrs[k] ?? null; }
  removeAttribute(k) { delete this.attrs[k]; }
  addEventListener(type, fn) { (this.listeners[type] ??= []).push(fn); }
  click() { for (const fn of this.listeners.click || []) fn({ preventDefault() {}, stopPropagation() {} }); }
  focus() {}
  querySelectorAll() { return []; }
  get classList() {
    const list = () => this.className.split(/\s+/).filter(Boolean);
    const set = (l) => { this.className = l.join(' '); };
    return {
      add: (c) => set([...new Set([...list(), c])]),
      remove: (c) => set(list().filter((x) => x !== c)),
      toggle: (c, on) => ((on ?? !list().includes(c)) ? set([...new Set([...list(), c])]) : set(list().filter((x) => x !== c))),
      contains: (c) => list().includes(c),
    };
  }
  set innerHTML(v) { this.children = []; this.html = v; }
  set textContent(v) { this.children = [String(v)]; this.html = null; }
  get textContent() {
    if (this.html != null) return this.html.replace(/<[^>]*>/g, '').replace(/&#(\d+);/g, (_, n) => String.fromCharCode(n)).replace(/&quot;/g, '"').replace(/&amp;/g, '&');
    return this.children.map((c) => (c instanceof El ? c.textContent : String(c))).join('');
  }
}

globalThis.document = { createElement: (tag) => new El(tag), documentElement: { lang: 'en' }, querySelectorAll: () => [], head: new El('head') };

/** Every element under `el`, itself first. */
const all = (el) => [el, ...el.children.filter((c) => c instanceof El).flatMap(all)];
const buttons = (view) => all(view.node).filter((e) => e.tagName === 'BUTTON');
const button = (view, text) => buttons(view).find((b) => b.textContent.startsWith(text));
const withClass = (view, cls) => all(view.node).filter((e) => e.classList.contains(cls));

// --- A course with stepped and expression items -------------------------------------------

const core = await loadCore();
const { render, gravityMarks, taskLabel } = await import('../public/js/screens.js');
setTable('en', JSON.parse(readFileSync(join(web, 'public', 'i18n', 'en.json'), 'utf8')));

const pack = core.buildPack({
  'course.yaml': `id: test.steps
version: 1.0.0
title: Steps (test course)
language: en
authors: [OmaLearn tests]
licence: CC0-1.0
topics: [steps]
masteryFloor: []
`,
  'topics/steps.yaml': `title: Steps
prerequisites: []
intro: Some questions come in parts.
knowledgePoints:
  - id: parts
    title: Answer in parts
    explanation: One part at a time.
    items:
      - id: st1
        kind: stepped
        prompt: A box holds 3 red and 4 blue balls.
        parts:
          - {kind: choice, prompt: Which colour is there more of?, options: [Blue, Red], correct: 0}
          - {kind: number, prompt: How many balls in all?, value: 7}
        solution: Blue; 7.
      - id: st2
        kind: stepped
        prompt: A bag holds 2 green and 5 yellow pears.
        parts:
          - {kind: choice, prompt: Which colour is there more of?, options: [Yellow, Green], correct: 0}
          - {kind: number, prompt: How many pears in all?, value: 7}
        solution: Yellow; 7.
      - {id: ex1, kind: expression, prompt: Write twice x plus one., value: 2x+1, solution: 2x+1.}
      - {id: ex2, kind: expression, prompt: Write x times x plus x., value: x^2+x, solution: x^2+x.}
provenance: {draftedBy: human, sources: [], reviewedBy: [tests]}
`,
});

const items = new Map(pack.topics.flatMap((t) => t.knowledgePoints.flatMap((kp) => kp.items)).map((i) => [i.id, i]));

/** The right answer to the question (or part) on screen. */
function right(shown) {
  const item = items.get(shown.id);
  const one = (i, s) => {
    if (i.kind === 'choice') return s.options.indexOf(i.options[i.correct[0] ?? i.correct]);
    if (i.kind === 'number') return String(i.value);
    return i.value ?? i.accept[0];
  };
  return item.kind === 'stepped' ? one(item.parts[shown.part], shown.parts[shown.part]) : one(item, shown);
}

function memoryStore(seed) {
  let record = [];
  let active = null;
  return {
    learner: { seed },
    record: () => record,
    active: async () => active,
    append: async (lines) => { record = record.concat(lines); },
    replace: async (lines) => { record = lines; },
    setActive: async (a) => { active = a; },
  };
}

/** A session whose clock the test moves, and an app object as main.js gives the renderers. */
async function session(seed, course = pack) {
  const box = { t: 100 };
  const s = await Session.open(core, course, memoryStore(seed), () => box.t, () => 0);
  const sent = [];
  const app = {
    now: () => box.t,
    status: s.status,
    answer: (input) => { sent.push(input); }, // the test sends it on, when it wants
    proceed: () => s.proceed(),
    begin: (task) => s.begin(task),
    topicTitle: (id) => id,
  };
  return { s, app, sent, box, view: () => { app.status = s.status; return render(s.screen, app); } };
}

const task = (s, kind) => s.rt.menu(s.clock()).find((t) => t.kind === kind);

test('the diagnostic has "I don\'t know" and Stop; a lesson question has neither', async () => {
  const { s, app, sent, view } = await session(1);
  await s.begin(task(s, 'placement'));
  let v = view();
  assert.equal(s.screen.kind, 'placement-question');
  // PLACE.14, PLACE.33: the diagnostic's own answers.
  assert.ok(button(v, "Don't know") && button(v, 'Stop the test'));
  assert.equal(v.letter('d'), true);
  assert.deepEqual(sent.at(-1), { dontKnow: true });
  while (s.screen.kind === 'placement-question') await s.answer({ dontKnow: true });
  await s.proceed();

  // LES.9, Q41: no "I don't know" in a lesson question, and D does nothing.
  await s.begin(task(s, 'lesson'));
  while (s.screen.kind !== 'question') await s.proceed();
  v = view();
  assert.ok(!button(v, "Don't know"));
  assert.ok(!button(v, 'Open the lesson'), 'only reviews open the lesson (REV.10)');
  assert.equal(v.letter('d'), false);
  assert.equal(app.status.enrolled, true);
  s.close();
});

test('a stepped item unfolds part by part, unmarked until its feedback', async () => {
  const { s, sent, view, box } = await session(2);
  await s.begin(task(s, 'placement'));
  while (s.screen.kind === 'placement-question') await s.answer({ dontKnow: true });
  await s.proceed();
  await s.begin(task(s, 'lesson'));
  for (let guard = 0; guard < 50 && !(s.screen.kind === 'question' && s.screen.item.kind === 'stepped'); guard++) {
    if (s.screen.kind === 'question') {
      box.t += 20 / 86400;
      await s.answer({ answer: right(s.screen.item) });
    } else await s.proceed();
  }
  assert.equal(s.screen.item.kind, 'stepped');
  // CONT.27: the whole prompt, then the part to answer, numbered.
  let v = view();
  assert.match(v.node.textContent, /A (box|bag) holds/);
  assert.match(v.node.textContent, /Part 1/);
  assert.equal(withClass(v, 'parts').length, 0);
  assert.ok(v.digit(right(s.screen.item) + 1), 'the first part is a choice, picked by its number');
  v.primary();
  assert.deepEqual(sent.at(-1), { answer: right(s.screen.item) });
  await s.answer({ answer: right(s.screen.item) });
  // The next part: the first is listed with its answer and no mark.
  assert.equal(s.screen.kind, 'question');
  assert.equal(s.screen.item.part, 1);
  v = view();
  assert.match(v.node.textContent, /Part 2/);
  const [list] = withClass(v, 'parts');
  assert.ok(list);
  assert.equal(list.children.length, 1);
  assert.equal(list.children[0].className, '');
  assert.equal(withClass(v, 'mark').length, 0);
  // Feedback marks each part (CONT.27): here the second is wrong.
  box.t += 20 / 86400;
  await s.answer({ answer: '999' });
  assert.equal(s.screen.kind, 'feedback');
  v = view();
  const marked = withClass(v, 'parts')[0].children.map((li) => li.className);
  assert.deepEqual(marked, ['right', 'wrong']);
  s.close();
});

test('quiz and placement questions never show a part right or wrong, even if one says so', async () => {
  // G-CONT.27, Q43, QUIZ.20, PLACE.2: a screen with `correct` on a part still shows no mark.
  const app = { now: () => 100, answer() {}, proceed() {} };
  const item = { id: 'st1', kind: 'stepped', prompt: 'P', part: 1, parts: [
    { kind: 'choice', prompt: 'A', options: ['x', 'y'], response: 'x', correct: true },
    { kind: 'number', prompt: 'B' },
  ] };
  for (const kind of ['quiz-question', 'placement-question']) {
    const v = render({ kind, number: 1, item, task: { kind: 'quiz', questions: 3, question: 1, deadline: 101 } }, app);
    assert.equal(withClass(v, 'right').length + withClass(v, 'wrong').length + withClass(v, 'mark').length, 0, kind);
    assert.match(v.node.textContent, /You said x/);
    v.stop?.();
  }
});

test('a quiz question has no "I don\'t know", and its timer ends the quiz with an answer', async () => {
  const sent = [];
  const app = { now: () => 100, answer: (i) => sent.push(i), proceed() {} };
  const screen = { kind: 'quiz-question', item: { id: 'x', kind: 'text', prompt: 'Q' }, task: { kind: 'quiz', questions: 3, question: 2, deadline: 99.99 } };
  const v = render(screen, app);
  // QUIZ.19: nothing but the answer.
  assert.deepEqual(buttons(v).map((b) => b.textContent), ['AnswerEnter']);
  assert.equal(v.letter('d'), false);
  // QUIZ.23: at the deadline the page sends an answer, which ends the quiz.
  await new Promise((r) => setTimeout(r, 5));
  assert.deepEqual(sent, [{ answer: '' }]);
  v.stop();
});

test('a review can open its lesson', async () => {
  const { s, sent, view, box } = await session(3);
  await s.begin(task(s, 'placement'));
  while (s.screen.kind === 'placement-question') await s.answer({ dontKnow: true });
  await s.proceed();
  await s.begin(task(s, 'lesson'));
  for (let guard = 0; guard < 80 && s.screen.kind !== 'summary'; guard++) {
    if (s.screen.kind === 'question') {
      box.t += 20 / 86400;
      await s.answer({ answer: right(s.screen.item) });
    } else await s.proceed();
  }
  // XP.10: the summary names the award's band, with the XP.
  let v = view();
  assert.equal(s.screen.passed, true);
  assert.ok(s.screen.band);
  assert.equal(withClass(v, 'band').length, 1);
  assert.match(v.node.textContent, new RegExp(`\\+${s.screen.xp} XP`));
  await s.proceed();
  // XP.4, XP.24, XP.27: the menu shows XP today against the goal, and progress.
  v = view();
  assert.match(v.node.textContent, new RegExp(`${s.status.xp.today}/40`));
  assert.match(v.node.textContent, /100% of the course/);

  let review = null;
  for (let day = 1; day <= 120 && !review; day++) {
    box.t += 1;
    review = task(s, 'review');
  }
  assert.ok(review);
  await s.begin(review);
  while (s.screen.kind !== 'question') await s.proceed();
  v = view();
  // REV.10: "Open the lesson", also on O; REV.9: no "I don't know".
  assert.ok(button(v, 'Open the lesson'));
  assert.ok(!button(v, "Don't know"));
  assert.equal(v.letter('o'), true);
  assert.deepEqual(sent.at(-1), { openLesson: true });
  await s.answer(sent.at(-1));
  assert.equal(s.screen.kind, 'reference');
  v = view();
  assert.match(v.node.textContent, /Answer in parts/);
  assert.ok(button(v, 'Back'));
  await s.proceed();
  assert.equal(s.screen.kind, 'question');
  s.close();
});

test('a lesson opens what it builds on, looks back and takes a flag; the menu reads a learned topic (LES.9, LES.27, LES.28, G-LES.10)', async () => {
  const colours = core.buildPack(readPackage(fixture));
  const bank = new Map(colours.topics.flatMap((t) => t.knowledgePoints.flatMap((kp) => kp.items)).map((i) => [i.id, i]));
  const answerOf = (shown) => {
    const i = bank.get(shown.id);
    if (i.kind === 'choice') return shown.options.indexOf(i.options[i.correct[0] ?? i.correct]);
    return i.kind === 'number' ? String(i.value) : i.value ?? i.accept[0];
  };
  const { s, sent, view, box } = await session(5, colours);
  /** One step of plain study: the menu's best task (a day later if none), right answers, on past the rest. */
  const study = async () => {
    if (s.screen.kind === 'menu') {
      const next = s.rt.menu(s.clock())[0];
      if (next) await s.begin(next);
      else box.t += 1;
    } else if (s.screen.kind === 'placement-question') await s.answer({ dontKnow: true });
    else if (['question', 'quiz-question'].includes(s.screen.kind)) {
      box.t += 20 / 86400;
      await s.answer({ answer: answerOf(s.screen.item) });
    } else await s.proceed();
  };
  for (let n = 0; n < 200 && !(s.screen.kind === 'question' && s.screen.task?.prerequisites?.length); n++) await study();
  assert.equal(s.screen.kind, 'question');
  const question = s.screen;
  const first = question.task.prerequisites[0];

  // LES.27, GRAPH.15: each topic it builds on opens in reference mode, and closes back.
  let v = view();
  assert.match(v.node.textContent, /Builds on:/);
  button(v, first.title).click();
  assert.deepEqual(sent.at(-1), { reference: first.topic });
  await s.answer(sent.at(-1));
  assert.equal(s.screen.kind, 'reference');
  assert.equal(s.screen.topic, first.topic);
  v = view();
  assert.ok(!withClass(v, 'answer-box').length && !button(v, 'Answer'));
  await s.proceed();
  assert.deepEqual(s.screen.item, question.item);

  // LES.9: B looks back; the look-back has no look-back of its own.
  v = view();
  assert.equal(v.letter('b'), true);
  assert.deepEqual(sent.at(-1), { lookBack: true });
  await s.answer(sent.at(-1));
  assert.equal(s.screen.kind, 'look-back');
  v = view();
  assert.match(v.node.textContent, /Looking back/);
  assert.ok(!button(v, 'Look back'));
  await s.proceed();
  assert.deepEqual(s.screen.item, question.item);

  // LES.28: the flag form names what is on screen and sends the learner's words.
  v = view();
  const form = withClass(v, 'flag')[0];
  assert.ok(form);
  all(form).find((e) => e.tagName === 'TEXTAREA').value = 'Too short.';
  button(v, 'Send').click();
  assert.deepEqual(sent.at(-1), { flag: { item: question.flags[0].id, text: 'Too short.' } });
  await s.answer(sent.at(-1));
  assert.deepEqual(JSON.parse(s.store.record().at(-1)), { type: 'flag', item: question.flags[0].id, text: 'Too short.', at: JSON.parse(s.store.record().at(-1)).at });
  assert.match(view().node.textContent, /The authors will read it/);
  assert.deepEqual(s.screen.item, question.item);

  // G-LES.10: once learned, the topic is read from the menu.
  for (let n = 0; n < 50 && s.screen.kind !== 'menu'; n++) await study();
  v = view();
  button(v, question.task.title).click();
  assert.deepEqual(sent.at(-1), { reference: question.task.topic });
  await s.answer(sent.at(-1));
  assert.equal(s.screen.kind, 'reference');
  await s.proceed();
  assert.equal(s.screen.kind, 'menu');
  s.close();
});

test('a select question has a drop-down in each blank; a wrong answer shows its note (CONT.41, CONT.42)', async () => {
  const selectPack = core.buildPack(readPackage(selectFixture));
  const bank = new Map(selectPack.topics.flatMap((t) => t.knowledgePoints.flatMap((kp) => kp.items)).map((i) => [i.id, i]));
  // The blanks show as their numbers wherever the prompt is text.
  assert.match(html('Red and [[1]] make [[2]].', true), /<span class="blank" data-blank="1">\(1\)<\/span>.*data-blank="2"/);
  const { s, sent, view, box } = await session(3, selectPack);
  await s.begin(task(s, 'placement'));
  while (s.screen.kind === 'placement-question') await s.answer({ dontKnow: true });
  await s.proceed();
  await s.begin(task(s, 'lesson'));
  while (s.screen.kind !== 'question') await s.proceed();
  const shown = s.screen.item;
  assert.equal(shown.kind, 'select');
  const item = bank.get(shown.id);
  let v = view();
  const boxes = all(v.node).filter((e) => e.tagName === 'SELECT' && e.classList.contains('blank')); // not the flag form's
  assert.equal(boxes.length, item.blanks.length);
  assert.equal(v.hints[0][0], '1-9');
  // Nothing goes until every blank has an option; digits fill the blanks in turn.
  v.primary();
  assert.equal(sent.length, 0);
  const wrong = item.blanks.map((b, k) => shown.blanks[k].options.findIndex((o) => o !== b.options[b.correct]));
  for (const i of wrong) assert.ok(v.digit(i + 1));
  v.primary();
  assert.deepEqual(sent.at(-1), { answer: wrong });
  box.t += 20 / 86400;
  await s.answer({ answer: wrong });
  assert.equal(s.screen.kind, 'feedback');
  assert.equal(s.screen.correct, false);
  assert.ok(s.screen.misconception);
  v = view();
  const [note] = withClass(v, 'misconception');
  assert.ok(note, 'the note is shown');
  assert.match(note.textContent, /About your answer/);
  assert.ok(note.textContent.includes(s.screen.misconception));
  s.close();
});

test('a blown-off task says it cost XP', () => {
  // XP.14, XP.17
  const app = { now: () => 100, proceed() {} };
  const v = render({ kind: 'summary', passed: false, xp: -3, band: 'penalty', blownOff: true, task: { kind: 'lesson', title: 'Steps' } }, app);
  assert.match(v.node.textContent, /-3 XP/);
  assert.match(v.node.textContent, /XP penalty/);
  assert.match(v.node.textContent, /rushed/);
});

test('the menu sets the daily goal and shows the league, or the way back in (XP.24, XP.29, XP.31)', async () => {
  const { s, app, view } = await session(3);
  await s.begin(task(s, 'placement'));
  while (s.screen.kind === 'placement-question') await s.answer({ dontKnow: true });
  await s.proceed();
  const sent = [];
  app.set = (input) => { sent.push(input); return s.set(input); };
  let v = view();
  // XP.24: the goal field sends what is typed; the core decides.
  const form = withClass(v, 'goal')[0];
  const field = all(form).find((e) => e.tagName === 'INPUT');
  field.value = '25';
  for (const fn of form.listeners.submit) fn({ preventDefault() {} });
  assert.deepEqual(sent[0], { goal: 25 });
  await new Promise((r) => setImmediate(r));
  assert.equal(s.status.xp.goal, 25);
  // XP.31: the learner's line on this week's leaderboard; XP.29: leaving and coming back.
  v = view();
  assert.match(withClass(v, 'leaderboard')[0].textContent, /You/);
  button(v, 'Leave leagues').click();
  await new Promise((r) => setImmediate(r));
  v = view();
  assert.equal(withClass(v, 'leaderboard').length, 0);
  assert.match(v.node.textContent, /tier 1 kept/);
  button(v, 'Join leagues').click();
  assert.deepEqual(sent.at(-1), { leagues: true });
  s.close();
});

test('multistep runs, optional and required; a required one not passed comes back from the start (CONT.43, CONT.44, CONT.46, CONT.49, CONT.52)', async () => {
  const course = core.buildPack(readPackage(multistepFixture));
  const { s, sent, view, box } = await session(7, course);
  // Every question of the fixture says its answer: "Type 21." or "Pick Yes.".
  const word = (shown) => shown.prompt.split(' ')[1].slice(0, -1);
  const answer = (shown, ok = true) => {
    if (shown.kind === 'choice') return shown.options.findIndex((o) => (o === word(shown)) === ok);
    return ok ? word(shown) : '999';
  };
  /** Plays the open task to its summary, wrong on the questions (from 0) listed. */
  async function play(misses = []) {
    let asked = 0;
    for (let guard = 0; guard < 200 && s.screen.kind !== 'summary'; guard++) {
      if (['question', 'quiz-question'].includes(s.screen.kind)) {
        box.t += 20 / 86400;
        await s.answer({ answer: answer(s.screen.item, !misses.includes(asked++)) });
      } else await s.proceed();
    }
    assert.equal(s.screen.kind, 'summary');
  }
  /** Takes lessons, reviews and quizzes, a day at a time, until a multistep is on the menu. */
  async function untilMultistep() {
    for (let guard = 0; guard < 80; guard++) {
      const menu = s.rt.menu(s.clock());
      const offer = menu.find((t) => t.kind === 'multistep');
      if (offer) return offer;
      const next = menu.find((t) => ['lesson', 'review', 'quiz'].includes(t.kind));
      if (next) {
        await s.begin(next);
        await play();
        await s.proceed();
      } else box.t += 1;
    }
    assert.fail('no multistep came');
  }
  /** Runs the multistep offered, checking what each screen shows; returns the summary's view. */
  async function run(offer, misses) {
    // CONT.43, CONT.49: on the menu, its kind and title, its length and XP.
    let v = view();
    const entry = buttons(v).find((b) => b.textContent.includes(offer.title));
    assert.ok(entry, 'the multistep is on the menu');
    assert.match(entry.textContent, offer.required ? /Required multistep task/ : /^\d?Multistep task/);
    assert.match(entry.textContent, new RegExp(`${offer.questions} questions · ${offer.xp} XP`));
    await s.begin(offer);
    // CONT.44: its situation first, then the questions in order, the situation above each.
    assert.equal(s.screen.kind, 'multistep-context');
    v = view();
    assert.match(v.node.textContent, /The situation/);
    assert.ok(v.node.textContent.includes(s.screen.context));
    assert.ok(button(v, 'Begin'));
    const context = s.screen.context;
    await s.proceed();
    let asked = 0;
    while (s.screen.kind !== 'summary') {
      if (s.screen.kind === 'question') {
        v = view();
        assert.equal(s.screen.task.kind, 'multistep');
        assert.match(v.node.textContent, new RegExp(`Question ${asked + 1} of ${offer.questions}`));
        assert.ok(withClass(v, 'context')[0]?.textContent.includes(context), 'the situation is above the question');
        assert.ok(button(v, 'Open the lesson'));
        assert.ok(!button(v, "Don't know"));
        if (asked === 0) {
          // CONT.44, REV.10: the linked topic's lesson can be read; back to the same question.
          assert.equal(v.letter('o'), true);
          assert.deepEqual(sent.at(-1), { openLesson: true });
          await s.answer(sent.at(-1));
          assert.equal(s.screen.kind, 'reference');
          await s.proceed();
          assert.equal(s.screen.kind, 'question');
        }
        box.t += 20 / 86400;
        await s.answer({ answer: answer(s.screen.item, !misses.includes(asked++)) });
        assert.equal(s.screen.kind, 'feedback');
        assert.match(view().node.textContent, /Solution/);
      } else await s.proceed();
    }
    assert.equal(asked, offer.questions); // CONT.44: every question is asked
    return view();
  }

  await s.begin(task(s, 'placement'));
  while (s.screen.kind === 'placement-question') await s.answer({ dontKnow: true });
  await s.proceed();

  // An optional multistep, failed: done all the same (CONT.46), with no note that it comes back.
  let offer = await untilMultistep();
  assert.equal(offer.id, 'warmup');
  let v = await run(offer, [1]);
  assert.equal(s.screen.passed, false);
  assert.match(v.node.textContent, /Not passed yet/);
  assert.doesNotMatch(v.node.textContent, /take it again later|comes back soon/);
  await s.proceed();

  // The required one, failed: it says it comes back, and does, from its first question (CONT.52).
  offer = await untilMultistep();
  assert.equal(offer.id, 'final');
  assert.equal(offer.required, true);
  v = await run(offer, [1, 2]);
  assert.equal(s.screen.passed, false);
  assert.match(v.node.textContent, /You can take it again later, from the start\./);
  await s.proceed();
  assert.equal(s.status.complete, false);

  offer = await untilMultistep();
  assert.equal(offer.id, 'final');
  assert.ok(!offer.answered);
  v = await run(offer, []);
  assert.equal(s.screen.passed, true);
  assert.doesNotMatch(v.node.textContent, /take it again later/);
  await s.proceed();
  assert.equal(s.status.complete, true); // CONT.49, GRAPH.37
  assert.ok(!s.rt.menu(s.clock()).some((t) => t.kind === 'multistep'));
  s.close();
});

test('the menu lists the courses of a package, chooses one and switches holistic mode (GRAPH.37, GRAPH.38, GRAPH.40)', async () => {
  const sequence = core.buildPack(readPackage(sequenceFixture));
  const { s, app, view } = await session(3, sequence);
  const sent = [];
  app.set = (input) => { sent.push(input); return s.set(input); };
  let v = view();
  const row = (id) => all(withClass(v, 'courses')[0]).find((e) => e.attrs['data-course'] === id);
  // GRAPH.38: every course is listed before enrolling; a promotion-only one has no way in.
  assert.match(row('test.sequence.three').textContent, /reached by finishing the one before/);
  assert.equal(all(row('test.sequence.three')).filter((e) => e.tagName === 'BUTTON').length, 0);
  all(row('test.sequence.two')).find((e) => e.tagName === 'BUTTON').click();
  assert.deepEqual(sent.at(-1), { course: 'test.sequence.two' });
  await new Promise((r) => setImmediate(r));
  assert.equal(s.status.courses.find((c) => c.enrolled).id, 'test.sequence.two');
  // A promotion-only course is refused by the core.
  assert.ok((await s.set({ course: 'test.sequence.three' })).issue);
  // GRAPH.40: the holistic switch of the course the learner is in.
  v = view();
  const box = all(withClass(v, 'holistic')[0]).find((e) => e.tagName === 'INPUT');
  for (const fn of box.listeners.change) fn({ target: { checked: true } });
  assert.deepEqual(sent.at(-1), { holistic: true });
  await new Promise((r) => setImmediate(r));
  assert.equal(s.status.courses.find((c) => c.enrolled).holistic, true);
  assert.ok('checked' in all(withClass(view(), 'holistic')[0]).find((e) => e.tagName === 'INPUT').attrs);
  s.close();
  // GRAPH.37: a summary after a promotion names the course the learner is in now.
  const summary = render({ kind: 'summary', passed: true, xp: 5, task: { kind: 'lesson', title: 'Twos' }, promoted: { id: 'test.sequence.three', title: 'Typing fours' } }, { now: () => 100, proceed() {} });
  assert.match(summary.node.textContent, /Course finished\. You are now in Typing fours\./);
});

test('the courses have a test-prep switch, and an early review says so (SEL.29, SEL.30)', async () => {
  const sequence = core.buildPack(readPackage(sequenceFixture));
  const { s, app, view } = await session(3, sequence);
  const sent = [];
  app.set = (input) => { sent.push(input); return s.set(input); };
  await s.set({ course: 'test.sequence.two' });
  const row = (id) => all(withClass(view(), 'courses')[0]).find((e) => e.attrs['data-course'] === id);
  // SEL.29: a switch on each course the learner could choose; none on a promotion-only one.
  assert.equal(all(row('test.sequence.three')).filter((e) => e.tagName === 'INPUT').length, 0);
  const box = all(row('test.sequence.two')).find((e) => e.tagName === 'INPUT');
  for (const fn of box.listeners.change) fn({ target: { checked: true } });
  assert.deepEqual(sent.at(-1), { testPrep: { course: 'test.sequence.two', on: true } });
  await new Promise((r) => setImmediate(r));
  assert.equal(s.status.courses.find((c) => c.enrolled).testPrep, true);
  assert.ok('checked' in all(row('test.sequence.two')).find((e) => e.tagName === 'INPUT').attrs);
  // The core refuses a promotion-only course.
  assert.ok((await s.set({ testPrep: { course: 'test.sequence.three', on: true } })).issue);
  s.close();
  // SEL.30: an early review is marked early on the menu.
  assert.deepEqual(taskLabel({ kind: 'review', early: true, topicTitle: 'Twos' }), ['Early review', 'Twos']);
  assert.deepEqual(taskLabel({ kind: 'review', topicTitle: 'Twos' }), ['Review', 'Twos']);
});

test('the course row asks for a clean slate and confirms it first (PLACE.38, PLACE.5)', async () => {
  const { s, app, view } = await session(3);
  const sent = [];
  app.set = (input) => { sent.push(input); return s.set(input); };
  // Enrol: the first diagnostic, "I don't know" throughout.
  await s.begin(task(s, 'placement'));
  while (s.screen.kind === 'placement-question') await s.answer({ dontKnow: true });
  await s.proceed();
  assert.equal(s.status.placing, false);
  const hidden = (e) => 'hidden' in e.attrs;
  const v = view();
  const ask = withClass(v, 'clean-slate')[0];
  const confirm = withClass(v, 'clean-slate-confirm')[0];
  assert.ok(ask && !hidden(ask));
  assert.ok(confirm && hidden(confirm));
  // Asking shows the confirmation; cancelling hides it and sends nothing.
  ask.click();
  assert.ok(!hidden(confirm) && hidden(ask));
  withClass(v, 'clean-slate-no')[0].click();
  assert.ok(hidden(confirm) && !hidden(ask));
  assert.deepEqual(sent, []);
  // PLACE.38, PLACE.5: confirming asks the core, and the first diagnostic is owed again.
  ask.click();
  withClass(v, 'clean-slate-yes')[0].click();
  assert.deepEqual(sent, [{ cleanSlate: true }]);
  await new Promise((r) => setImmediate(r));
  assert.equal(s.status.placing, true);
  assert.equal(s.status.learned, 0);
  const placement = task(s, 'placement');
  assert.ok(placement && !placement.refresher);
  s.close();
});

test('the course row has a final-exam switch, and exams show on the menu (QUIZ.39, QUIZ.40, QUIZ.43, QUIZ.45, SEL.31)', async () => {
  const sequence = core.buildPack(readPackage(sequenceFixture));
  const { s, app, view } = await session(3, sequence);
  const sent = [];
  app.set = (input) => { sent.push(input); return s.set(input); };
  await s.set({ course: 'test.sequence.two' });
  // QUIZ.39: off until the learner switches it on, on the row of the course they are in only.
  const row = (id) => all(withClass(view(), 'courses')[0]).find((e) => e.attrs['data-course'] === id);
  assert.equal(all(row('test.sequence.two')).filter((e) => e.className === 'final-exam').length, 1);
  assert.equal(all(row('test.sequence')).filter((e) => e.className === 'final-exam').length, 0);
  assert.equal(s.status.courses.find((c) => c.enrolled).exams.final, false);
  const box = all(all(row('test.sequence.two')).find((e) => e.className === 'final-exam')).find((e) => e.tagName === 'INPUT');
  for (const fn of box.listeners.change) fn({ target: { checked: true } });
  assert.deepEqual(sent.at(-1), { exams: { course: 'test.sequence.two', final: true } });
  await new Promise((r) => setImmediate(r));
  assert.equal(s.status.courses.find((c) => c.enrolled).exams.final, true);
  // QUIZ.39: a marker outside the course is refused by the core.
  assert.ok((await s.set({ exams: { course: 'test.sequence.two', midterms: [1.5] } })).issue);
  s.close();
  // QUIZ.40, QUIZ.45: exams and their retakes are named on the menu.
  assert.deepEqual(taskLabel({ kind: 'exam', exam: 'midterm', questions: 3 }), ['Midterm exam', '3 questions']);
  assert.deepEqual(taskLabel({ kind: 'exam', exam: 'final', retake: true, questions: 1 }), ['Final exam retake', '1 question']);
  // QUIZ.43: one outside its window cannot be started from the menu.
  const menu = render({ kind: 'menu', tasks: [{ kind: 'exam', exam: 'final', questions: 2, minutes: 4, xp: 3, startable: false, window: { from: 20000, until: 20006 } }] },
    { begin() { throw new Error('began'); }, status: { enrolled: true, courses: [] } });
  const button = all(menu.node).find((e) => e.className === 'task');
  assert.ok('disabled' in button.attrs);
  assert.match(button.textContent, /can be started from/);
  assert.equal(menu.primary(), false);
});

test('the map marks topics of the course the learner is in to want them sooner, at most 5 (SEL.27)', async () => {
  const sequence = core.buildPack(readPackage(sequenceFixture));
  const { s } = await session(3, sequence);
  const sent = [];
  const app = { set: (input) => { sent.push(input); return s.set(input); } };
  await s.set({ course: 'test.sequence.two' });
  const panel = (picked) => ({ node: gravityMarks(s.status, s.graph(), picked, app) });
  // SEL.27: a topic of the course, not learned, can be marked from the map.
  let v = panel('threes');
  assert.match(v.node.textContent, /up to 5/);
  assert.equal(withClass(v, 'mark').length, 0);
  withClass(v, 'pick')[0].click();
  assert.deepEqual(sent.at(-1), { gravity: { topic: 'threes', on: true } });
  await new Promise((r) => setImmediate(r));
  assert.deepEqual(s.status.courses.find((c) => c.enrolled).gravity, ['threes']);
  // The mark is listed with a way to take it off; the picked topic offers the same.
  v = panel('threes');
  assert.equal(withClass(v, 'mark')[0].attrs['data-topic'], 'threes');
  assert.match(withClass(v, 'pick')[0].textContent, /Take the mark off/);
  // A topic of another course cannot be marked here, and the core refuses it.
  assert.equal(withClass(panel('zeros'), 'pick').length, 0);
  assert.ok((await s.set({ gravity: { topic: 'zeros', on: true } })).issue);
  withClass(panel(null), 'mark')[0].click();
  assert.deepEqual(sent.at(-1), { gravity: { topic: 'threes', on: false } });
  await new Promise((r) => setImmediate(r));
  assert.deepEqual(s.status.courses.find((c) => c.enrolled).gravity, []);
  s.close();
});

test('a practice test shows on the menu, runs as a quiz and estimates a score in place of progress (QUIZ.48-50)', () => {
  // QUIZ.48: named on the menu, timed and priced like a quiz.
  assert.deepEqual(taskLabel({ kind: 'practice', questions: 4 }), ['Practice test', '4 questions']);
  const app = { begin() {}, status: { enrolled: true, courses: [], progress: 0.5, estimate: null } };
  let menu = render({ kind: 'menu', tasks: [{ kind: 'practice', title: 'Practice test', questions: 4, minutes: 8, xp: 6 }] }, app);
  assert.match(all(menu.node).find((e) => e.className === 'task').textContent, /8 min/);
  // QUIZ.50: before the first test, no estimate yet, in place of the progress share.
  assert.match(menu.node.textContent, /No estimate yet/);
  assert.doesNotMatch(menu.node.textContent, /of the course/);
  menu = render({ kind: 'menu', tasks: [] }, { ...app, status: { ...app.status, estimate: 650 } });
  assert.match(menu.node.textContent, /650 estimated score/);
  menu = render({ kind: 'menu', tasks: [] }, { ...app, status: { enrolled: true, courses: [], progress: 0.5 } });
  assert.match(menu.node.textContent, /50% of the course/);
  // QUIZ.49, QUIZ.50: its screens are a quiz's; the summary gives the estimate.
  const summary = render({ kind: 'summary', passed: true, xp: 6, band: 'full', right: 4, score: 1, timeUp: false, questions: [],
    practice: true, estimate: 800, task: { kind: 'quiz', practice: true, question: 4, questions: 4 } }, { proceed() {} });
  assert.match(summary.node.textContent, /Practice test/);
  assert.match(withClass(summary, 'estimate')[0].textContent, /800 estimated score/);
});
