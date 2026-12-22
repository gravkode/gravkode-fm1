// SPDX-License-Identifier: MPL-2.0
/* The lesson bridge: a page of the site drives the browser emulator (emu/, fm1-base's page as it is) in an iframe and
 * reads the FM-1's real state, for lessons that check themselves. Same origin only. docs/audit/web.md, part 3.
 *
 *   import { Lesson } from "../lesson/bridge.js";
 *   const fm1 = new Lesson(iframe);            // the emulator loads (off)
 *   await fm1.start();                         // Switch on: call it from a click (browsers start sound on one only)
 *   fm1.highlight("PLAY");                     // a ring round a control; highlight() takes it away
 *   await fm1.waitFor({ playing: true });      // the FM-1 plays: whoever pressed PLAY
 *   await fm1.press("SEQ"); await fm1.turn("KNOB1", -5); await fm1.press("W1", 200);
 *   await fm1.loadPattern(bytes, 1); await fm1.reset(); fm1.mute(true); fm1.close();
 *   await fm1.keep("a"); await fm1.back("a");  // the whole FM-1 as it was, sound and all (lesson_worklet.js)
 *   await fm1.run([[0, "enc", 0, 3], [400]]);  // input played at once and unheard, by the FM-1's own clock
 *   const fm1 = new Lesson(iframe, { from: { settings, files, pattern } });   // an FM-1 that has something in it already
 *   fm1.stick(["HOME"]);                       // one click holds these down, another lets go (for one hand and a mouse)
 *   const off = fm1.on("said", ({ text }) => ...);      // events: said, state, frame, ready, input
 *
 * CONTROLS  FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCT- OCT+, MASTER SELECT PRESETS ALGORITHM KNOB1..KNOB4,
 *           the white keys W1..W16 and the black B1..B11, from the left.
 * WHERE THE STATE COMES FROM  Nothing is guessed from the picture. The worklet's frames (30 a second) bring the lights
 *           as the firmware sets them and what it says to a screen reader (fm1-reader's SAY frames: every page, every
 *           knob's value, PLAY, STOP). Saved patterns are read and written as files (companion/companion.js).
 * CONDITIONS (waitFor) all of the fields given:
 *   playing: true|false   page: "MIXER"   track: "D1"   stepMode: true|false   recording: true|false
 *   steps: [1, 5, 9, 13]  the steps on, of the 16 on the keys (step mode, its grid on the screen), exactly these
 *   light: "SAVE", is: "lit"|"blinking"|"off"
 *   said: "STEP ON"       heard since waitFor began; match: "^TEMPO 1[34]" a regular expression
 *   any: [cond, cond]     or a function (state, event) => boolean
 * The visitor's own emulator (its settings and patterns, kept in this browser) is neither read nor changed. */
import { Companion } from "../companion/companion.js";

const EMU = new URL("../emu/", import.meta.url).href;
const KNOBS = ["MASTER", "SELECT", "PRESETS", "ALGORITHM", "KNOB1", "KNOB2", "KNOB3", "KNOB4"];   // the page's order
const BUTTONS = ["OCT-", "OCT+", "FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC"];
const BIT = { FX: 0, SEL: 1, ENV: 2, LFO: 3, EDIT: 4, GLO: 5, HOME: 6, SAVE: 7, ARP: 8, SEQ: 9, PLAY: 10, REC: 11,
              "OCT-": 12, "OCT+": 13 };                                          // plat.h B_*
const WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26];        // the keys' numbers, W1..W16
const BLACK = [1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25];                          // B1..B11
const READER = [0x7d, 0x53, 0x52], HELLO = [...READER, 1, 1], WHERE = [...READER, 3];
const BEAT_MS = 2500;                      // a blinking light's longest dark: a beat at the slowest tempo, and some
const CSS = `
.hit.lesson { box-shadow: 0 0 0 4px #ffd23f, 0 0 22px 8px rgba(255, 210, 63, .65); }
@media (prefers-reduced-motion: no-preference) { .hit.lesson { animation: lesson 1.1s ease-in-out infinite alternate; } }
@keyframes lesson { to { box-shadow: 0 0 0 7px #ffd23f, 0 0 30px 14px rgba(255, 210, 63, .35); } }
body { padding: 0 !important; background: none !important; }
body > header, #tk-head, #tk-foot, .speak, .turn, #session, #session + .sr, #reset, .midi, .cpu { display: none !important; }`;
const ROLE = { SELECT: 0, ALGORITHM: 1, PRESETS: 2, KNOB1: 3, KNOB2: 4, KNOB3: 5, KNOB4: 6 };   // the worklet's encoders
let count = 0;
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

