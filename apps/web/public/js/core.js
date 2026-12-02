// The core, compiled to WebAssembly, behind plain JavaScript values. Works in browsers and Node.
import createOmaLearn from '../omalearn.js';

let loading = null;

/** Now, in days since the Unix epoch, as the desktop and CLI count it. */
export const today = () => Date.now() / 86400000;

/** The learner's local time minus UTC, in days: where their local days begin (XP.22). */
export const localOffset = () => -new Date().getTimezoneOffset() / 1440;

function unwrap(text) {
  const r = JSON.parse(text);
  if ('error' in r) {
    const e = new Error(r.error);
    e.type = r.type;
    e.issues = r.issues || [];
    throw e;
  }
  return r.ok;
}

const str = (v) => (typeof v === 'string' ? v : JSON.stringify(v));

/** Loads the module once; resolves to {Runtime, buildPack, validate}. */
export function loadCore() {
  loading ??= createOmaLearn().then((m) => {
    class Runtime {
      /** pack: a built course pack; learner: {seed?, level?}. Throws if the pack does not load. */
      constructor(pack, learner = {}) {
        this.rt = new m.Runtime();
        try {
          unwrap(this.rt.open(str(pack), str(learner)));
        } catch (e) {
          this.close();
          throw e;
        }
      }
      /** record: JSON Lines text or a list of lines. Returns status. */
      replay(record, now = today(), utcOffset = localOffset()) {
        return unwrap(this.rt.replay(Array.isArray(record) ? record.join('\n') : record, now, utcOffset));
      }
      status(now = today(), utcOffset = localOffset()) { return unwrap(this.rt.status(now, utcOffset)); }
      set(input, now = today(), utcOffset = localOffset()) { return unwrap(this.rt.set(str(input), now, utcOffset)); }
      menu(now = today()) { return unwrap(this.rt.menu(now)); }
      begin(task, now = today()) { return unwrap(this.rt.begin(str(task), now)); }
      answer(input, now = today()) { return unwrap(this.rt.answer(str(input), now)); }
      proceed(now = today()) { return unwrap(this.rt.proceed(now)); }
      screen(now = today()) { return unwrap(this.rt.screen(now)); }
      active() { return unwrap(this.rt.active()); }
      resume(active, now = today()) { return unwrap(this.rt.resume(str(active), now)); }
      graph() { return unwrap(this.rt.graph()); }
      /** New record lines (strings), to append in order. */
      takeEvents() { return unwrap(this.rt.takeEvents()); }
      /** The learner's other courses, [{course, pack (or null), record: [lines]}], before replay (REP.7). */
      otherGraphs(graphs) { return unwrap(this.rt.otherGraphs(str(graphs))); }
      /** New lines for other courses' records, {course id: [lines]}, to append in order. */
      takeOtherEvents() { return unwrap(this.rt.takeOtherEvents()); }
      close() { this.rt?.delete(); this.rt = null; }
    }
    return {
      Runtime,
      /** files: {"course.yaml": text, "topics/x.yaml": text, "media/x.png": base64}. Throws an Error with .issues. */
      buildPack: (files) => unwrap(m.buildPack(str(files))),
      /** Every error and warning: [{error, file, where, message, text}]. */
      validate: (files) => unwrap(m.validate(str(files))),
      /** A YAML document's value. */
      parseYaml: (text) => unwrap(m.parseYaml(text)),
    };
  });
  return loading;
}
