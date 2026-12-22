// SPDX-License-Identifier: MPL-2.0
// The packs page's logic (terykons/web/packs/logic.js) against the simulator, over the companion's own protocol: the FM-1
// is terykons_host --serve, a USB cable is this file. Run by packs_test.py, which lays the modules out as the site has
// them and makes the flash images:  node packs_test.mjs JOB.json
import { spawn } from "node:child_process";
import { readFileSync, mkdirSync } from "node:fs";
import { createInterface } from "node:readline";
import { pathToFileURL } from "node:url";

const job = JSON.parse(readFileSync(process.argv[2], "utf8"));
const { Companion, crc32, decode, frame } = await import(pathToFileURL(job.site + "/companion/companion.js"));
const { zip, unzip } = await import(pathToFileURL(job.site + "/companion/zip.js"));
const L = await import(pathToFileURL(job.site + "/packs/logic.js"));

const BTN = ["FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC", "OCT-", "OCT+"];
const WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26];
const OP = { list: 0, read: 1, sum: 2, begin: 3, data: 4, commit: 5, remove: 6 };
const PACK = {}, eq = (a, b) => JSON.stringify(a) === JSON.stringify(b);
let fails = 0;

class Sim {                                     // an FM-1 on a cable, its hands and its clock
  constructor(name, image) {
    mkdirSync(`${job.out}/${name}`, { recursive: true });
    this.p = spawn(job.host, ["--serve", `${job.out}/${name}`], { env: { ...process.env, FM1B_FLASH: `${job.images}/${image}.bin` }, stdio: ["pipe", "pipe", "inherit"] });
    Object.assign(this, { clock: 0, held: 0, wait: [], ears: new Set(), chain: Promise.resolve(), hook: null, cable: true, asked: [], out: [] });
    createInterface({ input: this.p.stdout }).on("line", (l) => {
      if (l.startsWith("sx ")) { this.out.push(Uint8Array.from(Buffer.from(l.slice(3), "hex"))); return; }
      if (/^(ok|  ok|FAIL|fail)/.test(l)) this.wait.shift()(l);
    });
    this.input = { addEventListener: (_, f) => this.ears.add(f), removeEventListener: (_, f) => this.ears.delete(f) };
    this.output = { send: (d) => this.send(Uint8Array.from(d)) };
  }
  cmd(line) { return new Promise((r) => { this.wait.push(r); this.p.stdin.write(line + "\n"); }); }
  async run(ms) { this.clock += ms; await this.cmd(`run ${ms}`); this.hear(); }
  hear() { const o = this.out; this.out = []; if (this.cable) for (const m of o) for (const f of [...this.ears]) f({ data: m }); }
  send(d) {
    if (!this.cable) throw new Error("the port is gone");      // (as Web MIDI's send does)
    const a = decode(d), what = a.cmd === 0x61 ? { op: a.body[0], file: a.body[1], at: a.body[0] === OP.data ? a.body[3] | a.body[4] << 8 : 0 } : { op: -1 };
    this.asked.push(what);
    this.chain = this.chain.then(async () => {
      const st = this.hook && await this.hook(what);           // a status in place of the FM-1's own answer, or nothing
      if (!this.cable) return;
      if (st) { this.out.push(frame(0x61, [what.op, st, what.file, 0, 0, 0, 0, 0, 0, 0, 0, 0])); return this.hear(); }
      this.p.stdin.write("sx " + Buffer.from(d).toString("hex").toUpperCase() + "\n");
      await this.run(5);
    });
  }
  async hands(...lines) {                       // tap B, press B, release B, white N (a white key), key N, turn E N, wait MS, expect ..
    for (const l of lines) {
      const [w, a, b] = l.split(" ");
      if (w === "tap") { const m = 1 << BTN.indexOf(a); await this.cmd(`buttons ${this.held | m}`); await this.run(60); await this.cmd(`buttons ${this.held}`); await this.run(30); }
      else if (w === "press" || w === "release") { const m = 1 << BTN.indexOf(a); this.held = w === "press" ? this.held | m : this.held & ~m; await this.cmd(`buttons ${this.held}`); await this.run(60); }
      else if (w === "key" || w === "white") { const k = w === "key" ? a : WHITE[a]; await this.cmd(`key ${k} 100`); await this.run(40); await this.cmd(`key ${k} 0`); await this.run(40); }
      else if (w === "turn") await this.cmd(`turn ${a} ${b}`);
      else if (w === "wait") await this.run(+a);
      else { const r = await this.cmd(l); if (!r.startsWith("  ok")) throw new Error(`${l}: ${r}`); }
    }
  }
  pick(n) { return this.hands("press HOME", `white ${n - 1}`, "release HOME", "wait 300", `expect pattern ${n - 1}`); }
  async step(n) {                               // step n of the track selected, on or off, in step mode
    if (!(await this.cmd("expect step_mode 1")).startsWith("  ok")) await this.hands("tap SEQ", "expect step_mode 1");
    await this.hands(`white ${n}`, "expect pattern_dirty 1");
  }
  end() { this.p.stdin.end("quit\n"); }
}