function where(control) {                  // a control's name -> the group of the page's targets it is in, its place
  let i = BUTTONS.indexOf(control);
  if (i >= 0) return { group: 1, i, btn: BIT[control] };
  i = KNOBS.indexOf(control);
  if (i >= 0) return { group: 0, i, knob: true };
  const m = /^([WB])(\d+)$/.exec(control), keys = m && (m[1] === "W" ? WHITE : BLACK);
  if (m && keys[m[2] - 1] !== undefined) return { group: m[1] === "W" ? 3 : 2, i: m[2] - 1, key: keys[m[2] - 1] };
  throw new Error(`no control ${control}`);
}

/* controls held -> the masks the worklet takes */
export function masks(controls) {
  let buttons = 0, keys = 0;
  for (const c of controls) { const w = where(c); if (w.btn !== undefined) buttons |= 1 << w.btn; else keys |= 1 << w.key; }
  return { buttons, keys };
}
export const role = (knob) => ROLE[knob];
export function named(mask, kind) {         // a mask -> the controls' names
  if (kind === "buttons") return Object.keys(BIT).filter((n) => mask >>> BIT[n] & 1);
  return [...WHITE.map((k, i) => (mask >>> k & 1 ? `W${i + 1}` : "")), ...BLACK.map((k, i) => (mask >>> k & 1 ? `B${i + 1}` : ""))].filter(Boolean);
}

export class Lesson {
  constructor(frame, { url = EMU, from = null } = {}) {
    this.frame = frame;
    this.url = url;
    this.from = from;                      // { settings: bytes, files: { index: bytes } }: what the FM-1 has in it when it starts
    this.ops = new Map();
    this.seq = 0;
    this.held = new Set();                 // the controls down now, whoever holds them
    this.sticky = new Set();
    this.id = ++count;
    this.handlers = new Map();
    this.node = this.ac = null;
    this.loaded = this.load();
  }

