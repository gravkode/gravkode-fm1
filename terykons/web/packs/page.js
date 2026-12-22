// SPDX-License-Identifier: MPL-2.0
// The packs page: a pack goes into the FM-1 on the cable, or comes out of it. What may be written and what never is
// belongs to logic.js; here are the ports, the words and the buttons. Nothing is written before its plan has been on
// the page. The words come with the page (#packs-words, gen/music.py), in its language; there are no others here.
import { Companion, findCompanions } from "../companion/companion.js";
import * as L from "./logic.js";

const { ins: W, demos: DEMOS } = JSON.parse(document.getElementById("packs-words").textContent);
const store = L.shelf((() => { try { return window.localStorage; } catch (_) { return null; } })());
const all = (q, e = document) => [...e.querySelectorAll(q)];
const el = (tag, props = {}, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
const escape = (s) => String(s).replace(/[&<>"]/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" })[c]);
const say = (k, d = {}) => (W[k] || k).replace(/\{(\w+)\}/g, (m, n) => n in d ? escape(d[n]) : m);   // (the words are HTML of the site's own making, what is put into them is not)
const p = (k, d, cls = "") => el("p", { innerHTML: say(k, d), className: cls });

// ------------------------------------------------------------------ the panel: one, wherever it was called to
const head = el("h4", { id: "packin-h", tabIndex: -1 }), line = el("p", { className: "say" }), bar = el("progress", { max: 1, value: 0, hidden: true }), body = el("div", { className: "what" }), acts = el("p", { className: "acts" });
const panel = el("section", { className: "packin" }, head, line, bar, body, acts);
line.setAttribute("role", "status");
bar.setAttribute("aria-labelledby", "packin-h");
panel.setAttribute("aria-labelledby", "packin-h");
let job = null, working = false, writing = false, dev = null;      // job: { title, record, pack() , at, from }

function status(k, d) { const t = k ? say(k, d) : ""; if (line.innerHTML !== t) line.innerHTML = t; }
function show(title, d, parts, buttons) {
  head.innerHTML = say(title, { title: job.title, ...d });
  status("");
  bar.hidden = true;
  body.replaceChildren(...parts);
  acts.replaceChildren(...buttons);
  seen();
}
function seen() {                               // the panel's heading has the focus: a screen reader starts from there
  head.focus({ preventScroll: true });
  for (const e of [panel, head]) e.scrollIntoView({ block: "nearest", behavior: "instant" });
}
const button = (k, fn, cls = "btn small") => { const b = el("button", { type: "button", className: cls, innerHTML: `<span>${say(k)}</span>` }); b.addEventListener("click", fn); return b; };
const closer = () => button("close", close);
function close() {
  if (working) return;
  const back = job && job.from;
  if (dev) dev.close();
  dev = null; job = null;
  panel.remove();
  if (back && !back.hidden) back.focus();
}
// one thing at a time: the buttons rest meanwhile, a failure is told in the panel
async function work(fn) {
  if (working) return;
  working = true;
  lock(true);
  head.innerHTML = say("h_wait");
  body.replaceChildren();
  acts.replaceChildren();
  seen();
  try { await fn(); }
  catch (e) { fault(e); }
  finally { working = writing = false; lock(false); cards(); }
}
function lock(on) { for (const b of all("[data-in], [data-out], #packs-file")) b.disabled = on; }
addEventListener("beforeunload", (e) => { if (writing) e.preventDefault(); });

// ------------------------------------------------------------------ the FM-1
async function access() {                       // Web MIDI's ports, and the emulator's in another tab (as Companion does)
  const inputs = new Map(), outputs = new Map(), take = (a) => { for (const [k, v] of a.inputs) inputs.set(k, v); for (const [k, v] of a.outputs) outputs.set(k, v); };
  let why = navigator.requestMIDIAccess ? "" : "nomidi";
  if (!why) try { take(await navigator.requestMIDIAccess({ sysex: true })); } catch (_) { why = "denied"; }
  try {
    const { emuAccess } = await import("../emu/parts/port_client.js"), e = emuAccess();
    await new Promise((r) => setTimeout(r, 300));
    take(e);
  } catch (_) { /* (no emulator on this site) */ }
  if (why && !inputs.size) throw new L.PackError(why);
  return { inputs, outputs };
}
async function connect() {
  if (dev) dev.close();
  dev = null;
  status("s_find");
  const found = await findCompanions(await access()), ours = found.filter((f) => f.hello.name === "TERYKONS");
  if (!found.length) throw new L.PackError("none");
  if (ours.length > 1) throw new L.PackError("many");
  const f = ours[0] || found[0];
  dev = new Companion(f.input, f.output);
  job.fm1 = new L.Fm1(dev, f.hello, { onwait: (on) => status(on ? "s_wait" : "s_on") });
}
async function look() { status("s_look"); job.now = await job.fm1.look(); }