function memory() {                             // a browser's localStorage
  const m = {};
  Object.defineProperties(m, { getItem: { value: (k) => k in m ? m[k] : null }, setItem: { value: (k, v) => { m[k] = String(v); } }, removeItem: { value: (k) => { delete m[k]; } } });
  return m;
}

const tests = [];
const test = (name, image, fn) => tests.push({ name, image, fn });
async function one({ name, image, fn }, k) {
  const s = new Sim(`${k}`, image), said = [], ok = (what, cond, got) => { if (!cond) { fails++; said.push(`FAIL ${name}: ${what}${got === undefined ? "" : ": " + JSON.stringify(got)}`); } };
  try {
    await s.run(700);
    const T = { files: [], store: L.shelf(memory()) };
    T.connect = async () => {
      if (T.c) T.c.close();
      T.c = new Companion(s.input, s.output, { timeout: 4000, tries: 2 });
      T.fm1 = new L.Fm1(T.c, await T.c.hello(), { sleep: (ms) => s.run(ms), now: () => s.clock, onwait: (on) => T.waiting && T.waiting(on) });
      return T.fm1;
    };
    T.all = async () => { const out = []; for (let i = 0; i < 81; i++) { const f = await T.c.sum(i); out.push(f.size ? f.crc : 0); } return out; };
    T.plan = async (pack, o = {}) => { T.now = await T.fm1.look(); return T.p = L.plan(pack, T.now, { records: T.store.all(), demos: job.demos, ...o }); };
    T.install = (pack) => L.install(T.fm1, pack, T.p, T.now, { store: T.store, keep: async (f, kept) => { T.files.push(f); T.kept = kept; T.writesAtKeep = s.asked.filter((a) => a.op === OP.data || a.op === OP.remove).length; } });
    T.undo = async (r) => { const u = L.undoPlan(r, await T.fm1.look()); return { ...u, left: await L.undo(T.fm1, r, u, { store: T.store }) }; };
    await T.connect();
    await fn(T, s, ok);
  } catch (e) { fails++; said.push(`FAIL ${name}: ${e.stack}`); }
  s.end();
  console.log(said.length ? said.join("\n") : `ok   ${name}`);
}
const refused = async (fn, code) => { try { await fn(); } catch (e) { return e.code === code ? true : `${e.code || e.stack}`; } return "it was not refused"; };

// ------------------------------------------------------------------------------------------ the tests
test("a new FM-1: into 7..14, the song with it, played, and all of it out again", "new", async (T, s, ok) => {
  const a = PACK.updraft, before = await T.all(), p = await T.plan(a);
  ok("the demos known as the factory's", eq(p.demos, [1, 2, 3, 4, 5, 6]), p.demos);
  ok("ten places free", p.free.length === 10, p.free);
  ok("the plan", eq(p.places.map((x) => x.place), [7, 8, 9, 10, 11, 12, 13, 14]) && p.song.put && !p.song.was, p);
  await T.install(a);
  ok("the undo file before the first write", T.files.length === 1 && T.writesAtKeep === 0 && T.kept, T.writesAtKeep);
  const now = await T.all();
  ok("the demos as they were", eq(now.slice(0, 6), before.slice(0, 6)));
  ok("every pattern by its CRC-32", eq(now.slice(6, 14), a.patterns.map((x) => x.crc)), now.slice(6, 14));
  ok("nothing past them", !now[14] && !now[15] && eq(now.slice(16, 80), before.slice(16, 80)));
  ok("no settings written", !s.asked.some((x) => x.op >= OP.begin && x.file === 81));
  await s.hands("wait 4000", "tap HOME", "tap HOME", "tap HOME", "expect page 39", `expect song_n ${a.song.rows.length}`, "tap PLAY", "wait 9000", "expect song_on 1", "expect seq_playing 1", "expect seq_skip 0");
  ok("playing: told so, and nothing begun", await refused(() => T.fm1.look(), "playing") === true);
  await s.hands("tap PLAY");
  const again = await T.plan(a);
  ok("a second time there is nothing to do", L.nothingToDo(again), again);
  await s.pick(1);
  const u = await T.undo(T.store.get(a.id));
  ok("undo takes all eight and the song", eq(u.take, [7, 8, 9, 10, 11, 12, 13, 14]) && u.song === "empty" && !u.keep.length && !u.left, u);
  ok("as before", eq(await T.all(), before));
  ok("no record left", !T.store.all().length);
});