  /* ---- the emulator's page: loaded, made ready before Switch on */
  load() {
    this.state = { on: false, playing: false, recording: false, stepMode: false, page: "", track: "", steps: null, said: "" };
    this.lit = {};                         // a light: { on, at (last lit), changes }
    this.kept = new Map();                 // what keep() kept: the state read then
    this.shown = null;
    this.quiet = 0;
    return new Promise((resolve, reject) => {
      this.frame.addEventListener("load", () => {
        try { this.prepare(); resolve(); } catch (e) { reject(e); }
      }, { once: true });
      if (this.frame.src === this.url) this.win.location.reload(); else this.frame.src = this.url;
    });
  }
  get win() { return this.frame.contentWindow; }
  get doc() { return this.frame.contentDocument; }
  prepare() {
    const w = this.win, me = this;
    for (const f of ["switchOn", "holdDown", "letGo", "turn", "send", "loadStore", "saveStore"])
      if (typeof w[f] !== "function") throw new Error(`not the emulator's page as this bridge knows it: no ${f}()`);
    const first = this.from && this.from.settings;       // a fresh FM-1 each time, or from: the visitor's own stays as it is
    w.loadStore = () => (first ? { 0: first.slice().buffer } : {});
    w.saveStore = () => {};
    const db = w.IDBFactory.prototype, open = db.open, own = `lesson${this.id}-`;    // the same for the patterns, which
    db.open = function (name, ...v) { return open.call(this, own + name, ...v); };   // the emulator's part "data" keeps
    w.indexedDB.deleteDatabase(own + "fm1-emu");
    const Node = w.AudioWorkletNode, Context = w.AudioContext;
    w.AudioContext = class extends Context {      // (resumed at once, still inside the click: Safari asks for that)
      constructor(...a) { super(...a); me.ac = this; this.resume().catch(() => {}); }
    };
    const port = w.AudioWorklet.prototype, add = port.addModule;       // the worklet's side of this file, after the emulator's parts
    port.addModule = function (url, ...more) {
      const p = add.call(this, url, ...more);
      return /(^|\/)app_worklet\.js/.test(url) ? p.then(() => add.call(this, new URL("lesson_worklet.js", import.meta.url).href)) : p;
    };
    w.AudioWorkletNode = class extends Node {
      constructor(...a) {
        super(...a);
        me.node = this;
        me.out = this.context.createGain();
        this.port.addEventListener("message", (e) => me.message(e.data));
        const post = this.port.postMessage.bind(this.port);
        this.port.postMessage = (m, ...more) => { me.input(m); post(m, ...more); };
      }
      connect(to, ...more) { super.connect(me.out); return me.out.connect(to, ...more); }     // (a gain of its own, for run)
    };
    for (const type of ["pointerdown", "keydown", "click"]) this.doc.addEventListener(type, (e) => this.grab(e), true);
    this.doc.head.append(Object.assign(this.doc.createElement("style"), { textContent: CSS }));
    const fit = () => { this.frame.style.height = `${this.doc.body.scrollHeight}px`; };
    new w.ResizeObserver(fit).observe(this.doc.body);
    fit();
  }
  /* Switch on. From a click (the emulator's own button works too: ready then says so) */
  async start() {
    if (!this.node) {
      if (!this.win || typeof this.win.switchOn !== "function") await this.loaded;
      this.win.switchOn();
    }
    await this.waitFor((s) => s.on, { timeout: 20000 });
    if (this.from && this.from.files && !this.filled) {            // (the pattern on the screen would be saved over its file: another first)
      this.filled = true;
      this.hush(true);
      const files = Object.entries(this.from.files), taken = files.map(([i]) => +i).filter((i) => i < 16), pattern = this.from.pattern ? this.from.pattern - 1 : taken[0];
      const free = [...Array(16).keys()].reverse().find((i) => i !== pattern && !taken.includes(i));
      if (pattern !== undefined && free !== undefined) await this.choosePattern(free + 1);
      for (const [i, bytes] of files) await this.files.write(+i, bytes);
      if (pattern !== undefined) await this.choosePattern(pattern + 1);
      await sleep(300);
      this.hush(false);
    }
  }
  send(m) { this.node.port.postMessage(m); }
  /* what goes to the FM-1 from the panel, the keyboard or this file: event "input", { down, up, knob, n } */
  input(m) {
    if (m.type === "enc") { this.emit("input", { knob: Object.keys(ROLE).find((k) => ROLE[k] === m.role), n: m.n }); return; }
    if (m.type !== "buttons" && m.type !== "keys") return;
    const now = named(m.mask, m.type), mine = (c) => (m.type === "buttons") === (c in BIT);
    const down = now.filter((c) => !this.held.has(c)), up = [...this.held].filter((c) => mine(c) && !now.includes(c));
    for (const c of up) this.held.delete(c);
    for (const c of down) this.held.add(c);
    if (down.length || up.length) this.emit("input", { down, up });
  }
  /* sticky controls: held by one click (or Enter), let go by the next */
  stick(controls = []) {
    for (const c of this.sticky) if (!controls.includes(c)) this.up(c);
    this.sticky = new Set(controls);
  }
  grab(e) {
    if (!this.sticky.size || e.type === "keydown" && ![" ", "Enter"].includes(e.key)) return;
    for (const c of this.sticky) {
      if (!this.target(c).hit.contains(e.target)) continue;
      e.preventDefault();
      e.stopImmediatePropagation();
      const now = performance.now(), after = e.type === "click" && now - (this.grabbed || -1e9) < 1000;
      if (e.type !== "click") this.grabbed = now;                // (a click with no pointer before it is a screen reader's)
      if (e.repeat || after) return;
      if (this.held.has(c)) this.up(c); else this.down(c);
      return;
    }
  }
  release() {                              // everything let go
    this.stick();
    this.win.letGoKeys();
    for (const c of [...this.held]) this.up(c);
  }

