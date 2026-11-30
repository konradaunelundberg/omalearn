// One learner studying one course: the runtime plus the record it writes. No DOM here, so
// the tests drive it in Node exactly as the page does.
import { today } from './core.js';

export class Session {
  /**
   * core: from loadCore(). store: {learner, record(), active(), append(lines), replace(lines),
   * setActive(a)} (store.js, or a plain object in the tests). clock: now in days.
   */
  static async open(core, pack, store, clock = today) {
    const s = new Session(core, pack, store, clock);
    s.status = s.rt.replay(store.record(), clock());
    const active = await store.active();
    s.screen = active ? s.rt.resume(active, clock()) : s.rt.screen(clock());
    return s;
  }

  constructor(core, pack, store, clock) {
    this.core = core;
    this.pack = pack;
    this.store = store;
    this.clock = clock;
    this.rt = new core.Runtime(pack, store.learner);
  }

  /** Calls the runtime (begin, answer, proceed), keeps what it wrote, returns the next screen. */
  async call(name, arg) {
    const now = this.clock();
    const screen = arg === undefined ? this.rt[name](now) : this.rt[name](arg, now);
    const lines = this.rt.takeEvents();
    if (lines.length) await this.store.append(lines);
    await this.store.setActive(this.rt.active());
    this.status = this.rt.status(now);
    this.screen = screen;
    return screen;
  }

  begin(task) { return this.call('begin', task); }
  answer(input) { return this.call('answer', input); }
  proceed() { return this.call('proceed'); }

  graph() { return this.rt.graph(); }
  refresh() {
    this.status = this.rt.status(this.clock());
    if (this.screen?.kind === 'menu') this.screen = this.rt.screen(this.clock());
    return this.screen;
  }

  /** The record as a .jsonl text, the learner's to keep. */
  exportRecord() { return this.store.record().join('\n') + '\n'; }

  /** Replaces the record with an exported one, if it replays; throws otherwise and keeps the old. */
  async importRecord(text) {
    const lines = text.split(/\r?\n/).filter((l) => l.trim());
    const trial = new this.core.Runtime(this.pack, this.store.learner);
    try {
      trial.replay(lines, this.clock());
    } finally {
      trial.close();
    }
    await this.store.replace(lines);
    await this.store.setActive(null);
    this.rt.close();
    this.rt = new this.core.Runtime(this.pack, this.store.learner);
    this.status = this.rt.replay(lines, this.clock());
    this.screen = this.rt.screen(this.clock());
    return this.screen;
  }

  close() { this.rt.close(); }
}
