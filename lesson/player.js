// SPDX-License-Identifier: MPL-2.0
/* A lesson played on the emulator, step by step: the site's Academy (terykons/site/theme/academy.js) shows it, this file runs it.
 *
 *   const p = new Player(iframe, data);        // data: assets/academy/SLUG.json (terykons/site/gen/academy.py makes it from
 *                                              // docs/content/academy/, so every step of it was played in the simulator)
 *   p.on("change", (view) => ...);             // view(): what to show
 *   await p.start(0);                          // from a click; from a later step: the ones before it are done for the visitor
 *   p.next(); p.back(); p.again(); p.show(); p.restart(); p.before(true); p.close();
 *
 * A step is a list of rows; a row is what a hand does in one go and what the FM-1 must do then (until: docs/tools/lesson.py). Only the
 * FM-1's own words and lights tick a row: who did it, and with which presses, does not matter. next() on a step that is not done does
 * it for the visitor, unheard; back() and again() put the whole FM-1 back as it was when the step began.
 * view(): { step, rows, row, done, last, busy, showing, before, hint } with hint one of
 *   { value } what the knob says now   { extra: [steps] } steps on that the lesson has not   { wrong: step, key } another note was played
 *   { rest: ms, of: ms } listening     { silent: true } listening, but it does not play      { hold: true } a control is held down  */
import { Lesson, masks, role } from "./bridge.js";

const NAME = { K1: "KNOB1", K2: "KNOB2", K3: "KNOB3", K4: "KNOB4", PRESET: "PRESETS" };
const panel = (c) => NAME[c] || c;
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const HOME = /^(HOME|SEQ|TEMPO)$/;                   // (one screen under three names: the reader's, step mode's, its first page's)
const samePage = (a, b) => a === b || HOME.test(a) && HOME.test(b);
const EXACT = /^(TEMPO|LENGTH|DOUBLE|CHORD|PAGE|OCTAVE)$/;
const SETTLED = 450;                                 // ms a knob rests on its value before it counts: not passed on the way

/* "42", "1.8K", "L20", "-36 DB": near enough for the ear is enough, words and small numbers are exact */
export function near(name, got, want) {
  if (got === want) return true;
  const n = (t) => /^([^\d+-]*)([+-]?\d+(?:\.\d+)?)(K?)(\D*)$/.exec(t), a = n(got), b = n(want);
  if (EXACT.test(name) || !a || !b || a[1] !== b[1] || a[4] !== b[4]) return false;
  const x = +a[2] * (a[3] ? 1000 : 1), y = +b[2] * (b[3] ? 1000 : 1);
  return Math.abs(y) >= 20 && Math.abs(x - y) <= Math.max(2, Math.abs(y) * .04);
}

/* acts -> the worklet's events, with the same pauses as in the simulator (docs/tools/lesson.py, Action.script) */
export function script(acts) {
  const out = [], down = new Set();
  let t = 0;
  const key = (c, on) => {
    if (on) down.add(c); else down.delete(c);
    const m = masks([...down]);
    out.push([t, /^[WB]\d+$/.test(c) ? "keys" : "buttons", /^[WB]\d+$/.test(c) ? m.keys : m.buttons]);
  };
  for (const a of acts) {
    for (const c of a.held) { key(c, true); t += c === "SAVE" ? 400 : 60; }
    t += a.wait || 0;
    for (const [c, n] of a.ops) {
      if (n) { for (let i = 0; i < Math.abs(n); i++) { out.push([t, "enc", role(panel(c)), Math.sign(n)]); t += 40; } t += 120; } else { key(c, true); t += 60; key(c, false); t += 80; }
    }
    for (const c of [...a.held].reverse()) { key(c, false); t += 60; }
    t += 240;
  }
  out.push([t]);
  return out;
}

export class Player {
  constructor(frame, data) {
    this.data = data;
    this.steps = data.steps;
    this.handlers = [];
    this.fm1 = new Lesson(frame, { from: data.from });
    this.step = this.row = 0;
    this.turnNo = 0;                                 // (a new number stops whatever show() was doing)
    this.busy = this.showing = this.old = false;
    this.fresh();
    this.fm1.on("said", ({ text }) => this.said(text));
    this.fm1.on("input", (e) => this.input(e));
    this.fm1.on("state", () => this.look());
  }
  on(_, fn) { this.handlers.push(fn); }
  emit() { const v = this.view(); for (const f of this.handlers) f(v); }

