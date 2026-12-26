// SPDX-License-Identifier: MPL-2.0
// The site's install page as built (terykons/site/build.py), in Chrome, against a stand-in FM-1 on a fake WebMIDI: a whole
// install and what the FM-1 was given, a refused file, the four languages at two widths, and the count (web/install_app.js):
// what is sent, once, only after an install, and not with the box cleared or after a no. Nothing leaves this machine.
//   node terykons/tests/install_page_test.mjs terykons/build/site-new [DIR for pictures]
import { spawn } from 'node:child_process';
import { createHash } from 'node:crypto';
import { createServer } from 'node:http';
import { existsSync, mkdtempSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, normalize, resolve } from 'node:path';
import { logicalImage } from '../../base/web/fm1pkg.js';

const [site, pics] = process.argv.slice(2);
if (!site) { console.error('install_page_test.mjs SITE [DIR]'); process.exit(2); }
const ROOT = resolve(site), COUNT = 'https://count.test/exec', BASE = '/gravkode-fm1/';
const CHROME = process.env.CHROME || ['/Applications/Google Chrome.app/Contents/MacOS/Google Chrome', '/usr/bin/google-chrome', '/usr/bin/chromium'].find(existsSync);
let fails = 0;
const check = (ok, msg, more) => { console.log(`${ok ? 'ok  ' : 'FAIL'} ${msg}${ok || more === undefined ? '' : ': ' + JSON.stringify(more)}`); if (!ok) fails++; };

const page = readFileSync(join(ROOT, 'install/index.html'), 'utf8');
const meta = JSON.parse(/const meta = (\{.*?\});\n/.exec(page)[1]);
const image = logicalImage(new Uint8Array(readFileSync(join(ROOT, 'install', meta.pkg))));
const want = createHash('sha256').update(image).digest('hex');
if (!/var COUNT = '[^']*'/.test(page)) { console.error('no COUNT in the page'); process.exit(1); }

const TYPES = { html: 'text/html; charset=utf-8', js: 'text/javascript', css: 'text/css', svg: 'image/svg+xml', woff2: 'font/woff2', png: 'image/png' };
const server = createServer((q, a) => {
  let p = decodeURIComponent(q.url.split('?')[0]);
  p = p.startsWith(BASE) ? p.slice(BASE.length) : p.slice(1);
  if (!p || p.endsWith('/')) p += 'index.html';
  const f = normalize(join(ROOT, p));
  if (!f.startsWith(ROOT) || !existsSync(f)) { a.writeHead(404).end(); return; }
  const body = p === 'install/index.html' ? page.replace(/var COUNT = '[^']*'/, `var COUNT = '${COUNT}'`) : readFileSync(f);
  a.writeHead(200, { 'Content-Type': TYPES[p.split('.').pop()] || 'application/octet-stream' }).end(body);
}).listen(0, '127.0.0.1');
await new Promise((r) => server.on('listening', r));
const HERE = `http://127.0.0.1:${server.address().port}${BASE}`;