test("a full FM-1: how many places are short, nothing written", "full", async (T, s, ok) => {
  const before = await T.all(), p = await T.plan(PACK.updraft);
  ok("eight short, the untouched demos named", p.short === 8 && !p.free.length && eq(p.demos, [1, 2, 3, 4, 5, 6]) && !p.song, p);
  ok("refused", await refused(() => T.install(PACK.updraft), "short") === true);
  ok("nothing written, no file", !s.asked.some((x) => x.op > OP.begin) && !T.files.length && !T.store.all().length && eq(await T.all(), before));
  await T.c.remove(1);
  ok("one place freed by its owner: still seven short", (await T.plan(PACK.updraft)).short === 7);
});

test("an owner's song: it stays unless they say so, and undo brings it back to the byte", "owner", async (T, s, ok) => {
  const a = PACK["redline-second"], before = await T.all();
  let p = await T.plan(a);
  ok("places taken by the owner, and the empty one their song names, are passed by", eq(p.places.map((x) => x.place), [8, 10, 11, 13, 14, 15, 16, 0]) && p.short === 1, p.places.map((x) => x.place));
  ok("told why", eq(p.spoken, [{ place: 12, why: "song" }]), p.spoken);
  await T.c.remove(2);                          // (they let demo 3 go)
  p = await T.plan(a);
  ok("their song has 3 rows and stays", p.song.was === 3 && !p.song.put && !p.short, p.song);
  await T.install(a);
  let now = await T.all();
  ok("the song untouched", now[80] === before[80]);
  p = await T.plan(a, { replaceSong: true });
  ok("now the song alone", p.places.every((x) => x.have) && p.song.put, p);
  await T.install(a);
  ok("the pack's song in", (await T.all())[80] === crc32(p.song.data));
  const r = T.store.get(a.id), file = await unzip(T.files.at(-1));
  ok("the record has both installs", r.places.length === 8 && !!r.song, r);
  ok("their song is in the undo file as Companion has it", crc32(file.find((e) => e.name === "files/song").data) === before[80]);
  const u = await T.undo((await L.open(T.files.at(-1))).undo);           // (by the file, as from another computer)
  now = await T.all();
  ok("their song back", u.song === "back" && now[80] === before[80], u);
  ok("all as before but the demo they let go", eq(now.map((v, i) => i === 2 ? 0 : v), before.map((v, i) => i === 2 ? 0 : v)));
});

test("a failure in the middle: what was put in is taken out again", "owner", async (T, s, ok) => {
  const a = PACK.grooves, before = await T.all(), p = await T.plan(a, { ids: a.patterns.slice(0, 6).map((x) => x.id) });
  let commits = 0;
  s.hook = (w) => w.op === OP.commit && ++commits === 4 ? 6 : 0;         // (the flash refused)
  ok("told", await refused(() => T.install(a), "undone") === true);
  ok("three were in by then", commits === 4);
  s.hook = null;
  ok("as before", eq(await T.all(), before));
  ok("no record of it", !T.store.all().length);
  s.hook = (w) => { if (w.op === OP.commit && w.file === p.places[1].place - 1) return 5; };   // (its data came damaged)
  ok("the same with a damaged one", await refused(() => T.install(a), "undone") === true && eq(await T.all(), before));
});

test("the song refused at the end: the patterns out, the owner's song as it was", "new", async (T, s, ok) => {
  const before = await T.all();
  await T.plan(PACK.updraft);
  s.hook = (w) => w.op === OP.commit && w.file === 80 ? 6 : 0;
  ok("told", await refused(() => T.install(PACK.updraft), "undone") === true);
  s.hook = null;
  ok("as before", eq(await T.all(), before) && !T.store.all().length);
});

