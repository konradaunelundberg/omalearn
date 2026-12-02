// The learner's other courses (REP.7, SEL.8; gap G-REP.11) and the knowledge profile's shading
// (REP.27), through the same Session the page uses: a learner of the rectangles course studies
// the colours course, and the rectangles review that comes due is offered, run and recorded in
// its own course.
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { loadCore, readPackage, fixture, contrastFixture } from './node.mjs';
import { Session } from '../public/js/session.js';
import { taskLabel } from '../public/js/screens.js';

const core = await loadCore();
const colours = core.buildPack(readPackage(fixture));
const rectangles = core.buildPack(readPackage(contrastFixture));

const items = new Map([colours, rectangles].flatMap((p) => p.topics.flatMap((t) => t.knowledgePoints.flatMap((kp) => kp.items))).map((i) => [i.id, i]));

function input(screen) {
  const shown = screen.item;
  const i = items.get(shown.id);
  if (i.kind === 'choice') return { answer: shown.options.indexOf(i.options[i.correct[0]]) };
  if (i.kind === 'text') return { answer: i.accept[0] };
  if (i.kind === 'number') return { answer: String(i.value) };
  if (i.kind === 'select') return { answer: i.blanks.map((b, k) => shown.blanks[k].options.indexOf(b.options[b.correct])) };
  throw new Error(`an item of kind ${i.kind} was served (CONT.38)`);
}

/** The learner's storage: every course's record, as store.js keeps them. */
function memoryStores() {
  const records = {};
  const packs = {};
  return {
    records,
    packs,
    store(id, seed) {
      records[id] ??= [];
      let active = null;
      return {
        learner: { seed },
        record: () => records[id],
        active: async () => active,
        append: async (lines) => { records[id] = records[id].concat(lines); },
        replace: async (lines) => { records[id] = lines; },
        setActive: async (a) => { active = a; },
        others: async () => Object.keys(records).filter((k) => k !== id).sort()
          .map((k) => ({ course: k, pack: packs[k] ?? null, record: records[k] })),
        appendOther: async (other, lines) => { records[other] = (records[other] || []).concat(lines); },
      };
    },
  };
}

async function open(pack, store, box) {
  return Session.open(core, pack, store, () => box.t);
}

const task = (s, box, pred) => s.rt.menu(box.t).find(pred);

async function play(s) {
  for (let guard = 0; guard < 100 && s.screen.kind !== 'summary'; guard++) {
    if (s.screen.kind === 'question') await s.answer(input(s.screen));
    else await s.proceed();
  }
  assert.equal(s.screen.kind, 'summary');
  await s.proceed();
}

async function place(s, box) {
  await s.begin(task(s, box, (t) => t.kind === 'placement'));
  while (s.screen.kind === 'placement-question') await s.answer({ dontKnow: true });
  await s.proceed();
  assert.equal(s.screen.kind, 'menu');
}

async function learn(s, box, topic) {
  let t = null;
  for (let day = 0; day < 3 && !t; day++) {
    t = task(s, box, (x) => x.kind === 'lesson' && x.topic === topic);
    if (!t) box.t += 1;
  }
  assert.ok(t, `a lesson on ${topic}`);
  await s.begin(t);
  await play(s);
}

test('another course\'s due review is offered here and recorded in its own course (REP.7, SEL.8)', async () => {
  const mem = memoryStores();
  const box = { t: 100 };
  mem.packs['test.rectangles'] = rectangles;
  mem.packs['test.colours'] = colours;
  const r = await open(rectangles, mem.store('test.rectangles', 3), box);
  await place(r, box);
  await learn(r, box, 'area');
  // REP.27: a learned topic is shaded; one not learned is not.
  const area = r.status.topics.find((t) => t.id === 'area');
  assert.ok(area.progress >= 0 && area.progress < 1);
  assert.ok(!('progress' in r.status.topics.find((t) => t.id === 'perimeter')));
  assert.equal(r.graph().topics.find((t) => t.id === 'area').progress, area.progress);
  const dueAt = area.dueAt;
  r.close();

  const c = await open(colours, mem.store('test.colours', 7), box);
  await place(c, box);
  box.t = dueAt + 0.5;
  c.refresh();
  const review = c.screen.tasks.find((t) => t.course === 'test.rectangles');
  assert.ok(review, 'the rectangles review is on the colours menu');
  assert.equal(review.topic, 'area');
  assert.deepEqual(taskLabel(review), ['Review', 'Area of a rectangle']);
  assert.deepEqual(c.status.graphs, [{ id: 'test.rectangles', title: 'Rectangles (test course)', due: 1, missing: false }]);

  const coloursBefore = mem.records['test.colours'].length;
  const rectanglesBefore = mem.records['test.rectangles'].length;
  await c.begin(review);
  assert.equal(c.screen.task.course, 'test.rectangles');
  await play(c);
  assert.equal(c.screen.kind, 'menu');
  assert.ok(!c.screen.tasks.some((t) => t.course === 'test.rectangles'));
  // Written to the rectangles record, begun from colours; nothing of it in the colours record.
  const added = mem.records['test.rectangles'].slice(rectanglesBefore).map((l) => JSON.parse(l));
  assert.equal(added.find((e) => e.type === 'started').from, 'test.colours');
  assert.ok(added.some((e) => e.type === 'finished'));
  const ran = mem.records['test.colours'].slice(coloursBefore).map((l) => JSON.parse(l))
    .filter((e) => ['started', 'asked', 'answered', 'finished'].includes(e.type));
  assert.ok(ran.every((e) => e.topic !== 'area' && e.outcome?.topic !== 'area'));
  c.close();

  // The rectangles course reads its record with the review in it.
  const again = await open(rectangles, mem.store('test.rectangles', 3), box);
  assert.ok(again.status.topics.find((t) => t.id === 'area').dueAt > box.t);
  again.close();
});

test('a course whose pack is gone is skipped (REP.7, G-REP.11)', async () => {
  const mem = memoryStores();
  const box = { t: 100 };
  mem.packs['test.rectangles'] = rectangles;
  const r = await open(rectangles, mem.store('test.rectangles', 3), box);
  await place(r, box);
  await learn(r, box, 'area');
  r.close();
  delete mem.packs['test.rectangles'];
  box.t += 30;
  const c = await open(colours, mem.store('test.colours', 7), box);
  assert.deepEqual(c.status.graphs, [{ id: 'test.rectangles', title: 'test.rectangles', due: 0, missing: true }]);
  await place(c, box);
  assert.ok(!c.screen.tasks.some((t) => t.course));
  c.close();
});