  /* ---- what the FM-1 did since the step began */
  fresh(kept) {
    this.log = [];
    this.grid = Object.fromEntries(Object.entries(kept ? kept.grid : this.steps[this.step].grid || {}).map(([t, on]) => [t, new Set(on)]));
    this.rec = {};
    this.stands = 0;
    this.newRow();
  }
  newRow() { this.from = this.log.length; this.keys = []; this.op = 0; this.clicks = 0; this.heardMs = 0; this.at = performance.now(); }
  get live() { return !this.busy && !this.old; }
  said(text) {
    if (!this.live || text.startsWith("TERYKONS. ")) return;
    const s = this.fm1.state, now = performance.now();
    let m;
    this.log.push({ text, at: now, page: s.page, track: s.track, held: [...this.fm1.held] });
    if ((m = /^STEP (\d+) (\S+)$/.exec(text)) && s.stepMode) {
      const on = this.grid[s.track] || (this.grid[s.track] = new Set());
      if (m[2] === "OFF") on.delete(+m[1]); else on.add(+m[1]);
    } else if ((m = /^REC STEP (\d+)$/.exec(text))) {
      if (this.note && this.stands) this.rec[this.stands] = this.note;
      this.note = null;
      this.stands = +m[1];
    }
    this.look();
  }
  input({ down = [], knob, n }) {
    if (!this.live) return;
    const row = this.steps[this.step].rows[this.row];
    for (const c of down) if (/^[WB]\d/.test(c)) { this.keys.push(c); this.note = c; }
    const op = row && row.ops[this.op];              // (a row of several: which of them is next)
    if (op && row.ops.length > 1 && row.ops.some((o) => o[1])) {
      if (knob === panel(op[0])) { this.clicks += n; if (this.clicks * Math.sign(op[1]) >= Math.abs(op[1])) { this.op++; this.clicks = 0; } } else if (down.includes(op[0])) this.op++;
    }
    if (down.length || row && row.until.hold) this.look();
  }

  /* ---- is a row done */
  value(row) {                                       // the last thing said of this knob, on this track, with these held
    const u = row.until, held = row.held.map(panel).sort().join(), own = row.ops.map((o) => panel(o[0]));     // (its own key may be down still)
    for (let i = this.log.length - 1; i >= 0; i--) {
      const e = this.log[i];
      if (e.text.startsWith(u.heard + " ") && e.track === u.track && e.held.filter((c) => !own.includes(c)).sort().join() === held && (!u.page || samePage(e.page, u.page)))
        return { text: e.text.slice(u.heard.length + 1), at: e.at };
    }
    return null;
  }
  met(row) {
    const u = row.until, s = this.fm1.state, now = performance.now();
    if (u.heard) {
      const v = this.value(row), ok = v && near(u.heard, v.text, u.value);
      if (ok && now - v.at < SETTLED) { clearTimeout(this.later); this.later = setTimeout(() => this.look(), SETTLED + 20); return false; }
      return !!ok;
    }
    if (u.grid) { const on = this.grid[u.track]; return s.track === u.track && !!on && u.grid.every((n) => on.has(n)); }
    if (u.rec) return !this.stray() && this.stands === u.to && Object.entries(u.rec).every(([n, k]) => this.rec[n] === k);
    if (u.said) {
      if (u.said.length === 1 && u.said[0] === "STEP ON" && s.stepMode) return true;
      const said = this.log.slice(this.from).map((e) => e.text);
      return u.said.every((t) => said.includes(t));
    }
    if (u.played) { const k = [...this.keys]; return u.played.every((c) => { const i = k.indexOf(c); if (i >= 0) k.splice(i, 1); return i >= 0; }); }
    if (u.hold) {
      if (!u.hold.every((c) => this.fm1.held.has(c))) { this.since = 0; return false; }
      if (!this.since) { this.since = now; clearTimeout(this.later); this.later = setTimeout(() => this.look(), u.ms + 20); }
      return now - this.since >= u.ms;
    }
    if (u.wait) return this.heardMs >= u.wait;
    return Object.entries(u).every(([k, v]) => (k === "page" ? samePage(s.page, v) : s[k] === v));
  }
  stray() {                                          // a note recorded where this step of the lesson has none
    const mine = this.steps[this.step].rows.flatMap((r) => Object.keys(r.until.rec || {}));
    return Object.keys(this.rec).find((n) => !mine.includes(n));
  }
  way(row) { const u = row.until; return !!(u.page && !u.heard || u.track && !u.heard && !u.grid || u.said && u.said[0] === "STEP ON"); }   // (only on the way to the next)
  look() {
    if (!this.live || !this.fm1.state.on || this.looking) return;
    this.looking = true;
    const rows = this.steps[this.step].rows;
    while (this.row < rows.length) {
      let to = this.met(rows[this.row]) ? this.row : -1;
      for (let j = this.row; to < 0 && j + 1 < rows.length && this.way(rows[j]); j++) if (rows[j + 1].until.heard && rows[j + 1].until.page && this.met(rows[j + 1])) to = j + 1;
      if (to < 0) break;
      for (; this.row <= to; this.row++) if (rows[this.row].now) this.grid = Object.fromEntries(Object.entries(rows[this.row].now).map(([t, on]) => [t, new Set(on)]));   // (another pattern, a paste)
      this.newRow();
    }
    this.looking = false;
    this.mark();
    this.emit();
  }

