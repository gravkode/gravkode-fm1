// SPDX-License-Identifier: MPL-2.0
// The site's install page as built (terykons/site/build.py), in Chrome, against a stand-in FM-1 on a fake WebMIDI: a whole
// install and what the FM-1 was given, a refused file, the six languages at two widths, and the count (web/install_app.js):
// what is sent, once, only after an install, and not after a no to the analytics or from another place than the site. Then the
// page "a bug or an idea" (theme/feedback.js): what the install page hands on to it, what it sends and what it says to
// every answer. Nothing leaves this machine.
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
const ROOT = resolve(site), COUNT = 'https://count.test/exec', FEED = 'https://feed.test/exec', BASE = '/gravkode-fm1/';
const CHROME = process.env.CHROME || ['/Applications/Google Chrome.app/Contents/MacOS/Google Chrome', '/usr/bin/google-chrome', '/usr/bin/chromium'].find(existsSync);
let fails = 0;
const check = (ok, msg, more) => { console.log(`${ok ? 'ok  ' : 'FAIL'} ${msg}${ok || more === undefined ? '' : ': ' + JSON.stringify(more)}`); if (!ok) fails++; };

const page = readFileSync(join(ROOT, 'install/index.html'), 'utf8');
const meta = JSON.parse(/const meta = (\{.*?\});\n/.exec(page)[1]);
const image = logicalImage(new Uint8Array(readFileSync(join(ROOT, 'install', meta.pkg))));
const want = createHash('sha256').update(image).digest('hex');
if (!/var COUNT = '[^']+', SITE = 'gravkode\.github\.io'/.test(page)) { console.error('no COUNT in the page'); process.exit(1); }

