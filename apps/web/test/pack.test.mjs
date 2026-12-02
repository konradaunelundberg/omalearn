// Packs built in the browser equal the CLI's, and every screen kind has a renderer.
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { existsSync, readFileSync } from 'node:fs';
import { join } from 'node:path';
import { loadCore, readPackage, fixture, root, web } from './node.mjs';

const core = await loadCore();

test('buildPack from the raw YAML equals the CLI-built pack', (t) => {
  const cli = join(root, 'build', 'apps', 'cli', 'omalearn');
  if (!existsSync(cli)) return t.skip('build/apps/cli/omalearn is not built');
  const want = JSON.parse(execFileSync(cli, ['course', 'build', fixture], { encoding: 'utf8' }));
  assert.deepEqual(core.buildPack(readPackage(fixture)), want);
});

test('validate reports nothing wrong with the fixture, and errors in a broken copy', () => {
  const files = readPackage(fixture);
  assert.deepEqual(core.validate(files).filter((i) => i.error), []);
  files['topics/mixing.yaml'] = files['topics/mixing.yaml'].replace('prerequisites:', 'prerequisites: [nosuch]\nx:');
  assert.ok(core.validate(files).some((i) => i.error));
});

test('every screen kind in spec/screens.md has a renderer', () => {
  const spec = readFileSync(join(root, 'spec', 'screens.md'), 'utf8');
  // A kind whose section begins "No longer sent" (selfrate, CONT.38) needs none.
  const kinds = [...spec.matchAll(/^### `([a-z-]+)`\n\n(.*)/gm)].filter((m) => !m[2].startsWith('No longer sent')).map((m) => m[1]);
  assert.ok(kinds.length >= 10, `found ${kinds}`);
  const js = readFileSync(join(web, 'public', 'js', 'screens.js'), 'utf8');
  const missing = kinds.filter((k) => !js.includes(`'${k}':`));
  assert.deepEqual(missing, []);
});

test('a package folder URL builds the same pack, media and all, and big media point at the folder', async () => {
  const { fromUrl } = await import('../public/js/courses.js');
  const files = readPackage(fixture);
  const fetched = [];
  globalThis.location ??= { href: 'https://example.org/app/' };
  globalThis.fetch = async (url) => {
    const path = String(url).replace('https://example.org/colours/', '');
    fetched.push(path);
    try {
      const bytes = readFileSync(join(fixture, path));
      return { ok: true, text: async () => bytes.toString('utf8'), arrayBuffer: async () => bytes, json: async () => JSON.parse(bytes) };
    } catch {
      return { ok: false, status: 404 };
    }
  };
  const pack = await fromUrl(core, 'https://example.org/colours/');
  assert.deepEqual(pack, core.buildPack(files));
  assert.ok(fetched.includes('media/primaries.svg'));
  assert.match(pack.topics[0].intro, /\]\(data:image\/svg\+xml;base64,/);

  // A pack whose image was too big to embed: the path resolves against the pack's folder.
  const big = structuredClone(pack);
  big.topics[0].intro = 'See ![wheel](media/wheel.png).';
  globalThis.fetch = async () => ({ ok: true, json: async () => big });
  const loaded = await fromUrl(core, 'https://example.org/courses/colours.json');
  assert.equal(loaded.topics[0].intro, 'See ![wheel](https://example.org/courses/media/wheel.png).');
  delete globalThis.fetch;
});