/* an FM-1 with other firmware: it reads the package once as that firmware, once as the update loader, and comes back as ours */
const fake = (o) => `(() => {
  const O = ${JSON.stringify(o)};
  const pack7 = (u) => { let a = 0, n = 0, o = []; for (const b of u) { a |= b << n; n += 8; while (n >= 7) { o.push(a & 127); a >>>= 7; n -= 7; } } if (n) o.push(a & 127); return o; };
  const unpack7 = (u) => { let a = 0, n = 0, o = []; for (const b of u) { a |= b << n; n += 7; if (n >= 8) { o.push(a & 255); a >>>= 8; n -= 8; } } return o; };
  const HS = [0xF0, 0, 0x32, 0x45, 0, 0, 0, 0x40, 0x7F, 0xF7].join(), UP = [0xF0, 0x22, 0x24, 0x35, 0x7F, 0xF7].join();
  const F = window.fakeFM1 = { name: 'FM-1_728', pass: 0, got: [[], []], asked: 0 };
  let at = 0, finish = 0, on = true;
  const port = (id, type, x) => { const p = { id, type, name: 'FM-1', manufacturer: 'M-VAVE', state: 'connected', connection: 'open', open: async () => p, close: async () => {}, addEventListener() {}, removeEventListener() {}, ...x }; return p; };
  const input = port('i0', 'input', { onmidimessage: null });
  const tx = (b) => setTimeout(() => on && input.onmidimessage && input.onmidimessage({ data: Uint8Array.from(b), target: input }), O.slow || 0);
  const req = (addr, len) => { F.asked++; const u = [0, 0x59, 0x30, 8, 0, 0, 0, addr & 255, (addr >>> 8) & 255, (addr >>> 16) & 255, (addr >>> 24) & 255, len & 255, len >> 8, 0]; let s = 0; for (let i = 6; i < 14; i++) s += u[i]; tx([0xF0, ...pack7([...u, ~s & 255]), 0xF7]); };
  const next = () => { if (O.stop && F.asked >= O.stop) return; if (at < O.total) req(at, Math.min(512, O.total - at)); else { finish = 1; req(F.pass ? 0xF0000000 : 0xE0000000, 8); } };
  const away = (name) => { on = false; input.state = output.state = 'disconnected'; setTimeout(() => { F.name = name; on = true; input.state = output.state = 'connected'; }, 800); };
  const output = port('o0', 'output', { send(b) {
    if (!on) return;
    const d = Array.from(b), j = d.join();
    if (j === HS) { const t = [...F.name].map((c) => c.charCodeAt(0)); tx([0xF0, ...pack7([0, 0x59, 0x11, 0, 0, 0, ...t, ...new Array(28 - t.length).fill(0)]), 0xF7]); return; }
    if (j === UP) { F.pass = F.name.startsWith('ota-') ? 1 : 0; at = 0; finish = 0; next(); return; }
    const u = unpack7(d.slice(1, -1));
    if (u[2] !== 0x30) return;
    if (finish) { finish = 0; away(F.pass ? O.product : 'ota-FM-1_728'); return; }
    const n = u[11] | u[12] << 8;
    for (let i = 0; i < n; i++) F.got[F.pass].push(u[14 + i]);
    at += n;
    next();
  } });
  if (O.nomidi) { Object.defineProperty(Navigator.prototype, 'requestMIDIAccess', { value: undefined, configurable: true }); return; }
  navigator.requestMIDIAccess = async () => ({ inputs: new Map(O.none ? [] : [['i0', input]]), outputs: new Map(O.none ? [] : [['o0', output]]), onstatechange: null, addEventListener() {}, removeEventListener() {} });
})()`;

