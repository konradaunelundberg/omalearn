// Getting a course into the app: a built pack (.json), or a course package folder (YAML),
// picked, dropped or fetched. A package is built right here by the core; its small media/
// images go into the pack (spec/course-format.md, "Media").
import { t } from './i18n.js';

/** Strips the folder name from picked paths: "my-course/topics/x.yaml" -> "topics/x.yaml". */
function relative(paths) {
  const first = paths.map((p) => p.split('/')[0]);
  const shared = first.every((f) => f === first[0]) && paths.every((p) => p.includes('/'));
  return paths.map((p) => (shared ? p.slice(first[0].length + 1) : p));
}

/** Bytes as base64, the way the core takes media. */
function base64(buffer) {
  const bytes = new Uint8Array(buffer);
  let s = '';
  for (let i = 0; i < bytes.length; i += 0x8000) s += String.fromCharCode(...bytes.subarray(i, i + 0x8000));
  return btoa(s);
}

async function fromFiles(core, entries) {
  // entries: [{path, file}]
  const json = entries.filter((e) => /\.json$/i.test(e.path));
  const yaml = entries.filter((e) => /\.ya?ml$/i.test(e.path));
  if (!yaml.length && json.length === 1) return JSON.parse(await json[0].file.text());
  if (!yaml.length) throw new Error(t('That is not a course: choose a course pack (.json) or a course folder.'));
  const names = relative(entries.map((e) => e.path));
  const files = {};
  for (let i = 0; i < entries.length; i++) {
    if (names[i].startsWith('media/')) files[names[i]] = base64(await entries[i].file.arrayBuffer());
    else if (/\.ya?ml$/i.test(names[i])) files[names[i]] = await entries[i].file.text();
  }
  return core.buildPack(files);
}

/** Points the media paths left in a pack (too big to embed) at the folder it came from. */
function mediaFrom(pack, base) {
  const fix = (v) => {
    if (typeof v === 'string') return v.replace(/\]\((?:\.\/)?(media\/[^)\s]+)/g, (_, p) => `](${new URL(p, base)}`);
    if (Array.isArray(v)) return v.map(fix);
    if (v && typeof v === 'object') return Object.fromEntries(Object.entries(v).map(([k, x]) => [k, fix(x)]));
    return v;
  };
  return { ...pack, topics: fix(pack.topics) };
}

async function fetched(url, as = 'json') {
  const res = await fetch(url);
  if (!res.ok) throw new Error(t('Could not fetch the course (%1).', res.status));
  return as === 'json' ? res.json() : as === 'text' ? res.text() : base64(await res.arrayBuffer());
}

/**
 * A package folder on the web (a URL ending in "/"): course.yaml, the topics it lists, those of
 * its further courses and the topics outside them that those and the mastery floors link to
 * (course format 2), and the
 * media files their text refers to. No index is needed.
 */
async function fromFolder(core, folder) {
  const files = { 'course.yaml': await fetched(new URL('course.yaml', folder), 'text') };
  const course = core.parseYaml(files['course.yaml']);
  const ids = (v) => (Array.isArray(v) ? v.filter((x) => typeof x === 'string') : []);
  for (const id of ids(course?.topics)) {
    files[`topics/${id}.yaml`] = await fetched(new URL(`topics/${id}.yaml`, folder), 'text');
  }
  // Follow links to topic files not fetched yet; one that is missing is left for the check to report.
  const linked = (text) => {
    let topic;
    try {
      topic = core.parseYaml(text);
    } catch {
      return []; // the check reports it
    }
    const list = (v) => (Array.isArray(v) ? v : []);
    return ids([
      ...list(topic?.prerequisites).map((p) => (typeof p === 'string' ? p : p?.topic)),
      ...list(topic?.encompasses).map((e) => e?.topic),
      ...list(topic?.knowledgePoints).flatMap((k) => list(k?.keyPrerequisites)),
    ]);
  };
  const queue = course?.format === 2 ? [...ids(course?.masteryFloor)] : [];
  // The package's further courses (course format 2): their topics and floors.
  const others = course?.format === 2 && Array.isArray(course?.courses) ? course.courses : [];
  for (const c of others) queue.push(...ids(c?.topics), ...ids(c?.masteryFloor));
  if (course?.format === 2) for (const id of ids(course?.topics)) queue.push(...linked(files[`topics/${id}.yaml`]));
  while (queue.length) {
    const path = `topics/${queue.pop()}.yaml`;
    if (path in files || path.slice(7, -5).includes('/')) continue;
    const text = await fetched(new URL(path, folder), 'text').catch(() => null);
    if (text == null) continue;
    files[path] = text;
    queue.push(...linked(text));
  }
  const media = new Set();
  for (const text of Object.values(files)) for (const m of text.matchAll(/\]\((?:\.\/)?(media\/[^)\s]+)\)/g)) media.add(m[1]);
  for (const path of media) {
    const bytes = await fetched(new URL(path, folder), 'base64').catch(() => null);
    if (bytes != null) files[path] = bytes; // a missing image stays a broken link, as in any page
  }
  return core.buildPack(files);
}

/** From an <input type=file> (with or without webkitdirectory). */
export function fromInput(core, input) {
  const entries = [...input.files].map((f) => ({ path: f.webkitRelativePath || f.name, file: f }));
  return fromFiles(core, entries);
}

/** From a drop: a pack file, or a folder (walked with the entries API). */
export async function fromDrop(core, dataTransfer) {
  const entries = [];
  const walk = async (entry, path) => {
    if (entry.isFile) {
      entries.push({ path, file: await new Promise((ok, no) => entry.file(ok, no)) });
    } else if (entry.isDirectory) {
      const reader = entry.createReader();
      for (;;) {
        const batch = await new Promise((ok, no) => reader.readEntries(ok, no));
        if (!batch.length) break;
        for (const e of batch) await walk(e, `${path}/${e.name}`);
      }
    }
  };
  const roots = [...dataTransfer.items].map((i) => i.webkitGetAsEntry?.()).filter(Boolean);
  if (roots.length) for (const r of roots) await walk(r, r.name);
  else for (const f of dataTransfer.files) entries.push({ path: f.name, file: f });
  return fromFiles(core, entries);
}

/**
 * From a URL: to a built pack, or to a package folder when it ends in "/". Relative media paths
 * resolve against the pack's folder. "fixture" is the test course shipped with development builds.
 */
export async function fromUrl(core, url) {
  const at = new URL(url === 'fixture' ? 'fixture.json' : url, location.href);
  const pack = at.pathname.endsWith('/') ? await fromFolder(core, at) : await fetched(at);
  return mediaFrom(pack, at);
}

/** Downloads text as a file. */
export function download(name, text, type = 'application/x-ndjson') {
  const a = document.createElement('a');
  a.href = URL.createObjectURL(new Blob([text], { type }));
  a.download = name;
  a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 1000);
}