// ------------------------------------------------------------------ in
async function into() {
  await connect();
  const pack = job.pack = job.pack || await fetched(job.file);
  job.title = pack.title;
  job.fm1.fit(pack.needs);
  await look();
  if (!pack.song && !job.ids) {                 // (single patterns: as many as there is room for, the ones already in first)
    const have = L.plan(pack, job.now, { ids: [], records: store.all() }), there = L.plan(pack, job.now).places.filter((x) => x.have).map((x) => x.id);
    job.ids = [...there, ...pack.patterns.map((x) => x.id).filter((i) => !there.includes(i)).slice(0, have.free.length)];
  }
  planned();
}
async function fetched(url) {
  let r;
  try { r = await fetch(url); if (!r.ok) throw 0; r = await r.arrayBuffer(); } catch (_) { throw new L.PackError("fetch"); }
  const o = await L.open(new Uint8Array(r));
  if (!o.pack) throw new L.PackError("not_pack");
  return o.pack;
}
const drawn = () => L.plan(job.pack, job.now, { ids: job.pack.song ? null : job.ids, replaceSong: !!job.replace, records: store.all(), demos: DEMOS });
const goes = (x) => x.have ? say("p_have", { place: x.place }) : x.place ? say("p_to", { place: x.place }) : say("p_no");

function planned(changed) {
  const pack = job.pack, plan = job.plan = drawn(), choice = !pack.song && pack.patterns.length > 1, parts = [], go = button("do", () => work(write), "btn small go");
  if (changed) parts.push(p("p_changed", {}, "note"));
  const passed = (q) => q.spoken.filter((s) => q.short || q.places.some((x) => !x.have && x.place > s.place)).map((s) => p("p_" + s.why, { place: s.place }));
  if (choice) {
    const list = el("ul", { className: "plan" }), count = el("p", { className: "count" }), set = el("fieldset", {}, el("legend", { innerHTML: say("p_pick") }), list, count), rows = new Map();
    count.setAttribute("role", "status");
    for (const x of pack.patterns) {
      const box = el("input", { type: "checkbox", checked: job.ids.includes(x.id) }), to = el("span", { className: "to" });
      box.addEventListener("change", () => { job.ids = pack.patterns.map((q) => q.id).filter((i) => i === x.id ? box.checked : job.ids.includes(i)); fresh(); });
      rows.set(x.id, to);
      list.append(el("li", {}, el("label", {}, box, el("b", { textContent: x.name }), to)));
    }
    const fresh = () => {
      const q = job.plan = drawn();
      for (const [id, to] of rows) { const x = q.places.find((y) => y.id === id); to.innerHTML = x ? goes(x) : ""; }
      count.innerHTML = say("p_count", { n: q.places.length, free: q.free.length });
      count.classList.toggle("bad", !!q.short);
      go.disabled = !!q.short || !q.places.length || L.nothingToDo(q);
    };
    fresh();
    parts.push(set, ...passed(plan));
    if (!plan.free.length && !L.nothingToDo(plan)) parts.push(...room(plan));
  } else if (plan.short) {
    show("h_short", {}, [p("short", { need: plan.places.filter((x) => !x.have).length, free: plan.free.length }), ...passed(plan), ...room(plan)], [button("again", () => work(into), "btn small go"), closer()]);
    return;
  } else {
    if (L.nothingToDo(plan)) { done(true); return; }
    parts.push(el("ul", { className: "plan" }, ...plan.places.map((x) => el("li", {}, el("b", { textContent: x.name }), el("span", { className: "to", innerHTML: goes(x) })))), ...passed(plan));
    const s = plan.song;
    if (s && s.there) parts.push(p("p_song_there"));
    else if (s && !s.was) parts.push(p("p_song_empty", { rows: s.rows }));
    else if (s) {
      const box = el("input", { type: "checkbox", checked: !!job.replace }), left = plan.places.every((x) => x.have), able = () => { go.disabled = left && !job.replace; };
      box.addEventListener("change", () => { job.replace = box.checked; able(); });
      able();
      parts.push(p("p_song_was", { was: s.was }), el("label", { className: "tick" }, box, el("span", { innerHTML: say("p_song_tick", { rows: s.rows }) })));
    }
  }
  parts.push(p("p_rule"), p("p_hands"));
  show("h_plan", {}, parts, [go, button("again", () => work(into)), closer()]);
}
const room = (plan) => [plan.demos.length ? p("short_demos", { list: plan.demos.join(", ") }) : p("short_how")];