  /* ---- the whole FM-1 kept, put back; input played at once (lesson_worklet.js) */
  op(m) {
    const seq = ++this.seq;
    return new Promise((resolve, reject) => { this.ops.set(seq, resolve); this.gone = reject; this.send({ type: "app", part: "lesson", seq, ...m }); });
  }
  async keep(id) { await this.op({ op: "keep", id }); this.kept.set(id, { ...this.state }); }
  drop(id) { if (id === undefined) this.kept.clear(); else this.kept.delete(id); return this.op({ op: "drop", id }); }
  async back(id) {
    if (!this.kept.has(id)) throw new Error(`nothing kept as ${id}`);
    this.release();
    await sleep(60);
    await this.op({ op: "back", id });
    this.win.syncButtons();
    this.lit = {};
    this.stopped = 0;
    this.set({ ...this.kept.get(id), on: true });
    const knob = this.target("MASTER").hit;                         // (MASTER is where the visitor's is)
    this.send({ type: "master", value: Math.round(+knob.getAttribute("aria-valuenow") * 40.96) });
    this.ask();
  }
  async run(events) {
    this.release();
    this.hush(true);
    this.running = true;
    try { await this.op({ op: "run", events, hello: HELLO }); } finally { this.running = false; this.hush(false); }
    this.ask();
  }
  hush(on) { if (this.out) this.out.gain.setTargetAtTime(on ? 0 : 1, this.ac.currentTime, on ? .003 : .02); }

  /* ---- what the FM-1 shows and says */
  message(m) {
    if (m.type === "app" && m.part === "lesson") {
      const f = this.ops.get(m.done);
      this.ops.delete(m.done);
      if (f) f(m.ok);
      return;
    }
    if (m.type === "app" && m.part === "midi") {
      for (const msg of m.msgs || []) for (const f of this.midi || []) f({ data: msg });
      return;
    }
    if (m.type !== "frame") return;
    const s = this.state, now = performance.now();
    if (!s.on) {
      s.on = true;
      this.send({ type: "sysex", bytes: HELLO });   // (the page says HELLO too, unless its reader is off: always here)
      this.hello = setInterval(() => this.send({ type: "sysex", bytes: HELLO }), 2000);
      this.emit("ready", {});
    }
    for (const [name, bit] of Object.entries(BIT)) {
      const on = !!(m.buttons >>> bit & 1), l = this.lit[name] || (this.lit[name] = { on, at: on ? now : -1e9, changes: [] });
      if (on !== l.on) l.changes = [...l.changes.filter((t) => now - t < BEAT_MS), now];
      if (on) l.at = now;
      l.on = on;
    }
    const red = now - this.lit.REC.at < 1000;                    // (REC blinks while it records)
    if (this.lit.PLAY.on && !red && !s.recording && !this.stopped) this.set({ playing: true });
    if (!this.lit.PLAY.on && s.playing && now - this.lit.PLAY.at > BEAT_MS) this.set({ playing: false });
    if (red !== s.recording) this.set({ recording: red });
    if (this.stopped && now - this.stopped > 400) this.stopped = 0;
    this.set({ stepMode: now - this.lit.SEQ.at < 600 });          // (SEQ: lit, or blinking twice a second)
    this.steps(m.keys >>> 0, now);
    if (m.said) this.hear(m);
    this.emit("frame", m);
  }
  /* step mode on its own page (SEQ; HOME before 1.6): a lit white key is a step on, but the one playing, which is the other way round: a set of
   * lights seen twice in a row at rest, or the steps lit most of the time while it plays */
  steps(keys, now) {
    const s = this.state;
    if (!s.stepMode || !/^(HOME|SEQ)$/.test(s.page)) { this.seen = []; if (s.steps) this.set({ steps: null }); return; }
    const span = s.playing ? 1500 : 120;
    this.seen = [...(this.seen || []).filter((x) => now - x.at < span), { at: now, keys }];
    if (now - this.seen[0].at < span * 0.6) return;
    const on = WHITE.map((k, i) => (this.seen.filter((x) => x.keys >>> k & 1).length * 2 > this.seen.length ? i + 1 : 0)).filter(Boolean);
    if (String(on) !== String(s.steps)) this.set({ steps: on });
  }
  hear(m) {
    const bytes = m.said, keep = [];
    for (let i = 0; i < bytes.length; i++) {
      if (bytes[i] !== 0xf0) continue;
      const end = bytes.indexOf(0xf7, i);
      if (end < 0) break;
      const f = bytes.subarray(i + 1, end), whole = bytes.subarray(i, end + 1);
      i = end;
      if (!READER.every((b, k) => f[k] === b) || f[3] !== 16) { keep.push(...whole); continue; }
      const text = String.fromCharCode(...f.subarray(5));
      if (this.quiet && text.startsWith("TERYKONS. ")) this.quiet--;   // (asked by ask(): the page's reader needn't say it)
      else keep.push(...whole);
      this.said(text);
    }
    m.said = Uint8Array.from(this.running ? [] : keep);
  }
  said(text) {
    const s = this.state, all = /\. TRACK (\w\d)\. TEMPO (\d+)\. PAGE (.+?)\. PRESET (.+?)(?:\. MIDI IN|$)/.exec(text);
    let m;
    if (all) this.set({ track: all[1], tempo: +all[2], page: all[3], preset: all[4] });
    else if ((m = /^PAGE (.*?[A-Z].*?)(?:, \d+ OF \d+)?$/.exec(text))) this.set({ page: m[1] });     // (PAGE 2 is the steps 17 to 32)
    else if ((m = /^HOME (\w\d)$/.exec(text))) this.set({ page: "HOME", track: m[1] });
    else if ((m = /^TEMPO (\d+)$/.exec(text))) this.set({ tempo: +m[1] });
    else if (/^PLAY( LINK| MIDI CLOCK)?$/.test(text)) { this.stopped = 0; this.set({ playing: true }); }
    else if (/^STOP( LINK)?$/.test(text)) { this.stopped = performance.now(); this.set({ playing: false }); }
    s.said = text;
    this.emit("said", { text });
    if (/^([SD]\d |STEP (ON|OFF)$|ALGO )/.test(text)) this.ask();   // (a track chosen, or one muted; SEQ and ALGORITHM, which go to a page without naming it)
  }
  /* the whole screen asked for, quietly: state.track, tempo, page, preset as they are now */
  ask() { this.quiet++; this.send({ type: "sysex", bytes: WHERE }); }
  set(part) {
    const s = this.state, changed = Object.keys(part).filter((k) => String(s[k]) !== String(part[k]));
    if (!changed.length) return;
    Object.assign(s, part);
    this.emit("state", { changed, state: s });
  }
  light(name) {                            // "lit", "blinking" (on and off within a beat) or "off"
    const l = this.lit[name], now = performance.now();
    if (!l) return "off";
    return l.changes.filter((t) => now - t < BEAT_MS).length >= 3 ? "blinking" : l.on ? "lit" : "off";
  }

