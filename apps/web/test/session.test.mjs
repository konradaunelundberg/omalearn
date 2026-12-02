// A whole study session on the fixture course, through the same Session the page uses:
// placement, a lesson with a miss, a review days later, a lesson whose self-rated items are never
// asked (CONT.38); then the record replays to the same learner. (The fixture course is too small
// for a quiz, QUIZ.6.)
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
function input(screen, right) {
  const shown = screen.item;
  const i = items.get(shown.id);
  let answer;
  if (i.kind === 'choice') {
    const want = i.options[i.correct[0]];
    answer = shown.options.findIndex((o) => (o === want) === right);
  } else if (i.kind === 'text') answer = right ? i.accept[0] : 'no idea';
  else if (i.kind === 'number') answer = right ? String(i.value) : '999';
  else throw new Error(`an item of kind ${i.kind} was served (CONT.38)`);
  return { answer };
}

const task = (s, kind, topic) => s.rt.menu(s.clock()).find((t) => t.kind === kind && (!topic || t.topic === topic));

/** The task, waiting a day at a time for it (SEL.7: not on the day a prerequisite's lesson passed). */
function awaitTask(s, kind, topic) {
  let t = task(s, kind, topic);
  for (let day = 0; day < 3 && !t; day++) {
    s.time += 1;
    t = task(s, kind, topic);
  }
  return t;
}

/** PLACE.5: the first diagnostic, answered "I don't know" throughout (PLACE.14). */
async function place(s) {
  await s.begin(task(s, 'placement'));
  while (s.screen.kind === 'placement-question') await s.answer({ dontKnow: true });
  assert.equal(s.screen.kind, 'placed');
  await s.proceed();
}

/** Plays the open task to its summary; misses the questions whose numbers are listed. */
async function finish(s, misses = [], seen = new Set()) {
  let asked = 0;
  for (let guard = 0; guard < 100 && s.screen.kind !== 'summary'; guard++) {
    const k = s.screen.kind;
    seen.add(k);
    if (k === 'question' || k === 'quiz-question') {
      s.time += 20 / 86400;
      await s.answer(input(s.screen, !misses.includes(asked++)));
    } else if (k === 'feedback') {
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
  assert.deepEqual(s.screen.tasks.map((t) => t.kind), ['placement']);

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

  // A review, days later.
  let review = null;
  for (let day = 1; day <= 120 && !review; day++) {
    s.time += 1;
    review = task(s, 'review');
  }
  assert.ok(review, 'a review comes due');
  await s.begin(review);
  assert.equal(s.screen.kind, 'question');
  assert.equal(s.screen.task.kind, 'review');
  await finish(s);
  await s.proceed();

  // An unreadable answer is not marked.
  await s.begin(awaitTask(s, 'lesson', 'secondaries'));
  while (s.screen.kind !== 'question') await s.proceed();
  const before = store.record().length;
  const again = await s.answer({ answer: 7 });
  assert.ok(again.issue);
  assert.equal(store.record().length, before);
  await finish(s);
  await s.proceed();

  // CONT.38: the mixing lesson asks only m3, never the self-rated m1 and m2.
  await s.begin(awaitTask(s, 'lesson', 'mixing'));
  const mixSeen = await finish(s);
  assert.ok(!mixSeen.has('selfrate'));
  await s.proceed();
  const mixAsked = store.record().map((l) => JSON.parse(l)).filter((e) => e.type === 'asked' && e.topic === 'mixing');
  assert.ok(mixAsked.length > 0);
  assert.ok(mixAsked.every((e) => e.item === 'm3'));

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
  await place(s);
  await s.begin(task(s, 'lesson', 'primaries'));
  await s.proceed();
  const shown = s.screen;
  s.close();
  const back = await open(store, 100.01);
  assert.equal(back.screen.kind, shown.kind);
  assert.deepEqual(back.screen.task, shown.task);
  back.close();
});

test('status counts XP in the learner\'s local days, and shows goal, pace, completion and progress', async () => {
  const store = memoryStore(5);
  // The lesson is done just after midnight UTC on day 100.
  const s = await open(store, 100);
  await place(s);
  await s.begin(task(s, 'lesson', 'primaries'));
  await finish(s);
  await s.proceed();
  const later = s.time + 0.55;
  const utc = s.rt.status(later, 0);
  const east = s.rt.status(later, 0.5);
  // XP.22: 0.55 days on it is still day 100 in UTC, so the lesson's XP is today's; half a day
  // ahead of UTC the learner's day 100 has ended, and today has none yet.
  assert.ok(utc.xp.today > 0);
  assert.equal(east.xp.today, 0);
  // XP.24: the daily goal is 40 until set; XP.25-27: pace, completion and progress are there.
  assert.equal(utc.xp.goal, 40);
  assert.equal(typeof utc.pace, 'number');
  assert.ok('completion' in utc);
  assert.ok(utc.progress > 0 && utc.progress <= 1);
  // The page passes its offset to status and replay (Session.offset).
  const shifted = await Session.open(core, pack, { ...memoryStore(5), record: () => store.record() }, () => later, () => 0.5);
  assert.deepEqual(shifted.status, east);
  shifted.refresh();
  assert.deepEqual(shifted.status, east);
  shifted.close();
  s.close();
});

test('the daily goal and leagues are settings kept in the record (XP.24, XP.29)', async () => {
  const store = memoryStore(5);
  const s = await open(store, 100);
  await place(s);
  // XP.24: a refused goal records nothing and comes back with an issue.
  const before = store.record().length;
  assert.ok((await s.set({ goal: 0 })).issue);
  assert.equal(store.record().length, before);
  assert.equal((await s.set({ goal: 25 })).xp.goal, 25);
  // XP.29: opted out, there is no leaderboard and the tier is kept.
  assert.deepEqual((await s.set({ leagues: false })).league, { takingPart: false, tier: 1 });
  const again = await Session.open(core, pack, { ...memoryStore(5), record: () => store.record() }, () => 100);
  assert.equal(again.status.xp.goal, 25);
  assert.equal(again.status.league.takingPart, false);
  again.close();
  s.close();
});

test('a course that does not load says why', () => {
  assert.throws(() => new core.Runtime({ format: 1 }), (e) => e.type === 'course');
  assert.throws(() => core.buildPack({ 'course.yaml': 'id: x\n' }), (e) => e.issues.some((i) => /version/.test(i.text)));
});
