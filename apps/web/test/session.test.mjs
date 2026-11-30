// A whole study session on the fixture course, through the same Session the page uses:
// placement, a lesson with a miss, a review days later, a quiz, a self-rated answer; then
// the record replays to the same learner.
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { loadCore, readPackage, fixture } from './node.mjs';
import { Session } from '../public/js/session.js';

const core = await loadCore();
const pack = core.buildPack(readPackage(fixture));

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

const items = new Map(pack.topics.flatMap((t) => t.knowledgePoints.flatMap((kp) => kp.items)).map((i) => [i.id, i]));

/** The right (or a wrong) answer to the item on screen, as the page would send it. */
function input(screen, right, confidence = 'sure') {
  const shown = screen.item;
  const i = items.get(shown.id);
  let answer;
  if (i.kind === 'choice') {
    const want = i.options[i.correct[0]];
    answer = shown.options.findIndex((o) => (o === want) === right);
  } else if (i.kind === 'text') answer = right ? i.accept[0] : 'no idea';
  else if (i.kind === 'number') answer = right ? String(i.value) : '999';
  else answer = right ? i.answer : 'something';
  return screen.kind === 'placement-question' ? { answer } : { answer, confidence };
}

const task = (s, kind, topic) => s.rt.menu(s.clock()).find((t) => t.kind === kind && (!topic || t.topic === topic));

/** Plays the open task to its summary; misses the questions whose numbers are listed. */
async function finish(s, misses = [], seen = new Set()) {
  let asked = 0;
  for (let guard = 0; guard < 100 && s.screen.kind !== 'summary'; guard++) {
    const k = s.screen.kind;
    seen.add(k);
    if (k === 'question' || k === 'quiz-question') {
      s.time += 20 / 86400;
      await s.answer(input(s.screen, !misses.includes(asked++)));
    } else if (k === 'selfrate') await s.answer({ rating: 'good' });
    else if (k === 'feedback') {
      assert.ok(s.screen.solution, 'feedback always shows the solution');
      seen.add(s.screen.correct ? 'right' : 'miss');
      await s.proceed();
    } else await s.proceed();
  }
  assert.equal(s.screen.kind, 'summary');
  return seen;
}

async function open(store, t) {
  const box = { t };
  const s = await Session.open(core, pack, store, () => box.t);
  Object.defineProperty(s, 'time', { get: () => box.t, set: (v) => { box.t = v; } });
  return s;
}

test('a whole session, and its record replays to the same learner', async () => {
  const store = memoryStore(11);
  const s = await open(store, 100);
  assert.equal(s.screen.kind, 'menu');
  assert.deepEqual(s.screen.tasks.map((t) => t.kind), ['placement', 'start']);

  // Placement: knows nothing, says so.
  await s.begin(task(s, 'placement'));
  assert.equal(s.screen.kind, 'placement-question');
  while (s.screen.kind === 'placement-question') await s.answer({ dontKnow: true });
  assert.equal(s.screen.kind, 'placed');
  assert.equal(s.screen.learned, 0);
  await s.proceed();
  assert.equal(s.screen.kind, 'menu');

  // A lesson with a miss.
  await s.begin(task(s, 'lesson', 'primaries'));
  assert.equal(s.screen.kind, 'lesson-intro');
  const seen = await finish(s, [0]);
  assert.ok(seen.has('example') && seen.has('miss') && seen.has('right'));
  assert.equal(s.screen.passed, true);
  await s.proceed();
  assert.equal(s.status.topics.find((t) => t.id === 'primaries').state, 'learned');

  // An unreadable answer is not marked.
  await s.begin(task(s, 'lesson', 'secondaries'));
  while (s.screen.kind !== 'question') await s.proceed();
  const before = store.record().length;
  const again = await s.answer({ answer: 7, confidence: 'sure' });
  assert.ok(again.issue);
  assert.equal(store.record().length, before);
  await finish(s);
  await s.proceed();

  // A review, days later.
  let review = null;
  for (let day = 1; day <= 120 && !review; day++) {
    s.time = 100 + day;
    review = task(s, 'review');
  }
  assert.ok(review, 'a review comes due');
  await s.begin(review);
  assert.equal(s.screen.kind, 'question');
  assert.equal(s.screen.task.kind, 'review');
  await finish(s);
  await s.proceed();

  // A quiz: no feedback until the summary.
  const quiz = task(s, 'quiz');
  assert.ok(quiz, 'a quiz is offered');
  await s.begin(quiz);
  assert.equal(s.screen.kind, 'quiz-question');
  assert.ok(s.screen.task.deadline > s.time);
  const quizSeen = await finish(s, [0]);
  assert.ok(!quizSeen.has('feedback'));
  assert.ok(s.screen.questions.length >= 2);
  assert.ok(s.screen.questions.every((q) => q.solution));
  await s.proceed();

  // Self-rated answers in the mixing lesson.
  await s.begin(task(s, 'lesson', 'mixing'));
  const mixSeen = await finish(s);
  assert.ok(mixSeen.has('selfrate'));
  await s.proceed();

  // The record replays to the same learner, from the stored lines alone.
  const live = s.rt.status(s.time);
  const lines = store.record();
  assert.match(lines[0], /"record":"omalearn"/);
  for (const l of lines) JSON.parse(l);
  const other = await open({ ...memoryStore(999), record: () => lines }, s.time);
  assert.deepEqual(other.rt.status(s.time), live);
  assert.deepEqual(other.rt.menu(s.time), s.rt.menu(s.time));

  // Export and import round-trip; a bad record is refused and the old one kept.
  const text = s.exportRecord();
  await assert.rejects(s.importRecord('{"record":"omalearn","version":99}\n'));
  assert.equal(store.record().length, lines.length);
  await s.importRecord(text);
  assert.deepEqual(s.rt.status(s.time), live);
  s.close();
  other.close();
});

test('an open task survives a reload', async () => {
  const store = memoryStore(3);
  const s = await open(store, 100);
  await s.begin(task(s, 'start'));
  await s.begin(task(s, 'lesson', 'primaries'));
  await s.proceed();
  const shown = s.screen;
  s.close();
  const back = await open(store, 100.01);
  assert.equal(back.screen.kind, shown.kind);
  assert.deepEqual(back.screen.task, shown.task);
  back.close();
});

test('a course that does not load says why', () => {
  assert.throws(() => new core.Runtime({ format: 1 }), (e) => e.type === 'course');
  assert.throws(() => core.buildPack({ 'course.yaml': 'id: x\n' }), (e) => e.issues.some((i) => /version/.test(i.text)));
});