  /* ---- events, conditions */
  on(event, fn) {
    if (!this.handlers.has(event)) this.handlers.set(event, new Set());
    this.handlers.get(event).add(fn);
    return () => this.handlers.get(event).delete(fn);
  }
  emit(event, detail) { for (const fn of this.handlers.get(event) || []) fn(detail); }
  holds(c, e = {}) {
    if (typeof c === "function") return !!c(this.state, e);
    if (c.any) return c.any.some((x) => this.holds(x, e));
    for (const [k, v] of Object.entries(c)) {
      if (k === "is") continue;
      if (k === "said" ? e.text !== v : k === "match" ? !(e.text !== undefined && new RegExp(v).test(e.text)) :
          k === "light" ? this.light(v) !== (c.is || "lit") : String(this.state[k]) !== String(v)) return false;
    }
    return true;
  }
  /* resolves once cond holds (at once, if it does now); timeout ms (0: never), signal: an AbortSignal */
  waitFor(cond, { timeout = 0, signal } = {}) {
    return new Promise((resolve, reject) => {
      let late = 0;
      const offs = [];
      const end = (f, v) => { clearTimeout(late); offs.forEach((o) => o()); f(v); };
      const look = (e) => { if (this.holds(cond, e)) end(resolve, { ...this.state }); };
      offs.push(this.on("said", look), this.on("state", look), this.on("frame", () => look()));
      if (timeout) late = setTimeout(() => end(reject, new Error("waitFor: too late")), timeout);
      if (signal) signal.addEventListener("abort", () => end(reject, new Error("waitFor: given up")), { once: true });
      look();
    });
  }

