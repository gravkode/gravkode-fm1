// SPDX-License-Identifier: MPL-2.0
// Factory packs put into an FM-1 and taken out again: everything but the page (page.js), so that a test can run it
// against the simulator (terykons/tests/packs_test.py). The pack format: docs/content/packs.md.
//
// What is the owner's stays the owner's:
//   a pattern goes only into a place that is empty, is not on the screen and is not named by the chain or the song;
//   nothing here writes over a pattern or deletes one that is not, byte for byte, the pack's own;
//   the song is replaced only when the owner said so, and the old one is in the undo record before the first write.
// The pattern on the screen may have edits nobody has saved, and over USB they cannot be seen. So that place is never
// written, and never emptied. Which one it is the list of files says (PLAT_FF_OPEN, terykons/files.c), and it is asked
// again right before each write and each delete. The chain stands in the FM-1's settings: saved by itself once the FM-1
// is stopped, untouched for 3 s, and nobody has asked for a file for 3 s (app/buttons.c, settings_autosave). Hence the
// silence before each look: Fm1.look().
import { crc32 } from "../companion/companion.js";
import { zip, unzip } from "../companion/zip.js";

export const FORMAT = "terykons-pack", UNDO = "terykons-pack-undo", VERSION = 1;
export const PLACES = 16, ROOM = 7936, SONG_SIZE = 200, ROWS = 64;
export const QUIET_MS = 5500;                   // 3000 of no requests, two looks 500 apart, and some to spare
const BUSY_MS = 90000, SNG1 = 0x31474e53;
const TRACKS = ["S1", "S2", "S3", "S4", "D1", "D2", "D3", "D4"];
const SET = { size: 1764, magic: 0x47525639, chainN: 1580, chain: 1581 };   // settings_t (app/state.c)
const OP_LIST = 0, OP_BEGIN = 3, OPEN = 16;

// what went wrong, as a word of the page's list and what to put into it
export class PackError extends Error {
  constructor(code, data = {}) { super(code + (Object.keys(data).length ? " " + JSON.stringify(data) : "")); this.code = code; this.data = data; }
}
const bad = (code, data) => { throw new PackError(code, data); };
const u32 = (b, o) => (b[o] | b[o + 1] << 8 | b[o + 2] << 16 | b[o + 3] << 24) >>> 0;
const p32 = (v) => [v & 255, v >>> 8 & 255, v >>> 16 & 255, v >>> 24 & 255];
const same = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);
export const base64 = (b) => btoa(String.fromCharCode(...b));
export const bytes = (s) => Uint8Array.from(atob(s), (c) => c.charCodeAt(0));

export function newEnough(have, needs) {        // "1.7.0-dev" is 1.7.0; "DEV" (a simulator, the emulator, one's own build) passes
  if (have === "DEV") return true;
  const n = (v) => (/^(\d+)\.(\d+)(?:\.(\d+))?/.exec(v) || []).slice(1).map((x) => +(x || 0));
  const a = n(have), b = n(needs);
  if (!a.length || !b.length) return false;
  for (let i = 0; i < 3; i++) if (a[i] !== b[i]) return a[i] > b[i];
  return true;
}

// ------------------------------------------------------------------ the files
const text = (d) => { try { return JSON.parse(new TextDecoder().decode(d)); } catch (_) { return null; } };
const whole = (v, a, b) => Number.isInteger(v) && v >= a && v <= b;

