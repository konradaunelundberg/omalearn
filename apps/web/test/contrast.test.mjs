// Confusable and encompassing topics on the web, on tests/fixtures/contrast: the course's
// interferesWith pair turns up as a contrast review in the menu, labelled with both topics,
// and each answer in it counts for the topic it belongs to.
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { loadCore, readPackage, contrastFixture } from './node.mjs';
import { Session } from '../public/js/session.js';
import { taskLabel } from '../public/js/screens.js';

const core = await loadCore();
const pack = core.buildPack(readPackage(contrastFixture));
const topicOf = new Map(pack.topics.flatMap((t) => t.knowledgePoints.flatMap((kp) => kp.items.map((i) => [i.id, t.id]))));
const items = new Map(pack.topics.flatMap((t) => t.knowledgePoints.flatMap((kp) => kp.items)).map((i) => [i.id, i]));

function input(screen, right) {
  const i = items.get(screen.item.id);
  if (i.kind !== 'choice') return { answer: right ? String(i.value) : '999', confidence: 'sure' };
  const good = screen.item.options.map((o) => i.correct.some((c) => i.options[c] === o));
  const picks = good.flatMap((g, k) => (g === right ? [k] : []));
  return { answer: right && i.correct.length > 1 ? picks : picks[0], confidence: 'sure' };
}

async function play(s, rightFor) {
  for (let guard = 0; guard < 100 && s.screen.kind !== 'summary'; guard++) {
    if (s.screen.kind === 'question') {
      s.time += 20 / 86400;
      await s.answer(input(s.screen, rightFor(topicOf.get(s.screen.item.id))));
    } else await s.proceed();
  }
  assert.equal(s.screen.kind, 'summary');
}

test('a contrast review: offered, labelled with both topics, judged per topic', async () => {
  let record = [];
  let active = null;
  const store = {
    learner: { seed: 5 },
    record: () => record,
    active: async () => active,
    append: async (lines) => { record = record.concat(lines); },
    replace: async (lines) => { record = lines; },
    setActive: async (a) => { active = a; },
  };
  const box = { t: 100 };
  const s = await Session.open(core, pack, store, () => box.t);
  Object.defineProperty(s, 'time', { get: () => box.t, set: (v) => { box.t = v; } });
  const find = (kind, topic) => s.rt.menu(s.time).find((t) => t.kind === kind && (!topic || t.topic === topic));

  await s.begin(find('start'));
  for (const topic of ['area', 'perimeter', 'squares']) {
    await s.begin(find('lesson', topic));
    await play(s, () => true);
    assert.equal(s.screen.passed, true);
    await s.proceed();
  }

  let review;
  for (let day = 0; day < 200 && !review; day++) {
    s.time += 1;
    review = s.rt.menu(s.time).find((t) => t.kind === 'review' && t.mixWith);
  }
  assert.ok(review, 'a contrast review is offered');
  const app = { topicTitle: (id) => id };
  assert.equal(taskLabel(review, app)[1], `${review.topicTitle}, mixed with ${review.mixWithTitle}`);

  await s.begin(review);
  await play(s, (topic) => topic === review.topic);
  assert.equal(s.screen.passed, true);
  assert.match(record.at(-1), /"mixedPassed":false/);
});