test("the cable out in the middle: the record stays, the install goes on, or undo takes it out", "new", async (T, s, ok) => {
  const a = PACK["first-light-long"], before = await T.all();
  const pull = async (file, at) => {
    s.hook = (w) => { if (w.op === OP.data && w.file === file && w.at >= at) { s.cable = false; T.c.timeout = 30; } return 0; };
    ok("told", await refused(() => T.install(a), "lost") === true);
    s.hook = null; s.cable = true;
    await s.run(1000);
    T.fm1 = await T.connect();
  };
  await T.plan(a);
  await pull(9, 3000);                          // (in the fourth pattern)
  const r = T.store.get(a.id);
  ok("the record has all eight and the song", r && r.places.length === 8 && !!r.song, r);
  let p = await T.plan(a);
  ok("three are in already", eq(p.places.map((x) => x.have), [true, true, true, false, false, false, false, false]) && eq(p.places.map((x) => x.place), [7, 8, 9, 10, 11, 12, 13, 14]), p.places);
  await T.install(a);
  ok("whole", eq((await T.all()).slice(6, 14), a.patterns.map((x) => x.crc)));
  let u = await T.undo(T.store.get(a.id));
  ok("undone whole", eq(await T.all(), before) && u.take.length === 8, u);
  await T.plan(a);
  await pull(12, 0);
  u = await T.undo(T.store.get(a.id));
  ok("undo of a half", eq(await T.all(), before) && u.take.length === 6 && u.song === null, u);
});

test("PLAY pressed in the middle: it waits, says so, and goes on", "new", async (T, s, ok) => {
  const a = PACK.updraft, told = [];
  await T.plan(a);
  let n = 0;
  s.hook = async (w) => { if (w.op === OP.data && ++n === 20) await s.hands("tap PLAY", "expect seq_playing 1"); return 0; };
  T.fm1.onwait = (on) => { told.push(on); if (told.length === 3) s.chain = s.chain.then(() => s.hands("tap PLAY")); };
  await T.install(a);
  ok("asked to stop it, then not", told.includes(true) && told.at(-1) === false, told);
  ok("whole", eq((await T.all()).slice(6, 14), a.patterns.map((x) => x.crc)));
});

test("undo after the owner worked on the pack's patterns", "new", async (T, s, ok) => {
  const a = PACK.updraft, before = await T.all();
  await T.plan(a);
  await T.install(a);
  await s.pick(8);
  await s.step(3);
  await s.hands("tap SAVE", "wait 400", "expect pattern_dirty 0");     // (8: a step off, saved)
  await s.pick(10);
  await s.step(0);                              // (10: edited, not saved)
  let u = await T.undo(T.store.get(a.id));
  ok("the changed one and the one on the screen stay", eq(u.keep, [{ place: 8, why: "changed" }, { place: 10, why: "screen" }]) && u.take.length === 6 && u.left === 1, u);
  await s.hands("expect pattern_dirty 1", "expect pattern 9");
  await s.pick(1);                              // (leaving it, the FM-1 saves it: now it is changed)
  u = await T.undo(T.store.get(a.id));
  ok("then it is the owner's", eq(u.keep, [{ place: 10, why: "changed" }]) && !u.left && !T.store.all().length, u);
  const now = await T.all();
  ok("those two alone are left", now[7] && now[9] && now[7] !== a.patterns[1].crc && now[9] !== a.patterns[3].crc && eq(now.map((v, i) => i === 7 || i === 9 ? 0 : v), before), now.slice(0, 16));
});

test("undo after the owner changed the pack's song: the song stays, and what it plays", "new", async (T, s, ok) => {
  const a = PACK.updraft;
  await T.plan(a);
  await T.install(a);
  const b = (await T.c.read(80)).slice();
  b[4] = 2;                                     // (two rows of it are left)
  await T.c.write(80, b);
  const plays = [...L.songPlaces(b)], u = await T.undo(T.store.get(a.id));
  ok("its patterns stay", u.song === "stays" && eq(u.keep.map((x) => x.place).sort(), plays.sort()) && u.keep.every((x) => x.why === "song"), u);
  ok("the song before is not forgotten", !!T.store.get(a.id).song);
});

test("the pattern on the screen: empty, edited, never saved: no place for a pack", "new", async (T, s, ok) => {
  await s.pick(7);
  await s.step(0);
  await s.hands("expect step0 1");
  const p = await T.plan(PACK.updraft);
  ok("7 passed by", eq(p.places.map((x) => x.place), [8, 9, 10, 11, 12, 13, 14, 15]) && eq(p.spoken, [{ place: 7, why: "screen" }]) && T.now.screen === 7, [p.places.map((x) => x.place), p.spoken]);
  await T.install(PACK.updraft);
  await s.hands("expect pattern 6", "expect step0 1");
});