// a zip's bytes -> { undo: record } or { pack: { id, title, needs, patterns: [{ id, name, size, crc, data }], song } }
export async function open(data) {
  let entries;
  try { entries = await unzip(data); } catch (_) { bad("not_pack"); }
  const at = (n) => entries.find((e) => e.name === n);
  const u = at("undo.json") && text(at("undo.json").data);
  if (u && u.format === UNDO) return { undo: undoRecord(u) };
  const m = at("pack.json") && text(at("pack.json").data);
  if (!m || m.format !== FORMAT) bad("not_pack");
  if (m.version !== VERSION) bad("newer_pack");
  const ids = new Set(), list = Array.isArray(m.patterns) ? m.patterns : [];
  if (!list.length || list.length > PLACES || !/^[\w-]{1,40}$/.test(m.id) || typeof m.title !== "string" || typeof m.needs !== "string") bad("not_pack");
  const patterns = list.map((p) => {
    const e = at(p.file);
    if (!e || ids.has(p.id) || !e.data.length || e.data.length > ROOM || e.data.length !== p.size || e.crc !== parseInt(p.crc32, 16)) bad("damaged");
    ids.add(p.id);
    return { id: p.id, name: String(p.name || p.id).slice(0, 40), size: e.data.length, crc: e.crc, data: e.data };
  });
  let song = null;
  if (m.song) {
    const rows = m.song.rows;
    if (!Array.isArray(rows) || !whole(rows.length, 1, ROWS) || !["LOOP", "STOP"].includes(m.song.at_end)) bad("damaged");
    song = { stop: m.song.at_end === "STOP", rows: rows.map((r) => {
      const mute = (r.mute || []).map((t) => TRACKS.indexOf(t));
      if (!ids.has(r.pattern) || !whole(r.repeats, 1, 32) || mute.includes(-1)) bad("damaged");
      return { pattern: r.pattern, repeats: r.repeats, mute: mute.reduce((a, t) => a | 1 << t, 0) };
    }) };
  }
  return { pack: { id: m.id, title: m.title.slice(0, 60), needs: m.needs, patterns, song } };
}

export function songBytes(song, places) {       // the song's file, its patterns in these places: Map(id -> 1..16)
  const b = new Uint8Array(SONG_SIZE);
  b.set([...p32(SNG1), song.rows.length, song.stop ? 1 : 0]);
  song.rows.forEach((r, i) => b.set([places.get(r.pattern) - 1, r.repeats, r.mute], 8 + 3 * i));
  return b;
}
export function songPlaces(b) {                 // the places (1..16) a song's file names
  return new Set(b.length === SONG_SIZE && u32(b, 0) === SNG1 ? Array.from({ length: Math.min(b[4], ROWS) }, (_, i) => b[8 + 3 * i] + 1) : []);
}
const songRows = (b) => b.length === SONG_SIZE ? b[4] : 0;

