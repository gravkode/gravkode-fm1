// SPDX-License-Identifier: MPL-2.0
/* The lesson bridge's side of the emulator's worklet (bridge.js adds it after app_worklet.js; base/web/emu/parts/parts_worklet.js calls it):
 *   { op: "keep", id }     the whole FM-1 as it is this moment, under a name; { op: "back", id } puts it back, playing if it was
 *   { op: "run", events }  [[ms, "buttons"|"keys", mask] or [ms, "enc", role, n], ..., [ms]]: played by the device's clock as fast as
 *                          the computer can, nothing of it heard (the bridge has closed its gain); what the FM-1 says goes to the page
 *                          (hello: the screen reader's HELLO, given again every 2 s of the device's time, or it falls silent)
 *   { op: "drop", id }     forgets one, without id all
 * One after another; each is answered { done: seq }. The FM-1 is app.wasm and its memory, and nothing else: a copy of what the
 * memory holds, up to where its stack begins (2.3 MB of 33), is the FM-1. */
const BUDGET_MS = 24;                     // of work a render quantum while an op "run" goes on: the audio thread may be late, it is silent
let top = 0;

function stackTop(bytes) {                // the first global's first value: the stack pointer, above everything the module holds
  const b = new Uint8Array(bytes instanceof ArrayBuffer ? bytes : bytes.buffer || 0);
  let p = 8;
  const leb = () => { let r = 0, s = 0, c; do { c = b[p++]; r += (c & 127) * 2 ** s; s += 7; } while (c & 128); return r; };
  while (p < b.length) {
    const id = b[p++], size = leb(), end = p + size;
    if (id === 6) { leb(); p += 3; return leb(); }          // (count; type, mutable, i32.const; the value)
    p = end;
  }
  return 0;
}
const instantiate = WebAssembly.instantiate;
WebAssembly.instantiate = function (bytes, ...more) {
  top = stackTop(bytes);
  return instantiate.call(WebAssembly, bytes, ...more);
};

const kept = new Map(), queue = [];
let run = null;

function memory(fm1) {
  const n = fm1.mem.buffer.byteLength;
  return new Uint8Array(fm1.mem.buffer, 0, Math.min(n, (top > 65536 ? Math.ceil(top / 65536) + 1 : n / 65536) * 65536));
}
function say(fm1) {                       // a frame for the page without the picture
  const ex = fm1.ex, n = ex.web_said_len();
  if (!n) return;
  const said = new Uint8Array(fm1.mem.buffer, ex.web_said_buf(), n).slice();
  ex.web_said_clear();
  fm1.port.postMessage({ type: "frame", said, buttons: ex.web_lit_buttons() >>> 0, keys: ex.web_lit_keys() >>> 0,
                         dimButtons: ex.web_dim_buttons() >>> 0, dimKeys: ex.web_dim_keys() >>> 0 }, [said.buffer]);
}
function event(ex, [, kind, a, b]) {
  if (kind === "buttons") ex.web_buttons(a >>> 0);
  else if (kind === "keys") ex.web_keys(a >>> 0);
  else if (kind === "enc") ex.web_enc(a, b | 0);
}
function going(fm1) {
  const ex = fm1.ex, until = Date.now() + BUDGET_MS;
  do {
    while (run.at < run.events.length && run.events[run.at][0] <= run.ms) event(ex, run.events[run.at++]);
    if (run.at >= run.events.length) return true;
    if (run.ms >= run.next) { run.next += 2000; new Uint8Array(ex.memory.buffer, ex.web_sysex_buf(), run.hello.length).set(run.hello); ex.web_sysex(run.hello.length); }
    ex.web_render(128);
    run.ms += 128 / 44.1;
    if (ex.web_said_len() > 1000) say(fm1);
  } while (Date.now() < until);
  return false;
}
fm1Part({
  name: "lesson",
  message(fm1, m) { queue.push(m); },
  process(fm1) {
    while (queue.length) {
      const m = queue[0];
      if (m.op === "keep") { say(fm1); kept.set(m.id, memory(fm1).slice()); }
      else if (m.op === "drop") { if (m.id === undefined) kept.clear(); else kept.delete(m.id); }
      else if (m.op === "back") {
        const was = kept.get(m.id);
        if (was) memory(fm1).set(was);
        fm1.ex.web_said_clear();
        fm1.sentBlits = -1;               // (the picture again)
        fm1.sentWrites = fm1.ex.web_store_writes();
      } else if (m.op === "run") {
        run = run || { events: m.events, hello: m.hello, at: 0, ms: 0, next: 0 };
        const over = going(fm1);
        say(fm1);
        if (!over) return;
        run = null;
      }
      queue.shift();
      fm1.part("lesson", { done: m.seq, ok: m.op !== "back" || kept.has(m.id) });
    }
  },
});