  /* ---- where the ring goes, and what to say beside it */
  mark() {
    const row = this.steps[this.step].rows[this.row], fm1 = this.fm1;
    this.hint = null;
    if (!this.live) { fm1.highlight(); return; }
    const hold = row && !row.wait && !this.showing ? row.held.map(panel) : [];     // (what a row holds down stays down by itself)
    if (String(hold) !== String([...fm1.sticky])) fm1.stick(hold);
    if (!row) { fm1.highlight(); return; }
    const u = row.until, missing = row.held.filter((c) => !fm1.held.has(panel(c)));
    if (missing.length) { fm1.highlight(panel(missing[0])); return; }
    if (row.held.length) this.hint = { hold: true };
    let show = row.ops.slice(this.op).slice(0, row.ops.some((o) => o[1]) ? 1 : 16).map((o) => o[0]);
    if (u.grid) {
      const on = this.grid[u.track] || new Set(), left = u.grid.map((n, i) => (on.has(n) ? "" : row.ops[i][0])).filter(Boolean), extra = [...on].filter((n) => !row.all.includes(n));
      show = left;
      if (extra.length) this.hint = { extra };
    } else if (u.rec) {
      const bad = Object.keys(u.rec).map(Number).find((n) => this.rec[n] !== u.rec[n] && (n < this.stands || this.stands < Math.min(...Object.keys(u.rec))));
      const next = bad || this.stands;
      if (u.rec[next] && next === this.stands) show = [u.rec[next]]; else show = ["SELECT"];
      if (bad && this.rec[bad]) this.hint = { wrong: bad, key: u.rec[bad] };
      if (this.stray()) { show = []; this.hint = { stray: this.stray() }; }
    } else if (u.said && u.said.length === row.ops.length && u.said.length > 1) {
      const said = this.log.slice(this.from).map((e) => e.text);
      show = row.ops.filter((o, i) => !said.includes(u.said[i])).map((o) => o[0]);
    } else if (u.played) {
      const k = [...this.keys];
      show = [u.played.find((c) => { const i = k.indexOf(c); if (i >= 0) k.splice(i, 1); return i < 0; }) || u.played[0]];
    } else if (u.hold) show = u.hold;
    else if (u.wait) { show = fm1.state.playing ? [] : ["PLAY"]; this.hint = fm1.state.playing ? { rest: this.heardMs, of: u.wait } : { silent: true }; }
    if (u.heard) { const v = this.value(row); if (v) this.hint = { value: v.text }; }
    fm1.highlight(...show.map(panel));
  }
  view() {
    const rows = this.steps[this.step].rows;
    return { step: this.step, rows: rows.length, row: this.row, done: this.row >= rows.length, last: this.step === this.steps.length - 1,
             busy: this.busy, showing: this.showing, before: this.old, hint: this.live ? this.hint : null };
  }