// ------------------------------------------------------------------ the FM-1
export class Fm1 {
  // c: base's Companion. sleep, now: a test has the simulator's clock instead. onwait(true): the FM-1 plays, stop it
  constructor(c, hello, { sleep = (ms) => new Promise((r) => setTimeout(r, ms)), now = () => Date.now(), onwait = () => {} } = {}) {
    Object.assign(this, { c, hello, sleep, now, onwait, last: -Infinity, files: null });
  }
  fit(needs) {                                  // a PackError unless it is a Terykons that can take packs
    if (this.hello.name !== "TERYKONS" || !this.hello.services.includes("files")) bad("other", { name: this.hello.name });
    if (needs && !newEnough(this.hello.appVersion, needs)) bad("old", { have: this.hello.appVersion, needs });
  }
  async ask(fn) {                               // one of the companion's calls; a cable pulled is always "lost"
    try { return await fn(); }
    catch (e) {
      if (e instanceof PackError || e.code === "busy" || e.code === "failed" || e.code === "nofile") throw e;
      throw new PackError("lost");
    } finally { this.last = this.now(); }
  }
  async patient(fn) {                           // the same, waiting while the FM-1 plays
    const until = this.now() + BUSY_MS;
    let told = false;
    for (;;) {
      try {
        const r = await this.ask(fn);
        if (told) this.onwait(false);
        return r;
      } catch (e) {
        if (e.code !== "busy") throw e;
        if (this.now() > until) { this.onwait(false); throw new PackError("playing"); }
        if (!told) { told = true; await this.sleep(300); } else { this.onwait(true); await this.sleep(700); }
      }
    }
  }
  sum(i) { return this.ask(() => this.c.sum(i)); }
  async open(i) {                               // is it the one on the FM-1's screen?
    const [st, b] = await this.ask(() => this.c.fileOp(OP_LIST, i));
    if (st) throw new PackError("failed");
    return !!(b[3] & OPEN);
  }
  // it takes a write now? A song's start asked for and never followed: the FM-1 keeps its song (device/companion.c, CF_BEGIN)
  async stopped() {
    for (let t = 0; t < 4; t++) {
      const [st] = await this.ask(() => this.c.fileOp(OP_BEGIN, this.song, [...p32(SONG_SIZE), 0, 0, 0, 0]));
      if (st !== 1) return true;
      await this.sleep(250);
    }
    return false;
  }
  // everything a plan needs, read after a silence -> { places: [{ place, size, crc }], song, screen, chain }
  async look() {
    if (!this.files) {
      const all = await this.ask(() => this.c.files()), at = (n) => { const f = all.find((x) => x.name === n); return f ? f.index : bad("other", { name: this.hello.name }); };
      this.files = Array.from({ length: PLACES }, (_, i) => at("pattern" + String(i + 1).padStart(2, "0")));
      this.song = at("song");
      this.settings = at("settings");
    }
    if (!await this.stopped()) bad("playing");
    const quiet = this.last + QUIET_MS - this.now();
    if (quiet > 0) await this.sleep(quiet);
    const s = await this.ask(() => this.c.read(this.settings));
    if (s.length < SET.size || u32(s, 0) !== SET.magic) bad("newer_fm1");
    const places = [];
    let screen = 0;
    for (let i = 0; i < PLACES; i++) {
      places.push({ place: i + 1, ...await this.sum(this.files[i]) });
      if (await this.open(this.files[i])) screen = i + 1;
    }
    if (!screen) bad("old", { have: this.hello.appVersion, needs: "1.7.0" });      // (before 1.7 the FM-1 did not tell)
    const song = await this.ask(() => this.c.read(this.song));
    if (!await this.stopped()) bad("playing");
    return { places, song, screen, chain: Array.from(s.subarray(SET.chain, SET.chain + Math.min(s[SET.chainN], PLACES)), (v) => v + 1) };
  }
  async put(i, data, onProgress) {              // a file written and read back by its CRC-32
    const crc = crc32(data), there = async () => { const s = await this.sum(i); return s.size === data.length && s.crc === crc; };
    try { await this.patient(() => this.c.write(i, data, onProgress)); }
    catch (e) {                                 // (its last answer lost, the file may be in all the same)
      if (e.code !== "failed" || !await there()) throw e;
    }
    if (!await there()) throw new PackError("failed");
  }
  async setSong(b) { if (b.length) await this.put(this.song, b); else await this.patient(() => this.c.remove(this.song)); }
}

// ------------------------------------------------------------------ the plan
// where each of the pack's patterns would go. ids: only these; replaceSong: the owner said so; records: the undo
// records there are; demos: the CRC-32s of the demos an FM-1 comes with
export function plan(pack, now, { ids = null, replaceSong = false, records = [], demos = [] } = {}) {
  const want = pack.patterns.filter((p) => !ids || ids.includes(p.id));
  const why = new Map();                        // empty, and yet spoken for: the place -> by what
  for (const r of records) if (r.song) for (const p of songPlaces(bytes(r.song.before))) why.set(p, "song");
  for (const p of songPlaces(now.song)) why.set(p, "song");
  for (const p of now.chain) why.set(p, "chain");
  why.set(now.screen, "screen");
  const empty = now.places.filter((p) => !p.size).map((p) => p.place), free = empty.filter((p) => !why.has(p)), used = new Set();
  const places = want.map(({ id, name, size, crc }) => {      // (in already, from an install cut short: that one is taken)
    const h = now.places.find((p) => p.size === size && p.crc === crc && !used.has(p.place));
    if (h) used.add(h.place);
    return { id, name, size, crc, place: h ? h.place : 0, have: !!h };
  });
  let k = 0;
  for (const p of places) if (!p.have) p.place = free[k++] || 0;
  const short = places.filter((p) => !p.place).length;
  let song = null;
  if (pack.song && !ids && !short) {
    const data = songBytes(pack.song, new Map(places.map((p) => [p.id, p.place]))), was = songRows(now.song), there = same(data, now.song);
    song = { data, rows: pack.song.rows.length, was, there, put: !there && (!was || replaceSong) };
  }
  return { places, free, short, song, spoken: empty.filter((p) => why.has(p)).map((p) => ({ place: p, why: why.get(p) })),
    demos: now.places.filter((p) => p.size && demos.includes(p.crc.toString(16).padStart(8, "0"))).map((p) => p.place) };
}
export const nothingToDo = (p) => !p.short && p.places.every((x) => x.have) && !(p.song && p.song.put);
// two plans that do the same: the one shown is the one done, or the page shows the new one first
export const samePlan = (a, b) => JSON.stringify([a.places, a.short, a.song && [a.song.put, a.song.was]]) === JSON.stringify([b.places, b.short, b.song && [b.song.put, b.song.was]]);