test("a note that goes on holds the FM-1's own saving back: the pattern on the screen is known all the same", "new", async (T, s, ok) => {
  await s.pick(7);
  await s.step(0);
  await s.hands("tap SEQ", "tap SEQ", "expect step_mode 0");
  await s.cmd("key 12 100");
  const p = await T.plan(PACK.updraft);
  ok("7 is on the screen, and passed by", T.now.screen === 7 && p.places[0].place === 8, [T.now.screen, p.places[0]]);
  await s.cmd("key 12 0");
  await s.hands("wait 300", "expect pattern 6", "expect pattern_dirty 1");
});

test("the owner goes to a place of the plan while it is written", "new", async (T, s, ok) => {
  await T.plan(PACK.updraft);
  let gone = false;
  s.hook = async (w) => {                       // (9 is next: they step over to it, and edit it, before the FM-1 is asked about it)
    if (!gone && w.op === OP.sum && w.file === 8 && s.asked.some((x) => x.op === OP.commit)) { gone = true; await s.pick(9); await s.step(0); }
  };
  const e = await T.install(PACK.updraft).then(() => null, (x) => x);
  s.hook = null;
  ok("it stops, and takes its own out again", gone && e && e.code === "undone" && e.data.why === "changed" && e.data.place === 9, [gone, e && e.message]);
  await s.hands("expect pattern 8", "expect step0 1", "expect pattern_dirty 1", "expect patterns_used 319");      // (the six demos, and 9: theirs)
});

test("a chain names an empty pattern: not a place for a pack either", "new", async (T, s, ok) => {
  await s.hands("press HOME", "wait 400", "white 0", "white 1", "white 9", "release HOME", "wait 300", "expect chain_n 3");
  const p = await T.plan(PACK.updraft);
  ok("10 passed by", eq(T.now.chain, [1, 2, 10]) && eq(p.places.map((x) => x.place), [7, 8, 9, 11, 12, 13, 14, 15]) && eq(p.spoken, [{ place: 10, why: "chain" }]), [T.now.chain, p.places.map((x) => x.place)]);
});

test("a pattern of the pack changed between undo's plan and undo", "new", async (T, s, ok) => {
  const a = PACK.updraft;
  await T.plan(a);
  await T.install(a);
  const r = T.store.get(a.id), u = L.undoPlan(r, await T.fm1.look());
  await T.c.write(8, PACK.grooves.patterns[0].data);
  await L.undo(T.fm1, r, u, { store: T.store });
  const now = await T.all();
  ok("9 stays, the rest are gone", now[8] === PACK.grooves.patterns[0].crc && !now.slice(6, 16).some((v, i) => i !== 2 && v), now.slice(6, 16));
});

test("two packs, taken out in the order they came", "new", async (T, s, ok) => {
  const a = PACK.updraft, b = { ...PACK.grooves, song: { stop: false, rows: [{ pattern: "club-b", repeats: 2, mute: 0 }] }, patterns: PACK.grooves.patterns.slice(0, 2) }, before = await T.all();
  await T.plan(a);
  await T.install(a);
  const p = await T.plan(b, { replaceSong: true });
  ok("into the two left", eq(p.places.map((x) => x.place), [15, 16]) && p.song.was === a.song.rows.length, p);
  await T.install(b);
  let u = await T.undo(T.store.get(a.id));
  ok("the first: its song is not there, the second's stays", u.song === "stays" && u.take.length === 8, u);
  ok("and the second goes back past it", T.store.get(b.id).song.before === "" && !T.store.get(a.id), T.store.all());
  u = await T.undo(T.store.get(b.id));
  ok("as before", u.song === "empty" && eq(await T.all(), before), u);
});

test("grooves chosen one by one, ten places", "new", async (T, s, ok) => {
  const g = PACK.grooves, before = await T.all();
  ok("all nine have room", !(await T.plan(g)).short);
  ok("eleven are one too many", (await T.plan({ ...g, id: "eleven", patterns: [...g.patterns, ...PACK.updraft.patterns.slice(0, 2)] })).short === 1);
  await T.plan(g, { ids: ["electro-b", "club-c"] });
  await T.install(g);
  await T.plan(g, { ids: ["ambient-c", "club-c"] });
  ok("one of them is in already", eq(T.p.places.map((x) => x.have), [true, false]), T.p.places);
  await T.install(g);
  ok("the record has the three", eq(T.store.get("grooves").places.map((x) => x.name), ["CLUB C", "ELECTRO B", "AMBIENT C"]), T.store.get("grooves"));
  await T.undo(T.store.get("grooves"));
  ok("as before", eq(await T.all(), before));
});