async function write() {
  const was = drawn();
  await look();                                 // (the owner may have worked on it since the plan was drawn)
  if (!L.samePlan(was, drawn())) return planned(true);
  writing = true;
  head.innerHTML = say("h_plan", { title: job.title });
  body.replaceChildren(p("p_hands"));
  bar.hidden = false;
  bar.value = 0;
  const r = await L.install(job.fm1, job.pack, was, job.now, { store, keep: async (file, kept) => { job.kept = kept; job.record = null; save(job.pack.id, file); },
    onProgress: (at, of, x) => { bar.value = at / of; status(x ? "s_write" : "s_song", x ? { name: x.name, place: x.place } : {}); } });
  job.record = r.record;
  job.plan = was;
  done();
}
function save(id, file) {
  const a = el("a", { href: URL.createObjectURL(new Blob([file], { type: "application/zip" })), download: `terykons-undo-${id}-${new Date().toISOString().slice(0, 10)}.zip` });
  document.body.append(a);
  a.click();
  a.remove();
  setTimeout(() => URL.revokeObjectURL(a.href), 10000);
}
function done(already) {
  const q = job.plan, song = q.song && (q.song.put || q.song.there), list = q.places.map((x) => x.place).sort((a, b) => a - b).join(", "), parts = [];
  if (already) parts.push(p("p_nothing"));
  parts.push(p("d_pats", { list }));
  if (song) parts.push(p("d_song"));
  if (!already) parts.push(p(job.kept ? "d_file" : "d_file_only", {}, job.kept ? "" : "bad"));
  const r = job.record || store.get(job.pack.id);
  show("h_done", {}, parts, [...(r ? [button("out", () => { job.record = r; work(outof); })] : []), closer()]);
}

// ------------------------------------------------------------------ out
async function outof() {
  await connect();
  job.fm1.fit("");
  await look();
  leaving();
}
const kept = (u) => u.keep.map((k) => p("u_" + k.why, { place: k.place }));
function leaving() {
  const r = job.record, u = job.leave = L.undoPlan(r, job.now), some = u.take.length || u.song === "back" || u.song === "empty", parts = [];
  if (u.take.length) parts.push(p("u_take", { list: u.take.join(", ") }));
  if (u.song) parts.push(p("u_song_" + u.song));
  parts.push(...kept(u));
  if (!some && !u.keep.length && !u.song) parts.push(p("u_nothing"));
  const file = button("undo_file", () => save(r.pack, L.undoFile(r, job.fm1.hello)));
  if (!some && !u.keep.length && u.song !== "stays") store.del(r.pack);
  show("h_out", {}, parts, [...(some ? [button("do_out", () => work(remove), "btn small go")] : []), button("again", () => work(outof)), ...(u.song ? [file] : []), closer()]);
}
async function remove() {
  const was = JSON.stringify(job.leave);
  await look();
  if (JSON.stringify(L.undoPlan(job.record, job.now)) !== was) return leaving();
  writing = true;
  bar.hidden = false;
  bar.value = 0;
  status("s_out");
  const u = job.leave;
  await L.undo(job.fm1, job.record, u, { store, onProgress: (k, n) => { bar.value = k / n; } });
  show("h_undone", {}, [...(u.take.length ? [p("u_gone", { list: u.take.join(", ") })] : []), ...kept(u)], [closer()]);
}

// ------------------------------------------------------------------ what went wrong
function fault(e) {
  const known = e instanceof L.PackError, d = known ? e.data : {}, code = known ? e.code : "failed", half = writing && code === "lost";
  if (!known) console.error(e);
  const parts = [p(half ? job.record ? "e_lost_out" : "e_lost_half" : "e_" + code, d)];
  if (code === "undone") parts.unshift(p("e_why_" + d.why, d));
  const record = job.pack && store.get(job.pack.id), out = record && (half || code === "half");
  if (["not_pack", "newer_pack", "damaged"].includes(code) && !job.fm1) return show("h_err", {}, parts, [closer()]);
  const next = job.record ? outof : into;
  show(half || code === "half" ? "h_half" : "h_err", {}, parts, [button("again", () => work(next), "btn small go"), ...(out && !job.record ? [button("out", () => { job.record = record; work(outof); })] : []), closer()]);
}

// ------------------------------------------------------------------ the cards
function cards() {                              // a pack that this browser put in can be taken out
  for (const b of all("[data-in]")) b.hidden = false;
  for (const b of all("[data-out]")) b.hidden = !store.get(b.dataset.out);
}
function begin(at, from, j, fn) {
  if (working) return;
  job = { at, from, title: "", ...j };
  at.after(panel);
  work(fn);
}
for (const c of all("[data-pack]")) {
  const { title, file } = c.dataset, at = c.querySelector(".packacts"), i = c.querySelector("[data-in]"), o = c.querySelector("[data-out]");
  i.addEventListener("click", () => begin(at, i, { title, file }, into));
  o.addEventListener("click", () => begin(at, o, { title, record: store.get(o.dataset.out) }, outof));
}
const file = document.getElementById("packs-file");
file.closest("[hidden]").hidden = false;
file.addEventListener("change", async () => {
  const f = file.files[0];
  file.value = "";
  if (!f) return;
  begin(file.closest("label"), file, { title: f.name }, async () => {
    const o = await L.open(new Uint8Array(await f.arrayBuffer()));
    job.title = (o.pack || o.undo).title;
    if (o.undo) { job.record = o.undo; return outof(); }
    job.pack = o.pack;
    return into();
  });
});
cards();