const TYPES = { html: 'text/html; charset=utf-8', js: 'text/javascript', css: 'text/css', svg: 'image/svg+xml', woff2: 'font/woff2', png: 'image/png' };
const server = createServer((q, a) => {
  let p = decodeURIComponent(q.url.split('?')[0]);
  p = p.startsWith(BASE) ? p.slice(BASE.length) : p.slice(1);
  if (!p || p.endsWith('/')) p += 'index.html';
  const f = normalize(join(ROOT, p));
  if (!f.startsWith(ROOT) || !existsSync(f)) { a.writeHead(404).end(); return; }
  const body = p.endsWith('feedback/index.html') ? readFileSync(f, 'utf8').replace(/data-to="[^"]*" data-site="[^"]*"/, `data-to="${FEED}" data-site="${q.url.includes('away') ? 'else.test' : '127.0.0.1'}"`) : p === 'install/index.html' ? page.replace(/var COUNT = '[^']*'/, `var COUNT = '${COUNT}'`).replace(/SITE = '[^']*'/, `SITE = '${q.url.includes('away') ? 'else.test' : '127.0.0.1'}'`) : readFileSync(f);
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
    if (j === '240,125,76,71,247') { for (const x of ['reset 3, pc 0800abcd', 'last page MIX', 'end']) tx([0xF0, 0x7D, 0x4C, 0x47, ...[...x].map((c) => c.charCodeAt(0)), 0xF7]); return; }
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
const wait = new Map(), out = [], errors = [], tabs = new Map(), answer = {};
const send = (method, params = {}, sessionId) => new Promise((a, b) => { const i = ++id; wait.set(i, [a, b]); sock.send(JSON.stringify({ id: i, method, params, sessionId })); });
const sleep = (t) => new Promise((r) => setTimeout(r, t));
sock.onmessage = (m) => {
  const d = JSON.parse(m.data);
  if (d.id) { const w = wait.get(d.id); wait.delete(d.id); d.error ? w[1](new Error(d.error.message)) : w[0](d.result); return; }
  if (d.method === 'Fetch.requestPaused') {                 // whatever is not this server's stops here
    const r = d.params.request;
    out.push({ tab: tabs.get(d.sessionId), url: r.url, method: r.method, body: r.postData, headers: r.headers });
    send('Fetch.fulfillRequest', { requestId: d.params.requestId, ...(r.url === FEED ? { responseCode: answer[tabs.get(d.sessionId)] === 500 ? 500 : 200, responseHeaders: [{ name: 'Access-Control-Allow-Origin', value: '*' }], body: Buffer.from(String(answer[tabs.get(d.sessionId)] ?? 'ok')).toString('base64') } : { responseCode: 200, body: '' }) }, d.sessionId).catch(() => {});
  }
  if (d.method === 'Runtime.exceptionThrown') errors.push(d.params.exceptionDetails.exception?.description || d.params.exceptionDetails.text);
};
async function tab(name, { lang = 'en', w = 1280, h = 1000, keep = {}, ask = '', to = '', ...o } = {}) {
  const { browserContextId } = await send('Target.createBrowserContext');      // (a visitor of its own: nothing kept from the others)
  const { targetId } = await send('Target.createTarget', { url: 'about:blank', browserContextId });
  const { sessionId: s } = await send('Target.attachToTarget', { targetId, flatten: true });
  tabs.set(s, name);
  await send('Page.enable', {}, s);
  await send('Runtime.enable', {}, s);
  await send('Fetch.enable', { patterns: [{ urlPattern: 'https://*' }] }, s);
  await send('Emulation.setDeviceMetricsOverride', { width: w, height: h, deviceScaleFactor: 1, mobile: w < 500 }, s);
  await send('Page.addScriptToEvaluateOnNewDocument', { source: `for (const [k, v] of Object.entries(${JSON.stringify(keep)})) try { localStorage.setItem(k, v); } catch (e) {}\n` + fake({ total: image.length, product: meta.product, ...o }) }, s);
  await send('Page.navigate', { url: HERE + (to || `install/?lang=${lang}${ask}`) }, s);
  const js = async (e) => { const r = await send('Runtime.evaluate', { expression: e, awaitPromise: true, returnByValue: true }, s); if (r.exceptionDetails) throw new Error(r.exceptionDetails.exception?.description || r.exceptionDetails.text); return r.result.value; };
  for (let i = 0; i < 60 && !(await js(`document.readyState === 'complete' && !document.getElementById('go')?.disabled`)); i++) await sleep(100);
  const shot = async (n, full) => { if (pics) writeFileSync(join(pics, n + '.png'), Buffer.from((await send('Page.captureScreenshot', { format: 'png', captureBeyondViewport: !!full }, s)).data, 'base64')); };
  const install = async () => { await js(`document.getElementById('go').click()`); await sleep(200); await js(`document.getElementById('confirmgo').click()`); };
  const at = () => js(`document.getElementById('box').dataset.at || ''`);
  const until = async (x, ms = 60000) => { for (const end = Date.now() + ms; Date.now() < end;) { const v = await at(); if (x.includes(v)) return v; await sleep(100); } return 'never ' + x; };
  return { js, shot, install, at, until };
}
const seen = (t, i) => t.js(`(() => { const e = document.querySelector(${JSON.stringify(i)}); return !!e && e.getClientRects().length > 0 && getComputedStyle(e).visibility === 'visible'; })()`);
const said = (n) => out.filter((r) => r.tab === n && r.url === FEED).map((r) => JSON.parse(r.body));
const gone = async (t, x) => { for (let i = 0; i < 60; i++) { await sleep(100); if (await t.js(`location.pathname.endsWith(${JSON.stringify(x)}) && document.readyState === 'complete'`).catch(() => false)) return true; } return false; };
const write = (t, text, back, kind) => t.js(`(() => { const e = (i) => document.getElementById(i); ${kind ? `document.querySelector('[value=${kind}]').click();` : ''} e('fb-text').value = ${JSON.stringify(text)}; e('fb-back').value = ${JSON.stringify(back)}; e('fb-go').click(); })()`).then(() => sleep(500));
const word = (t, i) => t.js(`document.getElementById(${JSON.stringify(i)}).textContent`);
const told = (n) => out.filter((r) => r.tab === n && r.url === COUNT);

try {
  await Promise.all([
    (async () => {                                          // a whole install
      const t = await tab('whole');
      check(await seen(t, '#go') && await t.js(`document.getElementById('go').getBoundingClientRect().bottom < innerHeight`), 'the button is on the first screen');
      check((await t.js(`document.querySelector('h1').innerText`)).includes(meta.version), 'the version is in the title');
      check(await seen(t, '.hub') && await t.js(`(() => { const a = document.querySelector('.hub'); return a.href === 'https://thefirmwarehub.com/?q=terykons' && a.target === '_blank' && a.getBoundingClientRect().bottom < innerHeight; })()`), 'the other way, the hub: beside it, in a tab of its own');
      check(await t.js(`!document.querySelector('.tk-consent')`), 'no analytics bar over the page');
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
      check(await seen(t, '#tellus'), 'refused: a way to tell the author');
      const [alert, log] = await t.js(`[document.getElementById('alert').textContent, document.getElementById('log').textContent.replace(/^ +at .*\\n/gm, '').trim()]`);
      await t.js(`document.getElementById('tellus').click()`);
      check(await gone(t, '/en/feedback/') && await seen(t, '#fb-log') && !(await seen(t, '#fb-ver')), 'it opens the form, in the same language, with the log');
      const l = await word(t, 'fb-logt');
      check(new RegExp(`^Terykons ${meta.version}, Chrome \\d+, \\w+\\n`).test(l) && l.includes(alert.slice(0, 60)) && l.endsWith(log.slice(-200)) && l.length <= 2200, 'the log: the version, the browser, what was said and the end of it', l);
      await t.js(`document.querySelector('#fb-log details').open = true`);
      await t.shot('form-log', true);
      await write(t, ' It stops at once. ', ' me@mail.test ');
      const m = said('refused');
      check(m.length === 1 && JSON.stringify(m[0]) === JSON.stringify({ k: 'bug', t: 'It stops at once.', c: 'me@mail.test', v: '', l }), 'sent: the words, the contact and the log that was seen', m);
      const h = out.find((r) => r.url === FEED && r.tab === 'refused').headers;
      check(!Object.keys(h).some((k) => /^(cookie|referer)$/i.test(k)), 'without a cookie or the page\'s address', h);
      check(await seen(t, '#fb-done') && !(await seen(t, '#fb')), 'and it says that it arrived');
      await t.shot('form-done');
      await t.js(`document.getElementById('fb-more').click()`);
      check(await seen(t, '#fb') && !(await seen(t, '#fb-log')) && await seen(t, '#fb-ver') && await t.js(`!sessionStorage.length && !document.getElementById('fb-text').value`), 'another one starts empty, without the log');
    })(),
    (async () => {                                          // no FM-1
      const t = await tab('none', { none: true, lang: 'ru' });
      await t.install();
      check(await t.until(['fail'], 40000) === 'fail' && await seen(t, '#portpick'), 'no FM-1: said, with the other ports');
      await t.shot('none');
    })(),
    ...[['no', { keep: { 'terykons-analytics': 'no' } }, 'a no to the analytics'], ['away', { ask: '&away' }, 'another place than the site']].map(async ([n, o, what]) => {
      const t = await tab(n, o);
      await t.install();
      check(await t.until(['done', 'fail']) === 'done' && (await sleep(400), told(n).length) === 0, `${what}: installed, not counted`);
    }),
    (async () => {
      const t = await tab('nomidi', { nomidi: true });
      check(await t.at() === 'fail' && /Chrome or Edge/.test(await t.js(`document.getElementById('alert').textContent`)), 'a browser without MIDI: said at once');
      check(!(await seen(t, '#tellus')), 'a browser without MIDI: nothing to report');
      await t.shot('nomidi');
    })(),
    (async () => {                                          // the record of a crash
      const t = await tab('crash', { lang: 'uk' });
      await t.js(`document.getElementById('fix').open = true; document.getElementById('reportgo').click()`);
      for (let i = 0; i < 100 && !(await seen(t, '#reportsend')); i++) await sleep(100);
      await t.js(`document.getElementById('reportsend').click()`);
      check(await gone(t, '/gravkode-fm1/feedback/') && /збій/.test(await word(t, 'fb-logh')) && /pc 0800abcd\nlast page MIX$/.test(await word(t, 'fb-logt')), 'a crash report goes on to the form');
      await t.js(`document.getElementById('fb-drop').click()`);
      await write(t, 'Завис', '');
      check(said('crash').length === 1 && said('crash')[0].l === '', 'left out: not sent', said('crash'));
    })(),
    (async () => {                                          // the form by itself
      const t = await tab('form', { to: 'ru/feedback/#log' });
      check(!(await seen(t, '#fb-log')) && await seen(t, '#fb-ver'), 'the form alone: no log');
      await write(t, ' ', '');
      check(said('form').length === 0 && await seen(t, '#fb-bad') && await t.js(`document.activeElement.id`) === 'fb-text', 'nothing written: said, nothing sent');
      await write(t, 'Молчит D3', 'вот так');
      check(said('form').length === 0 && await t.js(`document.activeElement.id`) === 'fb-back', 'not a contact: said, nothing sent');
      for (const [a, want] of [[500, 'Не ушло'], ['<html>', 'Не ушло'], ['busy', 'через час']]) {
        answer.form = a;
        await write(t, 'Молчит D3', '@Some.name_1');
        check((await word(t, 'fb-bad')).includes(want) && await t.js(`document.getElementById('fb-text').value`) === 'Молчит D3' && !(await t.js(`document.getElementById('fb-go').disabled`)), `the answer ${a}: said, the text stays`, await word(t, 'fb-bad'));
      }
      await t.shot('form-fail', true);
      answer.form = 'ok';
      await t.js(`document.getElementById('fb-v').value = ${JSON.stringify(meta.version)}`);
      await write(t, 'Молчит D3', 'https://www.instagram.com/some.name_1/?hl=ru');
      check(JSON.stringify(said('form').at(-1)) === JSON.stringify({ k: 'bug', t: 'Молчит D3', c: 'some.name_1', v: meta.version, l: '' }) && await seen(t, '#fb-done'), 'a bug: with the version', said('form').at(-1));
      await t.js(`document.getElementById('fb-more').click()`);
      await write(t, 'Хочу свинг на дорожку', '', 'idea');
      check(JSON.stringify(said('form').at(-1)) === JSON.stringify({ k: 'idea', t: 'Хочу свинг на дорожку', c: '', v: '', l: '' }), 'an idea: without one', said('form').at(-1));
    })(),
    (async () => {
      const t = await tab('trial', { to: 'en/feedback/?away' });
      await write(t, 'A trial', '');
      check(said('trial').length === 0 && await seen(t, '#fb-bad'), 'the form in another place than the site: nothing sent, and said so');
    })(),
    (async () => {                                          // another file for the stock firmware: said beside it, not above
      const t = await tab('stock');
      await t.js(`(() => { document.getElementById('stock').open = true; const d = new DataTransfer(); d.items.add(new File([new Uint8Array(5000)], 'FM-1.fwsc')); const f = document.getElementById('stockfile'); f.files = d.files; f.dispatchEvent(new Event('change', { bubbles: true })); })()`);
      await sleep(500);
      check(/not M-VAVE/.test(await t.js(`document.getElementById('stockstatus').textContent`)) && await t.at() === '' && await t.js(`document.getElementById('stockgo').disabled`), 'a wrong file for the stock firmware: said beside it, nothing to press', await t.js(`document.getElementById('stockstatus').textContent`));
    })(),
  ]);
  for (const lang of ['ru', 'uk', 'en', 'es', 'fr', 'de']) for (const [w, h] of [[1280, 900], [360, 800]]) {
    const t = await tab(`${lang}${w}`, { lang, w, h });
    const r = await t.js(`(() => { document.querySelectorAll('details').forEach((d) => { d.open = true; }); return { wide: document.documentElement.scrollWidth > innerWidth + 1,
      empty: [...document.querySelectorAll('[data-t]')].filter((e) => !e.textContent.trim()).map((e) => e.dataset.t), go: document.getElementById('go').getBoundingClientRect().bottom }; })()`);
    check(!r.wide && !r.empty.length, `${lang} ${w}: every word there, nothing wider than the window`, r);
    await t.js(`document.querySelectorAll('details').forEach((d) => { d.open = false; }); scrollTo(0, 0)`);
    await t.shot(`${lang}-${w}`);
    if (lang === 'ru') { await t.js(`document.querySelectorAll('details').forEach((d) => { d.open = true; })`); await t.shot(`${lang}-${w}-open`, true); }
  }
  for (const [lang, to] of [['ru', 'ru/feedback/'], ['uk', 'feedback/'], ['en', 'en/feedback/'], ['es', 'es/feedback/'], ['fr', 'fr/feedback/'], ['de', 'de/feedback/']]) for (const [w, h] of [[1280, 900], [360, 800]]) {
    const t = await tab(`form${lang}${w}`, { to, w, h, keep: { 'terykons-analytics': 'no', 'terykons-lang': lang } });
    const r = await t.js(`({ wide: document.documentElement.scrollWidth > innerWidth + 1, foot: [...document.querySelectorAll('.tk-foot a')].some((a) => a.pathname === location.pathname) })`);
    check(!r.wide && r.foot, `the form ${lang} ${w}: nothing wider than the window, and in the footer`, r);
    await t.shot(`form-${lang}-${w}`, true);
  }
  check(!out.some((r) => r.url !== COUNT && r.url !== FEED), 'nothing else asked for outside the site', [...new Set(out.map((r) => r.url))]);
  check(!errors.length, 'no errors on the page', errors);
} finally {
  sock.close(); chrome.kill(); server.close(); await sleep(400);
  rmSync(tmp, { recursive: true, force: true, maxRetries: 5 });
}
console.log(fails ? `${fails} failed` : 'install_page_test: ok');
process.exit(fails ? 1 : 0);
