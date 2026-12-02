// One learner studying one course: the runtime plus the record it writes. No DOM here, so
// the tests drive it in Node exactly as the page does.
import { today, localOffset } from './core.js';

export class Session {
  /**
   * core: from loadCore(). store: {learner, record(), active(), append(lines), replace(lines),
   * setActive(a)}, and for the learner's other courses (REP.7) optionally others() ->
   * [{course, pack, record}] and appendOther(course, lines) (store.js, or a plain object in the
   * tests). clock: now in days. offset: the learner's local time minus UTC in days, for status
   * and replay (XP.22).
   */
  static async open(core, pack, store, clock = today, offset = localOffset) {
    const s = new Session(core, pack, store, clock, offset);
    s.others = store.others ? await store.others() : [];
    s.rt.otherGraphs(s.others);
    s.status = s.rt.replay(store.record(), clock(), offset());
    const active = await store.active();
    s.screen = active ? s.rt.resume(active, clock()) : s.rt.screen(clock());
    return s;
  }

  constructor(core, pack, store, clock, offset = localOffset) {
    this.core = core;
    this.pack = pack;
    this.store = store;
    this.clock = clock;
    this.offset = offset;
    this.rt = new core.Runtime(pack, store.learner);
  }

  /** Calls the runtime (begin, answer, proceed), keeps what it wrote, returns the next screen. */
  async call(name, arg) {
    const now = this.clock();
    const screen = arg === undefined ? this.rt[name](now) : this.rt[name](arg, now);
    const lines = this.rt.takeEvents();
    if (lines.length) await this.store.append(lines);
    await this.keepOthers();
    await this.store.setActive(this.rt.active());
    this.status = this.rt.status(now, this.offset());
    this.screen = screen;
    return screen;
  }

  begin(task) { return this.call('begin', task); }
  answer(input) { return this.call('answer', input); }
  proceed() { return this.call('proceed'); }

  /**
   * A setting (spec/screens.md, `set`): {goal}, {leagues}, {course}, {holistic}, {gravity}, {testPrep}, {exams}, {refresher} or {cleanSlate}; returns the
   * status, with `issue` if refused. Choosing a course can change the menu, so the screen is read again.
   */
  async set(input) {
    const status = this.rt.set(input, this.clock(), this.offset());
    const lines = this.rt.takeEvents();
    const active = this.rt.active(); // a placement left is paused (PLACE.33)
    this.status = status;
    this.screen = this.rt.screen(this.clock());
    if (lines.length) {
      await this.store.append(lines);
      await this.store.setActive(active);
    }
    return status;
  }

  /** A review of another course begun here is written to that course's record (REP.7). */
  async keepOthers() {
    const other = this.rt.takeOtherEvents();
    for (const [course, lines] of Object.entries(other)) {
      if (!lines.length) continue;
      await this.store.appendOther?.(course, lines);
      const g = this.others.find((o) => o.course === course);
      if (g) g.record = g.record.concat(lines);
    }
  }

  graph() { return this.rt.graph(); }
  refresh() {
    this.status = this.rt.status(this.clock(), this.offset());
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
      trial.otherGraphs(this.others);
      trial.replay(lines, this.clock(), this.offset());
    } finally {
      trial.close();
    }
    await this.store.replace(lines);
    await this.store.setActive(null);
    this.rt.close();
    this.rt = new this.core.Runtime(this.pack, this.store.learner);
    this.rt.otherGraphs(this.others);
    this.status = this.rt.replay(lines, this.clock(), this.offset());
    this.screen = this.rt.screen(this.clock());
    return this.screen;
  }

  close() { this.rt.close(); }
}