// ------------------------------------------------------------------ the undo record
function undoRecord(u) {
  if (u.version !== VERSION) bad("newer_pack");
  const ok = Array.isArray(u.places) && u.places.every((p) => whole(p.place, 1, PLACES) && whole(p.size, 1, ROOM) && whole(p.crc, 0, 0xffffffff)) && /^[\w-]{1,40}$/.test(u.pack);
  if (!ok) bad("damaged");
  if (u.song) for (const s of [u.song.before, u.song.after]) {
    let b = null;
    try { b = bytes(s); } catch (_) { bad("damaged"); }
    if (b.length && (b.length !== SONG_SIZE || u32(b, 0) !== SNG1)) bad("damaged");
  }
  return { format: UNDO, version: VERSION, pack: u.pack, title: String(u.title || u.pack).slice(0, 60), made: String(u.made || ""), song: u.song ? { before: u.song.before, after: u.song.after } : null,
    places: u.places.map((p) => ({ place: p.place, name: String(p.name || "").slice(0, 40), size: p.size, crc: p.crc })) };
}
// what an install by this plan leaves to take back: with what an earlier one (cut short, or of other patterns) left
export function record(pack, p, now, earlier, made) {
  const mine = new Map();
  for (const x of earlier ? earlier.places : []) if (now.places[x.place - 1].crc === x.crc && now.places[x.place - 1].size === x.size) mine.set(x.place, x);
  for (const x of p.places) if (!x.have) mine.set(x.place, { place: x.place, name: x.name, size: x.size, crc: x.crc });
  const song = p.song && p.song.put ? { before: base64(now.song), after: base64(p.song.data) } : earlier ? earlier.song : null;
  return { format: UNDO, version: VERSION, pack: pack.id, title: pack.title, made, places: [...mine.values()].sort((a, b) => a.place - b.place), song };
}
// the record as a file. The old song is in it as Companion's own backups have it, so that Companion can put it back too
export function undoFile(r, hello, when = new Date()) {
  const json = (v) => new TextEncoder().encode(JSON.stringify(v, null, 1) + "\n"), out = [{ name: "undo.json", data: json(r) }];
  if (r.song) {
    const b = bytes(r.song.before);
    out.push({ name: "fm1-companion.json", data: json({ format: "fm1-companion-backup", version: 1, identity: hello.identity, name: hello.name, appVersion: hello.appVersion, made: r.made,
      files: [{ name: "song", kind: "project", size: b.length }] }) }, { name: "files/song", data: b });
  }
  return zip(out, when);
}
// the records of this browser: { all() -> [record], get(id), set(record) -> false if it cannot, del(id) }
export function shelf(storage, prefix = "terykons-pack-undo:") {
  const read = (s) => { try { return undoRecord(JSON.parse(s)); } catch (_) { return null; } };
  const guard = (fn, or) => { try { return fn(); } catch (_) { return or; } };
  return {
    all: () => guard(() => Object.keys(storage).filter((k) => k.startsWith(prefix)).map((k) => read(storage.getItem(k))).filter(Boolean), []),
    get: (id) => guard(() => read(storage.getItem(prefix + id)), null),
    set: (r) => guard(() => { storage.setItem(prefix + r.pack, JSON.stringify(r)); return true; }, false),
    del: (id) => guard(() => { storage.removeItem(prefix + id); return true; }, false),
  };
}

