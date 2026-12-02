// Everything the browser keeps, in IndexedDB: the course packs opened, and per course the
// learner's record (the truth), the open task and the seed. Nothing leaves the device.
const DB = 'omalearn';
let opening = null;

function db() {
  opening ??= new Promise((resolve, reject) => {
    const req = indexedDB.open(DB, 1);
    req.onupgradeneeded = () => {
      const d = req.result;
      d.createObjectStore('packs'); // course id -> {pack, opened}
      d.createObjectStore('records'); // course id -> [lines]
      d.createObjectStore('active'); // course id -> active task or null
      d.createObjectStore('learners'); // course id -> {seed}
      d.createObjectStore('meta'); // "last" -> course id
    };
    req.onsuccess = () => resolve(req.result);
    req.onerror = () => reject(req.error);
  });
  return opening;
}

async function run(store, mode, fn) {
  const d = await db();
  return new Promise((resolve, reject) => {
    const tx = d.transaction(store, mode);
    const req = fn(tx.objectStore(store));
    tx.oncomplete = () => resolve(req?.result);
    tx.onerror = () => reject(tx.error);
  });
}

const get = (store, key) => run(store, 'readonly', (s) => s.get(key));
const put = (store, key, value) => run(store, 'readwrite', (s) => s.put(value, key));
const del = (store, key) => run(store, 'readwrite', (s) => s.delete(key));

/** The courses opened before, most recent first: [{id, title, opened}]. */
export async function courses() {
  const all = (await run('packs', 'readonly', (s) => s.getAll())) || [];
  return all
    .map((p) => ({ id: p.pack.id, title: p.pack.title, opened: p.opened }))
    .sort((a, b) => b.opened - a.opened);
}

export async function savePack(pack) {
  await put('packs', pack.id, { pack, opened: Date.now() });
  await put('meta', 'last', pack.id);
}
export const pack = async (id) => (await get('packs', id))?.pack ?? null;
export const lastCourse = () => get('meta', 'last');

export async function forget(id) {
  for (const s of ['packs', 'records', 'active', 'learners']) await del(s, id);
}

/** The storage one course's session uses: see session.js. */
export async function courseStore(id) {
  let learner = await get('learners', id);
  if (!learner) {
    learner = { seed: crypto.getRandomValues(new Uint32Array(1))[0] };
    await put('learners', id, learner);
  }
  let record = (await get('records', id)) || [];
  return {
    learner,
    record: () => record,
    active: async () => (await get('active', id)) ?? null,
    append: async (lines) => {
      record = record.concat(lines);
      await put('records', id, record);
    },
    replace: async (lines) => {
      record = lines;
      await put('records', id, record);
    },
    setActive: (a) => put('active', id, a),
    // REP.7: the learner's other courses, each with its record and its pack (null once forgotten).
    others: async () => {
      const ids = (await run('records', 'readonly', (s) => s.getAllKeys())) || [];
      const out = [];
      for (const other of ids.filter((k) => k !== id).sort())
        out.push({ course: other, pack: (await get('packs', other))?.pack ?? null, record: (await get('records', other)) || [] });
      return out;
    },
    appendOther: async (other, lines) => put('records', other, ((await get('records', other)) || []).concat(lines)),
  };
}