const tmp = mkdtempSync(tmpdir() + '/tk-install-');
const chrome = spawn(CHROME, ['--headless=new', '--remote-debugging-port=0', '--user-data-dir=' + tmp, '--no-first-run', '--mute-audio', '--disable-background-timer-throttling', '--disable-renderer-backgrounding', '--disable-backgrounding-occluded-windows', 'about:blank'], { stdio: ['ignore', 'ignore', 'pipe'] });
const url = await new Promise((ok, no) => { let s = ''; chrome.stderr.on('data', (d) => { s += d; const m = /ws:\/\/\S+/.exec(s); if (m) ok(m[0]); }); setTimeout(() => no(new Error('no Chrome')), 15000); });
const sock = new WebSocket(url);
await new Promise((r) => { sock.onopen = r; });
let id = 0;
const wait = new Map(), out = [], errors = [], tabs = new Map();
const send = (method, params = {}, sessionId) => new Promise((a, b) => { const i = ++id; wait.set(i, [a, b]); sock.send(JSON.stringify({ id: i, method, params, sessionId })); });
const sleep = (t) => new Promise((r) => setTimeout(r, t));
sock.onmessage = (m) => {
  const d = JSON.parse(m.data);
  if (d.id) { const w = wait.get(d.id); wait.delete(d.id); d.error ? w[1](new Error(d.error.message)) : w[0](d.result); return; }
  if (d.method === 'Fetch.requestPaused') {                 // whatever is not this server's stops here
    const r = d.params.request;
    out.push({ tab: tabs.get(d.sessionId), url: r.url, method: r.method, body: r.postData, headers: r.headers });
    send('Fetch.fulfillRequest', { requestId: d.params.requestId, responseCode: 200, body: '' }, d.sessionId).catch(() => {});
  }
  if (d.method === 'Runtime.exceptionThrown') errors.push(d.params.exceptionDetails.exception?.description || d.params.exceptionDetails.text);
};
async function tab(name, { lang = 'en', w = 1280, h = 1000, keep = {}, ...o } = {}) {
  const { browserContextId } = await send('Target.createBrowserContext');      // (a visitor of its own: nothing kept from the others)
  const { targetId } = await send('Target.createTarget', { url: 'about:blank', browserContextId });
  const { sessionId: s } = await send('Target.attachToTarget', { targetId, flatten: true });
  tabs.set(s, name);
  await send('Page.enable', {}, s);
  await send('Runtime.enable', {}, s);
  await send('Fetch.enable', { patterns: [{ urlPattern: 'https://*' }] }, s);
  await send('Emulation.setDeviceMetricsOverride', { width: w, height: h, deviceScaleFactor: 1, mobile: w < 500 }, s);
  await send('Page.addScriptToEvaluateOnNewDocument', { source: `for (const [k, v] of Object.entries(${JSON.stringify(keep)})) try { localStorage.setItem(k, v); } catch (e) {}\n` + fake({ total: image.length, product: meta.product, ...o }) }, s);
  await send('Page.navigate', { url: `${HERE}install/?lang=${lang}` }, s);
  const js = async (e) => { const r = await send('Runtime.evaluate', { expression: e, awaitPromise: true, returnByValue: true }, s); if (r.exceptionDetails) throw new Error(r.exceptionDetails.exception?.description || r.exceptionDetails.text); return r.result.value; };
  for (let i = 0; i < 60 && !(await js(`document.readyState === 'complete' && !document.getElementById('go')?.disabled`)); i++) await sleep(100);
  const shot = async (n, full) => { if (pics) writeFileSync(join(pics, n + '.png'), Buffer.from((await send('Page.captureScreenshot', { format: 'png', captureBeyondViewport: !!full }, s)).data, 'base64')); };
  const install = async () => { await js(`document.getElementById('go').click()`); await sleep(200); await js(`document.getElementById('confirmgo').click()`); };
  const at = () => js(`document.getElementById('box').dataset.at || ''`);
  const until = async (x, ms = 60000) => { for (const end = Date.now() + ms; Date.now() < end;) { const v = await at(); if (x.includes(v)) return v; await sleep(100); } return 'never ' + x; };
  return { js, shot, install, at, until };
}
const seen = (t, i) => t.js(`(() => { const e = document.querySelector(${JSON.stringify(i)}); return !!e && e.getClientRects().length > 0 && getComputedStyle(e).visibility === 'visible'; })()`);
const told = (n) => out.filter((r) => r.tab === n && r.url === COUNT);