// ------------------------------------------------------------------ in
// The plan done. keep(file, kept): the undo file handed over before the first write, kept: the browser has the record
// too. onProgress(bytes, of, the pattern, none: the song). Whatever fails, what was put in is taken out again (PackError "undone"); with the cable
// out it cannot be, and stays in the record: "lost", then the same install goes on, or undo takes it out.
export async function install(fm1, pack, p, now, { store, keep = async () => {}, onProgress = () => {}, made = new Date() }) {
  if (p.short) bad("short", { n: p.short });
  const earlier = store.get(pack.id), r = record(pack, p, now, earlier, made.toISOString()), kept = store.set(r);
  await keep(undoFile(r, fm1.hello, made), kept);
  const todo = p.places.filter((x) => !x.have), all = todo.reduce((s, x) => s + x.size, 0) + (p.song && p.song.put ? SONG_SIZE : 0), done = [];
  let at = 0, sung = false;
  try {
    for (const x of todo) {
      const i = fm1.files[x.place - 1];
      if ((await fm1.sum(i)).size || await fm1.open(i)) bad("changed", { place: x.place });   // (it was empty, and not on the screen, when the plan was made)
      done.push(x);
      await fm1.put(i, pack.patterns.find((q) => q.id === x.id).data, (n) => onProgress(at + n, all, x));
      at += x.size;
    }
    if (p.song && p.song.put) {
      const s = await fm1.sum(fm1.song);
      if (s.size !== now.song.length || (s.size && s.crc !== crc32(now.song))) bad("changed_song");
      sung = true;
      onProgress(at, all, null);
      await fm1.setSong(p.song.data);
    }
  } catch (e) {
    if (e.code === "lost") throw e;
    try {
      if (sung) {
        const s = await fm1.sum(fm1.song);
        if (s.size === SONG_SIZE && s.crc === crc32(p.song.data)) await fm1.setSong(now.song);
      }
      for (const x of done) await takeOut(fm1, x);
    } catch (_) { throw new PackError("half", { why: e.code }); }       // (the record stays: Undo takes the rest)
    if (earlier) store.set(earlier); else store.del(pack.id);
    throw new PackError("undone", { why: e.code, ...e.data });
  }
  return { record: r, kept };
}
async function takeOut(fm1, x) {                // a pattern deleted only while it is, byte for byte, the pack's, and not on the screen
  const i = fm1.files[x.place - 1], s = await fm1.sum(i);
  if (s.size !== x.size || s.crc !== x.crc || await fm1.open(i)) return false;
  await fm1.patient(() => fm1.c.remove(i));
  return true;
}

// ------------------------------------------------------------------ out
// what undo would do -> { take: [place], keep: [{ place, why }], song: "back" | "empty" | "stays" | null }
export function undoPlan(r, now) {
  let song = null, after = now.song;
  if (r.song) {
    const before = bytes(r.song.before);
    if (same(now.song, bytes(r.song.after))) { song = before.length ? "back" : "empty"; after = before; }
    else if (!same(now.song, before)) song = "stays";
  }
  const sung = songPlaces(after), take = [], keep = [];
  for (const x of r.places) {
    const n = now.places[x.place - 1];
    if (!n.size) continue;                      // (gone already)
    const why = n.size !== x.size || n.crc !== x.crc ? "changed" : now.screen === x.place ? "screen" : sung.has(x.place) ? "song" : now.chain.includes(x.place) ? "chain" : "";
    if (why) keep.push({ place: x.place, why }); else take.push(x.place);
  }
  return { take, keep, song };
}
export async function undo(fm1, r, u, { store, onProgress = () => {} }) {
  const n = u.take.length + (u.song === "back" || u.song === "empty" ? 1 : 0);
  let k = 0;
  if (u.song === "back" || u.song === "empty") {   // the song first: none names a pattern that is gone
    const s = await fm1.sum(fm1.song);
    if (s.size === SONG_SIZE && s.crc === crc32(bytes(r.song.after))) await fm1.setSong(bytes(r.song.before));
    onProgress(++k, n);
  }
  for (const place of u.take) { await takeOut(fm1, r.places.find((x) => x.place === place)); onProgress(++k, n); }
  // another pack put in after this one has this one's song as the one before: now the one before both
  let song = u.song === "stays" ? r.song : null;    // (the song is another by now and stays; the one before is not forgotten)
  if (r.song) for (const o of store.all()) if (o.pack !== r.pack && o.song && o.song.before === r.song.after) { store.set({ ...o, song: { ...o.song, before: r.song.before } }); song = null; }
  const left = r.places.filter((x) => u.keep.some((y) => y.place === x.place && y.why !== "changed"));
  if (left.length || song) store.set({ ...r, places: left, song }); else store.del(r.pack);
  return left.length;
}