  /* ---- the way through */
  async work(f) {                                    // one thing at a time; what the FM-1 says meanwhile is not the visitor's doing
    if (this.busy) return;
    this.busy = true;
    this.turnNo++;
    this.showing = false;
    this.fm1.highlight();
    this.emit();
    try { await f(); } finally { this.busy = false; }
    this.look();
    if (!this.live) { this.mark(); this.emit(); }    // (look says nothing while the FM-1 of before plays)
  }
  start(at = 0) {
    return this.work(async () => {
      await this.fm1.start();
      await this.fm1.waitFor((s) => s.page, { timeout: 5000 }).catch(() => {});
      await sleep(400);
      await this.fm1.keep("s0");
      this.saved = { 0: null };
      for (let i = 0; i < Math.min(at, this.steps.length - 1); i++) await this.pass(i);
      this.enter(this.step);
      clearInterval(this.clock);
      this.clock = setInterval(() => this.tick(), 100);
    });
  }
  enter(i, kept) { this.step = i; this.row = 0; this.fresh(kept); }
  async pass(i) {                                    // step i done from its beginning, unheard
    await this.fm1.run(script(this.steps[i].rows.flatMap((r) => r.acts)));
    if (i + 1 < this.steps.length) { this.step = i + 1; this.saved[i + 1] = null; await this.fm1.keep(`s${i + 1}`); }
  }
  next() {
    if (this.old || this.view().last && this.view().done) return Promise.resolve();
    const i = this.step, done = this.row >= this.steps[i].rows.length && !this.showing;
    return this.work(async () => {
      if (done) {
        const grid = Object.fromEntries(Object.entries(this.grid).map(([t, on]) => [t, [...on]]));
        this.fm1.release();
        await sleep(80);
        await this.fm1.keep(`s${i + 1}`);
        this.saved[i + 1] = { grid };
        this.enter(i + 1, { grid });
      } else {
        await this.fm1.back(`s${i}`);
        await this.pass(i);
        if (i + 1 < this.steps.length) this.enter(i + 1); else { this.row = this.steps[i].rows.length; }
      }
    });
  }
  to(i) {
    return this.work(async () => {
      this.old = false;
      await this.fm1.back(`s${i}`);
      this.enter(i, this.saved[i]);
    });
  }
  back() { return this.step ? this.to(this.step - 1) : this.to(0); }
  again() { return this.to(this.step); }
  restart() { return this.to(0); }
  /* the step done before the visitor's eyes, from its beginning */
  async show() {
    await this.to(this.step);
    const no = ++this.turnNo, on = () => no === this.turnNo && this.showing;
    this.fm1.stick();
    this.showing = true;
    this.emit();
    for (const [i, row] of this.steps[this.step].rows.entries()) {
      for (const a of row.acts) { await this.hand(a, on); if (!on()) return; }
      for (let k = 0; k < 30 && on() && this.row <= i; k++) { await sleep(100); this.look(); }
      if (!on()) return;
    }
    this.showing = false;
    this.look();
  }
  stop() { if (this.showing) { this.showing = false; this.turnNo++; this.fm1.release(); this.look(); } }
  async hand(a, on) {
    const f = this.fm1;
    for (const c of a.held) { f.down(panel(c)); await sleep(c === "SAVE" ? 450 : 160); }
    for (let t = 0; t < (a.wait || 0) && on(); t += 100) await sleep(100);
    for (const [c, n] of a.ops) {
      if (!on()) break;
      if (n) { for (let i = 0; i < Math.abs(n) && on(); i++) await f.turn(panel(c), Math.sign(n), Math.abs(n) > 20 ? 30 : 60); await sleep(160); } else { await f.press(panel(c), 110); await sleep(40); }
    }
    for (const c of [...a.held].reverse()) { f.up(panel(c)); await sleep(80); }
    await sleep(260);
  }
  /* the FM-1 as the lesson found it, playing; and as it is now again */
  before(on) {
    if (on === this.old || this.busy) return Promise.resolve();
    return this.work(async () => {
      const f = this.fm1;
      if (on) { await f.keep("now"); await f.back("s0"); this.old = true; if (!f.state.playing) await f.press("PLAY"); } else { await f.back("now"); this.old = false; }
    });
  }
  tick() {                                           // listening: the time it plays
    const row = this.steps[this.step].rows[this.row];
    if (!this.live || !row || !row.until.wait) return;
    if (this.fm1.state.playing) this.heardMs += performance.now() - this.at;
    this.at = performance.now();
    this.look();
  }
  close() { clearInterval(this.clock); clearTimeout(this.later); this.turnNo++; this.showing = false; this.fm1.close(); }
}
