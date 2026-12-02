// Confusable topics on the web, on tests/fixtures/contrast: a review is on one topic only
// (REV.1), so the course's interferesWith pair never makes a mixed review.
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { loadCore, readPackage, contrastFixture } from './node.mjs';
import { Session } from '../public/js/session.js';

const core = await loadCore();
const pack = core.buildPack(readPackage(contrastFixture));
const topicOf = new Map(pack.topics.flatMap((t) => t.knowledgePoints.flatMap((kp) => kp.items.map((i) => [i.id, t.id]))));
const items = new Map(pack.topics.flatMap((t) => t.knowledgePoints.flatMap((kp) => kp.items)).map((i) => [i.id, i]));

function input(screen, right) {
  const i = items.get(screen.item.id);
  if (i.kind !== 'choice') return { answer: right ? String(i.value) : '999' };
  const good = screen.item.options.map((o) => i.correct.some((c) => i.options[c] === o));
  const picks = good.flatMap((g, k) => (g === right ? [k] : []));
  return { answer: right && i.correct.length > 1 ? picks : picks[0] };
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

test('a review on a confusable topic is on that topic alone (REV.1)', async () => {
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

  // PLACE.5: the first diagnostic, "I don't know" throughout (PLACE.14).
  await s.begin(find('placement'));
  while (s.screen.kind === 'placement-question') await s.answer({ dontKnow: true });
  await s.proceed();
  for (const topic of ['area', 'perimeter', 'squares']) {
    let lesson = find('lesson', topic);
    for (let day = 0; day < 3 && !lesson; day++) {
      s.time += 1; // SEL.7
      lesson = find('lesson', topic);
    }
    assert.ok(lesson, `a lesson on ${topic}`);
    await s.begin(lesson);
    await play(s, () => true);
    assert.equal(s.screen.passed, true);
    await s.proceed();
  }

  let review;
  for (let day = 0; day < 200 && !review; day++) {
    s.time += 1;
    review = find('review');
  }
  assert.ok(review, 'a review is offered');
  assert.equal(review.mixWith, undefined);
  await s.begin(review);
  const asked = new Set();
  for (let guard = 0; guard < 100 && s.screen.kind !== 'summary'; guard++) {
    if (s.screen.kind === 'question') asked.add(topicOf.get(s.screen.item.id));
    if (s.screen.kind === 'question') {
      s.time += 20 / 86400;
      await s.answer(input(s.screen, true));
    } else await s.proceed();
  }
  assert.deepEqual([...asked], [review.topic]);
  assert.equal(s.screen.passed, true);
  const finished = JSON.parse(record.at(-1));
  assert.equal(finished.type, 'finished');
  assert.deepEqual([finished.outcome.kind, finished.outcome.topic], ['review', review.topic]);
});
