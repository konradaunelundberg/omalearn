// The interface text: every string the page shows has a Norwegian entry, labels are built from
// a task's kind and parameters, and the language follows the course, then the browser.
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync, readdirSync } from 'node:fs';
import { join } from 'node:path';
import { web } from './node.mjs';
import { setTable, pickLanguage, useLanguage, t } from '../public/js/i18n.js';
import { taskLabel } from '../public/js/screens.js';

const pub = join(web, 'public');
const table = (lang) => JSON.parse(readFileSync(join(pub, 'i18n', `${lang}.json`), 'utf8'));

/** The English text the page passes through t() and tn(), directly or from its label lists. */
function shownText() {
  const out = new Set();
  const unquote = (s) => s.replace(/\\'/g, "'");
  for (const f of readdirSync(join(pub, 'js'))) {
    const js = readFileSync(join(pub, 'js', f), 'utf8');
    const patterns = [
      /\btn?\('((?:[^'\\]|\\.)*)'/g, // t('…'), tn('…')
      /\['[a-z-]+', '([A-Z][^']*)'\]/g, // [value, 'Label'] lists
      /\b[a-z]+: '([A-Z][a-z]+)'/g, // {value: 'Label'} maps
      /onward\('[a-z]+', '([^']+)'/g, // onward(cls, 'Label')
      /\['((?:[^'\\]|\\.)*)', '[a-z]', \(\)/g, // extras: ['Label', key, fn]
    ];
    for (const re of patterns) for (const m of js.matchAll(re)) out.add(unquote(m[1]));
  }
  const html = readFileSync(join(pub, 'index.html'), 'utf8');
  for (const m of html.matchAll(/data-t>([^<]*)/g)) out.add(m[1].trim());
  return [...out];
}

test('every interface string has a Norwegian translation, and counts have plural forms', () => {
  const nb = table('nb'), en = table('en');
  const missing = shownText().filter((s) => !(s in nb));
  assert.deepEqual(missing, []);
  for (const s of shownText().filter((x) => x.includes('%n') || /\(s\)/.test(x))) {
    assert.equal(typeof en[s], 'object', `en.json: ${s}`);
    assert.equal(typeof nb[s], 'object', `nb.json: ${s}`);
  }
});

test('the language is the course\'s when there is a table for it, else the browser\'s', () => {
  assert.equal(pickLanguage('nb', ['en-GB']), 'nb');
  assert.equal(pickLanguage('no', []), 'nb');
  assert.equal(pickLanguage('de', ['nb-NO', 'en']), 'nb');
  assert.equal(pickLanguage('en', ['nb']), 'en');
  assert.equal(pickLanguage(undefined, ['fr']), 'en');
});

test('task labels come from the kind and its parameters, in the learner\'s language', async () => {
  setTable('en', table('en'));
  setTable('nb', table('nb'));
  globalThis.document = { documentElement: {}, querySelectorAll: () => [] };
  globalThis.navigator ??= { languages: [] };
  await useLanguage('nb');
  const app = { topicTitle: (id) => id };
  // Screens version 2: a review is of one topic; remedial tasks (REM.13) and quiz retakes
  // (QUIZ.27) say so; there is no `start`, `mixWith` or practice quiz.
  assert.deepEqual(taskLabel({ kind: 'review', topic: 'a', topicTitle: 'Brøk', title: 'x' }, app), ['Repetisjon', 'Brøk']);
  assert.deepEqual(taskLabel({ kind: 'review', remedial: true, topic: 'a', topicTitle: 'Brøk', title: 'x' }, app), ['Ekstra repetisjon', 'Brøk']);
  assert.deepEqual(taskLabel({ kind: 'lesson', remedial: true, topic: 'a', topicTitle: 'Brøk', title: 'x' }, app), ['Leksjon igjen', 'Brøk']);
  assert.deepEqual(taskLabel({ kind: 'quiz', questions: 8, title: 'x' }, app), ['Prøve', '8 spørsmål']);
  assert.deepEqual(taskLabel({ kind: 'quiz', retake: true, questions: 1, title: 'x' }, app), ['Ny prøve', '1 spørsmål']);
  // CONT.43, CONT.49: a multistep is labelled by its kind, and its title is the course's.
  assert.deepEqual(taskLabel({ kind: 'multistep', id: 'm', questions: 3, required: false, title: 'Tre steg' }, app), ['Flertrinnsoppgave', 'Tre steg']);
  assert.deepEqual(taskLabel({ kind: 'multistep', id: 'm', questions: 3, required: true, title: 'Tre steg' }, app), ['Obligatorisk flertrinnsoppgave', 'Tre steg']);
  assert.equal(t('Question %1 of %2', 2, 5), 'Spørsmål 2 av 5');
  await useLanguage('en');
  assert.deepEqual(taskLabel({ kind: 'lesson', topic: 'a', topicTitle: 'Fractions', title: 'Fractions' }, app), ['Lesson', 'Fractions']);
  delete globalThis.document;
});
