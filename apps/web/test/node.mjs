// Helpers for running the web build in Node: the core module and course folders on disk.
import { readFileSync, readdirSync, statSync } from 'node:fs';
import { join, relative, sep } from 'node:path';
import { fileURLToPath } from 'node:url';

export const web = fileURLToPath(new URL('..', import.meta.url));
export const root = join(web, '..', '..');
export const fixture = join(root, 'tests', 'fixtures', 'course');
export const contrastFixture = join(root, 'tests', 'fixtures', 'contrast');
export const selectFixture = join(root, 'tests', 'fixtures', 'select');
export const multistepFixture = join(root, 'tests', 'fixtures', 'multistep');
export const sequenceFixture = join(root, 'tests', 'fixtures', 'sequence');

export const loadCore = async () => (await import('../public/js/core.js')).loadCore();

/** A course package folder as {path: text}, the YAML files only. */
export function readPackage(dir) {
  const files = {};
  const walk = (d) => {
    for (const name of readdirSync(d)) {
      const p = join(d, name);
      if (statSync(p).isDirectory()) walk(p);
      else {
        const path = relative(dir, p).split(sep).join('/');
        if (path.startsWith('media/')) files[path] = readFileSync(p).toString('base64');
        else if (/\.ya?ml$/.test(name)) files[path] = readFileSync(p, 'utf8');
      }
    }
  };
  walk(dir);
  return files;
}