try {
  await Promise.all([
    (async () => {                                          // a whole install
      const t = await tab('whole');
      check(await seen(t, '#go') && await t.js(`document.getElementById('go').getBoundingClientRect().bottom < innerHeight`), 'the button is on the first screen');
      check((await t.js(`document.querySelector('h1').innerText`)).includes(meta.version), 'the version is in the title');
      check(await t.js(`!document.querySelector('.tk-consent')`), 'no analytics bar over the page');
      check(await seen(t, '#count') && await t.js(`document.getElementById('count').checked`), 'the count is said, with its box');
      await t.js(`document.getElementById('go').click()`);
      await sleep(300);
      check(await t.js(`document.getElementById('confirm').open && !document.getElementById('confirmgo').disabled`), 'the question before writing');
      await t.shot('ask');
      check(told('whole').length === 0, 'nothing counted before the install');
      await t.js(`document.getElementById('confirmgo').click()`);
      check(await t.until(['busy']) === 'busy', 'it goes on in the same place');
      await sleep(1500);
      check(await seen(t, '.mind') && await seen(t, '#bar') && !(await seen(t, '#go')), 'while it writes: the warning and the bar, no button');
      await t.shot('busy');
      check(await t.until(['done', 'fail']) === 'done', 'it ends with done', await t.js(`document.getElementById('alert').textContent`));
      await t.shot('done');
      check(await seen(t, '.next') && await t.js(`document.getElementById('bar').value`) === 100, 'and says what next');
      const got = await t.js(`Promise.all(window.fakeFM1.got.map(async (g) => [g.length, [...new Uint8Array(await crypto.subtle.digest('SHA-256', Uint8Array.from(g)))].map((b) => b.toString(16).padStart(2, '0')).join('')]))`);
      check(got.every(([n, h]) => n === image.length && h === want), 'the FM-1 was given the package, twice, byte for byte', got);
      await sleep(400);
      const c = told('whole');
      check(c.length === 1 && c[0].method === 'POST' && c[0].body === JSON.stringify({ v: meta.version }), 'counted once: the version and nothing else', c);
      check(c.length === 1 && !Object.keys(c[0].headers).some((k) => /^(cookie|referer)$/i.test(k)), 'without a cookie or the page\'s address', c[0]?.headers);
    })(),
    (async () => {                                          // a file the firmware does not take
      const t = await tab('refused', { stop: 2 });
      await t.install();
      check(await t.until(['fail'], 40000) === 'fail' && /did not take/.test(await t.js(`document.getElementById('alert').textContent`)), 'refused: said, with what to do');
      check(await seen(t, '#go') && await t.js(`!document.getElementById('go').disabled`), 'refused: the button is there to try again');
      check(told('refused').length === 0, 'refused: not counted');
      await t.shot('refused');
    })(),
    (async () => {                                          // no FM-1
      const t = await tab('none', { none: true, lang: 'ru' });
      await t.install();
      check(await t.until(['fail'], 40000) === 'fail' && await seen(t, '#portpick'), 'no FM-1: said, with the other ports');
      await t.shot('none');
    })(),
    (async () => {
      const t = await tab('cleared');
      await t.js(`document.getElementById('count').click()`);
      await t.install();
      check(await t.until(['done', 'fail']) === 'done' && (await sleep(400), told('cleared').length) === 0, 'the box cleared: installed, not counted');
      check(await t.js(`localStorage.getItem('terykons-count')`) === 'no', 'and remembered');
    })(),
    (async () => {
      const t = await tab('no', { keep: { 'terykons-analytics': 'no' } });
      check(!(await t.js(`document.getElementById('count').checked`)), 'a no to the analytics: the box is clear from the start');
    })(),
    (async () => {
      const t = await tab('nomidi', { nomidi: true });
      check(await t.at() === 'fail' && /Chrome or Edge/.test(await t.js(`document.getElementById('alert').textContent`)), 'a browser without MIDI: said at once');
      await t.shot('nomidi');
    })(),
    (async () => {                                          // another file for the stock firmware: said beside it, not above
      const t = await tab('stock');
      await t.js(`(() => { document.getElementById('stock').open = true; const d = new DataTransfer(); d.items.add(new File([new Uint8Array(5000)], 'FM-1.fwsc')); const f = document.getElementById('stockfile'); f.files = d.files; f.dispatchEvent(new Event('change', { bubbles: true })); })()`);
      await sleep(500);
      check(/not M-VAVE/.test(await t.js(`document.getElementById('stockstatus').textContent`)) && await t.at() === '' && await t.js(`document.getElementById('stockgo').disabled`), 'a wrong file for the stock firmware: said beside it, nothing to press', await t.js(`document.getElementById('stockstatus').textContent`));
    })(),
  ]);
  for (const lang of ['ru', 'uk', 'en', 'es']) for (const [w, h] of [[1280, 900], [360, 800]]) {
    const t = await tab(`${lang}${w}`, { lang, w, h });
    const r = await t.js(`(() => { document.querySelectorAll('details').forEach((d) => { d.open = true; }); return { wide: document.documentElement.scrollWidth > innerWidth + 1,
      empty: [...document.querySelectorAll('[data-t]')].filter((e) => !e.textContent.trim()).map((e) => e.dataset.t), go: document.getElementById('go').getBoundingClientRect().bottom }; })()`);
    check(!r.wide && !r.empty.length, `${lang} ${w}: every word there, nothing wider than the window`, r);
    await t.js(`document.querySelectorAll('details').forEach((d) => { d.open = false; }); scrollTo(0, 0)`);
    await t.shot(`${lang}-${w}`);
    if (lang === 'ru') { await t.js(`document.querySelectorAll('details').forEach((d) => { d.open = true; })`); await t.shot(`${lang}-${w}-open`, true); }
  }
  check(!out.some((r) => r.url !== COUNT), 'nothing else asked for outside the site', [...new Set(out.map((r) => r.url))]);
  check(!errors.length, 'no errors on the page', errors);
} finally {
  sock.close(); chrome.kill(); server.close(); await sleep(400);
  rmSync(tmp, { recursive: true, force: true, maxRetries: 5 });
}
console.log(fails ? `${fails} failed` : 'install_page_test: ok');
process.exit(fails ? 1 : 0);