  /* ---- the panel */
  target(control) {
    const c = where(control);
    return { ...c, hit: this.doc.querySelectorAll("#controls > [role=group]")[c.group].children[c.i] };
  }
  highlight(...controls) {
    const were = String(this.shown || "");
    for (const h of this.doc.querySelectorAll(".hit.lesson")) h.classList.remove("lesson");
    for (const c of controls) this.target(c).hit.classList.add("lesson");
    this.shown = controls;
    if (!controls.length || String(controls) === were) return;     // on a phone the panel is wider than the page: scrolled to the first
    const box = this.doc.querySelector(".devicebox"), hit = this.target(controls[0]).hit;
    box.scrollTo({ left: hit.offsetLeft + hit.offsetWidth / 2 - box.clientWidth / 2,
                   behavior: this.win.matchMedia("(prefers-reduced-motion: reduce)").matches ? "auto" : "smooth" });
  }
  down(control) {
    const c = where(control);
    if (c.knob) throw new Error(`${control}: turn it`);
    this.win.holdDown("lesson " + control, c.btn !== undefined ? "btn" : "key", c.btn ?? c.key);
  }
  up(control) { this.win.letGo("lesson " + control); }
  async press(control, ms = 80) {
    this.down(control);
    await sleep(ms);
    this.up(control);
    await sleep(80);                       // (the firmware reads its buttons every 16 ms; the page lets go after 50)
  }
  async turn(control, clicks, every = 30) {
    const c = this.target(control);
    if (!c.knob) throw new Error(`${control}: press it`);
    for (let i = 0; i < Math.abs(clicks); i++) {
      c.hit.dispatchEvent(new this.win.KeyboardEvent("keydown", { key: clicks > 0 ? "ArrowUp" : "ArrowDown", bubbles: true, cancelable: true }));
      await sleep(every);
    }
  }
  mute(on = true) {
    const b = this.doc.getElementById("mute");
    if ((b.getAttribute("aria-pressed") === "true") !== on) b.click();
  }

  /* ---- patterns, as the FM-1's files (pattern01..16): what was saved, seq/seq.h's seq_pattern_t */
  get files() {
    if (!this.companion) {
      const midi = this.midi = new Set();
      this.companion = new Companion({ addEventListener: (t, f) => midi.add(f), removeEventListener: (t, f) => midi.delete(f) },
                                     { send: (data) => this.send({ type: "app", part: "midi", data }) });
    }
    return this.companion;
  }
  async stop() {
    if (!this.state.playing) return;
    await this.press("PLAY");
    await this.waitFor({ playing: false }, { timeout: 4000 });
  }
  /* bytes: a pattern's file (the companion page's backup has them), or its URL; n: the pattern, 1..16, then chosen */
  async loadPattern(bytes, n = 1) {
    if (typeof bytes === "string") bytes = new Uint8Array(await (await fetch(bytes)).arrayBuffer());
    await this.stop();
    await this.files.write(n - 1, bytes);
    await this.choosePattern(n);
  }
  async choosePattern(n) {                 // HOME held, a white key
    this.down("HOME");
    await sleep(120);
    await this.press(`W${n}`);
    this.up("HOME");
    await sleep(120);
  }
  readPattern(n = 1) { return this.files.read(n - 1); }

  /* ---- again from the start (a new FM-1), and away */
  async reset() {
    this.close();
    this.loaded = this.load();
    await this.loaded;
    await this.start();
  }
  close() {
    clearInterval(this.hello);
    this.ops.clear();
    this.filled = false;
    if (this.gone) { this.gone(new Error("closed")); this.gone = null; }
    if (this.ac) this.ac.close().catch(() => {});
    this.node = this.ac = this.out = this.companion = this.midi = null;
    this.state.on = false;
  }
}

/* a pattern's file in words: its tracks' lengths and steps on (seq/seq.h: 8 bytes, then 8 tracks of 4 + 64 x 8) */
export function readSteps(bytes) {
  return Array.from({ length: 8 }, (_, t) => {
    const at = 8 + t * 516, on = [];
    for (let i = 0; i < 64; i++) if (bytes[at + 4 + i * 8]) on.push({ step: i + 1, notes: [...bytes.subarray(at + 6 + i * 8, at + 6 + i * 8 + bytes[at + 5 + i * 8])] });
    return { track: (t < 4 ? "S" : "D") + (t % 4 + 1), length: bytes[at], steps: on };
  });
}