test("a place filled between the plan and the write", "new", async (T, s, ok) => {
  const a = PACK.updraft;
  await T.plan(a);
  await T.c.write(8, PACK.grooves.patterns[0].data);
  ok("told", await refused(() => T.install(a), "undone") === true);
  const now = await T.all();
  ok("the owner's one is there, the pack's are not", now[8] === PACK.grooves.patterns[0].crc && !now[6] && !now[7] && !now[9]);
});

test("no localStorage: the file alone, and it says so", "new", async (T, s, ok) => {
  T.store = L.shelf(null);
  T.now = await T.fm1.look();
  const files = [], p = L.plan(PACK.updraft, T.now);
  const r = await L.install(T.fm1, PACK.updraft, p, T.now, { store: T.store, keep: async (f, kept) => files.push([f, kept]) });
  ok("told", r.kept === false && files[0][1] === false);
  const u = L.undoPlan((await L.open(files[0][0])).undo, await T.fm1.look());
  await L.undo(T.fm1, r.record, u, { store: T.store });
  ok("undone by the file", !(await T.all())[6]);
});

test("firmware too old, another firmware, one newer than the page", "new", async (T, s, ok) => {
  const F = (h) => new L.Fm1(T.c, { ...T.fm1.hello, ...h });
  ok("1.6.1", await refused(async () => F({ appVersion: "1.6.1" }).fit("1.7.0"), "old") === true);
  ok("1.7.0-dev, 1.10.0, 2.0.0, DEV", ["1.7.0-dev", "1.10.0", "2.0.0", "DEV"].every((v) => { F({ appVersion: v }).fit("1.7.0"); return true; }));
  ok("another app", await refused(async () => F({ name: "X0X" }).fit("1.7.0"), "other") === true);
  const read = T.c.read.bind(T.c);
  T.c.read = async (i) => { const b = await read(i); if (i === 81) b[0] ^= 1; return b; };
  ok("settings of another make", await refused(() => T.fm1.look(), "newer_fm1") === true);
});

test("files that are no packs", "new", async (T, s, ok) => {
  const enc = (v) => new TextEncoder().encode(JSON.stringify(v)), good = await unzip(new Uint8Array(readFileSync(`${job.packs}/updraft.zip`))), m = JSON.parse(new TextDecoder().decode(good[0].data));
  const made = (x, rest = good.slice(1)) => zip([{ name: "pack.json", data: enc(x) }, ...rest]);
  ok("no zip", await refused(() => L.open(new Uint8Array(100)), "not_pack") === true);
  ok("another zip", await refused(() => L.open(zip([{ name: "a", data: enc(1) }])), "not_pack") === true);
  ok("a newer format", await refused(() => L.open(made({ ...m, version: 2 })), "newer_pack") === true);
  ok("a pattern missing", await refused(() => L.open(made(m, good.slice(2))), "damaged") === true);
  ok("another's bytes", await refused(() => L.open(made(m, good.slice(1).map((e, i) => i ? e : { ...e, data: good[2].data }))), "damaged") === true);
  ok("a song of a pattern that is not there", await refused(() => L.open(made({ ...m, song: { at_end: "LOOP", rows: [{ pattern: "99", repeats: 1 }] } })), "damaged") === true);
  ok("an undo record with a place 17", await refused(() => L.open(zip([{ name: "undo.json", data: enc({ format: "terykons-pack-undo", version: 1, pack: "a", places: [{ place: 17, size: 1, crc: 1 }] }) }])), "damaged") === true);
  for (const [id, want] of Object.entries(job.songs)) ok(`${id}: the song's bytes as packs.py makes them`, eq([...L.songBytes(PACK[id].song, new Map(PACK[id].patterns.map((p, i) => [p.id, 7 + i])))], want));
});

for (const f of job.ids) PACK[f] = (await L.open(new Uint8Array(readFileSync(`${job.packs}/${f}.zip`)))).pack;
const queue = tests.map((t, k) => [t, k]);
await Promise.all(Array.from({ length: 4 }, async () => { while (queue.length) await one(...queue.shift()); }));
console.log(`${tests.length} tests, ${fails} faults`);
process.exit(fails ? 1 : 0);
