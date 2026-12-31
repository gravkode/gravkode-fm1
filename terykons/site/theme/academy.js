/* SPDX-License-Identifier: MPL-2.0 */
/* The Academy: how far this visitor has come (kept in this browser only), and the interactive lesson around lesson/player.js.
   The page is whole without it. The emulator is asked for by the button Start, never before. */
(function () {
  'use strict';
  var KEY = 'terykons-academy';
  function kept() { try { return JSON.parse(localStorage.getItem(KEY)) || {}; } catch (e) { return {}; } }
  function keep(name, v) { try { var a = kept(); a[name] = v; localStorage.setItem(KEY, JSON.stringify(a)); } catch (e) {} }
  function el(tag, cls, text) { var x = document.createElement(tag); if (cls) x.className = cls; if (text) x.textContent = text; return x; }
  function fill(t, v) { return t.replace(/\{(\w+)\}/g, function (m, k) { return v[k] === undefined ? m : v[k]; }); }

  /* the overview: what is done */
  var over = document.getElementById('academy');
  if (over) {
    var say = JSON.parse(over.dataset.say), had = kept();
    [].forEach.call(over.querySelectorAll('[data-lesson]'), function (li) {
      var p = had[li.dataset.lesson];
      if (!p) return;
      li.classList.add(p.d ? 'done' : 'begun');
      li.querySelector('h3').after(el('p', 'prog', p.d ? say.done : fill(say.at, { n: p.s + 1, m: li.dataset.steps })));
    });
  }

  /* a lesson */
  var lab = document.getElementById('lab');
  if (!lab) return;
  var L = JSON.parse(lab.dataset.lab), W = L.w, box = lab.querySelector('.labfm1'), poster = lab.querySelector('.poster'), text = lab.querySelector('.labtext');
  var steps = [].slice.call(lab.querySelectorAll('.lstep')), player = null, frame = null, asked = null, last = {}, ui = {};
  function button(cls, words, f) { var b = el('button', 'btn small ' + cls, words); b.type = 'button'; b.addEventListener('click', f); return b; }

  function door() {                               /* the poster's buttons: from the start, or on from where it was left */
    var old = poster.querySelector('.acts'), p = el('p', 'acts'), at = kept()[L.name];
    if (old) old.remove();
    var err = poster.querySelector('.err'); if (err) err.remove();
    var on = at && !at.d && at.s > 0 && at.s < steps.length;
    if (on) p.append(button('go', fill(W.cont, { n: at.s + 1 }), function () { start(at.s); }));
    p.append(button(on ? '' : 'go', on ? W.over : W.start, function () { start(0); }));
    p.addEventListener('pointerdown', ready);
    poster.append(p);
  }
  function ready() {                              /* the emulator's page and the player, a moment before they are needed; no sound yet */
    if (asked) return asked;
    frame = el('iframe'); frame.title = document.querySelector('.poster h3').textContent; frame.allow = 'autoplay; midi'; frame.hidden = false;
    frame.className = 'waiting';
    box.append(frame);
    asked = Promise.all([import(new URL(L.player, location.href).href), fetch(L.data).then(function (r) { if (!r.ok) throw new Error(L.data + ': ' + r.status); return r.json(); })]).then(function (x) {
      var d = x[1], b = function (t) { return Uint8Array.from(atob(t), function (c) { return c.charCodeAt(0); }); };
      if (d.from) { d.from.settings = b(d.from.settings); Object.keys(d.from.files).forEach(function (k) { d.from.files[k] = b(d.from.files[k]); }); }
      player = new x[0].Player(frame, d);
      window.academy = player;
      player.on('change', show);
      return player.fm1.loaded;
    });
    var mine = asked;
    asked.catch(function () { if (asked === mine) { asked = null; if (frame) frame.remove(); frame = null; } });      /* (asked for afresh next time) */
    return asked;
  }

  function build() {                              /* what stands round the step and round the FM-1 while the lesson runs */
    ui.count = el('p', 'tagline'); ui.bar = el('div', 'dots'); ui.bar.setAttribute('aria-hidden', 'true');
    steps.forEach(function () { ui.bar.append(el('i')); });
    ui.head = el('div', 'labhead'); ui.head.append(ui.count, ui.bar);
    ui.say = el('p', 'labsay'); ui.say.setAttribute('role', 'status');
    ui.prev = button('', W.back, function () { player.back().then(turned); });
    ui.next = button('go', W.next, function () { var v = player.view(); if (v.done && v.last) end(); else player.next().then(turned); });
    ui.show = button('quiet', W.show, function () { if (player.view().showing) player.stop(); else player.show(); });
    ui.again = button('quiet', W.again, function () { player.again(); });
    ui.nav = el('div', 'labnav'); ui.nav.append(ui.prev, ui.next, ui.show, ui.again);
    text.querySelector('h2').after(ui.head);
    text.append(ui.say, ui.nav);
    ui.top = el('div', 'labtop');
    if (L.compare) {
      ui.was = button('', W.was, function () { player.before(true); }); ui.now = button('', W.now, function () { player.before(false); });
      ui.ab = el('div', 'ab'); ui.ab.setAttribute('role', 'group'); ui.ab.setAttribute('aria-label', W.ab); ui.ab.append(ui.was, ui.now);
      ui.top.append(ui.ab);
    }
    ui.top.append(button('quiet', W.restart, function () { player.restart().then(turned); }), button('quiet', W.close, close));
    box.prepend(ui.top);
    ui.hint = el('span', 'hint');
    ui.strip = el('div', 'strip'); ui.act = el('div', 'act'); ui.act.setAttribute('aria-hidden', 'true');      /* a narrow screen: what to do now, beside the FM-1 too */
    ui.on = button('go', W.next, function () { ui.next.click(); });
    ui.strip.append(ui.act, ui.on); ui.top.after(ui.strip);
    lab.classList.add('on');
  }
  function turned() { if (ui.nav) turn(); }
  function turn(first) {                          /* another step: read from its heading */
    var h = steps[player.view().step].querySelector('h3');
    h.focus({ preventScroll: true });
    var r = text.getBoundingClientRect();
    if (first || r.top < 60 || r.top > innerHeight * .6) text.scrollIntoView({ block: 'start', behavior: matchMedia('(prefers-reduced-motion: reduce)').matches ? 'auto' : 'smooth' });
  }
  function start(at) {
    poster.querySelector('.acts').remove();
    var wait = el('p', 'acts', W.loading); wait.setAttribute('role', 'status'); poster.append(wait);
    ready().then(function () {
      var tap = setTimeout(function () {          /* (a browser that wants a touch of its own before any sound) */
        if (player && player.fm1.ac && player.fm1.ac.state === 'suspended') { wait.textContent = ''; wait.append(button('go', W.tap, function () { player.fm1.ac.resume(); })); }
      }, 2500);
      return player.start(at).finally(function () { clearTimeout(tap); });
    }).then(function () { build(); poster.hidden = true; frame.className = ''; show(player.view()); turn(true); }, function (e) {
      if (window.console) console.error(e);
      close();
      poster.append(el('p', 'err', W.fail));
    });
  }
  function close() {
    if (player) { try { player.close(); } catch (e) {} }
    [ui.head, ui.say, ui.nav, ui.top, ui.hint, ui.end, ui.strip].forEach(function (x) { if (x) x.remove(); });
    if (frame) frame.remove();
    player = frame = asked = null; ui = {}; last = {};
    lab.classList.remove('on', 'busy', 'old');
    steps.forEach(function (s) { s.classList.remove('now', 'done'); [].forEach.call(s.querySelectorAll('.do li'), function (x) { x.classList.remove('now', 'done'); x.removeAttribute('aria-current'); }); });
    poster.hidden = false;
    door();
    var b = poster.querySelector('button'); if (b) b.focus();
  }
  function end() {
    keep(L.name, { s: 0, d: 1 });
    ui.end = el('div', 'labend'); ui.end.append(el('p', 'bt', W.end), el('p', '', W.end_t));
    var a = document.querySelector('.near .nx');
    if (a) { var b = el('a', 'btn go', a.querySelector('b').textContent); b.href = a.href; var p = el('p', 'acts'); p.append(b); ui.end.append(p); }
    ui.end.tabIndex = -1;
    ui.nav.after(ui.end); ui.next.hidden = ui.on.hidden = true; ui.end.focus();
  }

  /* (a page out of sight gets its timers once a second: a hand that lets go so late would hold the button) */
  document.addEventListener('visibilitychange', function () { if (document.hidden && player && player.view().showing) player.stop(); });

  function hint(h) {
    if (!h) return '';
    if (h.value !== undefined) return fill(W.value, { v: h.value });
    if (h.extra) return fill(W.extra, { n: h.extra.join(', ') });
    if (h.wrong) return fill(W.wrong, { n: h.wrong, k: h.key });
    if (h.stray) return fill(W.stray, { n: h.stray });
    if (h.silent) return W.silent;
    return h.hold ? W.hold : '';
  }
  function show(v) {                              /* the player's view on the page */
    if (!ui.nav) return;
    if (ui.end && !(v.done && v.last)) { ui.end.remove(); ui.end = null; ui.next.hidden = false; }
    lab.classList.toggle('busy', v.busy); lab.classList.toggle('old', v.before);
    if (v.busy) box.setAttribute('aria-busy', 'true'); else box.removeAttribute('aria-busy');
    steps.forEach(function (s, i) { s.classList.toggle('now', i === v.step); });
    [].forEach.call(ui.bar.children, function (x, i) { x.className = i < v.step || i === v.step && v.done ? 'done' : i === v.step ? 'now' : ''; });
    ui.count.textContent = fill(W.stepof, { n: v.step + 1, m: steps.length });
    var li = [].slice.call(steps[v.step].querySelectorAll('.do li'));
    li.forEach(function (x, i) {
      x.classList.toggle('done', i < v.row); x.classList.toggle('now', i === v.row);
      if (i === v.row) x.setAttribute('aria-current', 'step'); else x.removeAttribute('aria-current');
    });
    var h = v.hint, t = hint(h), now = li[v.row];
    if (now && h && h.of) {
      ui.hint.textContent = ''; ui.hint.className = 'hint line'; ui.hint.style.setProperty('--p', Math.min(100, 100 * h.rest / h.of).toFixed(0) + '%');
    } else { ui.hint.className = 'hint'; ui.hint.textContent = t; }
    if (now && (t || h && h.of)) { if (ui.hint.parentNode !== now) now.append(ui.hint); } else ui.hint.remove();
    ui.act.innerHTML = now ? now.innerHTML : ''; if (!now) ui.act.textContent = v.busy ? W.busy : v.rows ? W.done : W.pc;
    ui.act.className = now || !v.rows ? 'act' : 'act good'; ui.on.hidden = !v.done || v.busy || v.before || !!ui.end; ui.on.textContent = v.last ? W.finish : W.next;
    var said = v.before ? W.was_t : v.busy ? W.busy : v.done ? v.rows ? W.done : W.pc : h && (h.extra || h.wrong || h.stray || h.silent) ? t : '';
    if (ui.say.textContent !== said) ui.say.textContent = said;
    ui.say.classList.toggle('good', v.done && !!v.rows && !v.busy && !v.before);
    ui.next.textContent = v.done ? v.last ? W.finish : W.next : W.skip;
    ui.next.classList.toggle('go', v.done);
    ui.prev.disabled = v.busy || v.before || v.step === 0;
    ui.next.disabled = ui.again.disabled = v.busy || v.before;
    ui.show.disabled = v.busy && !v.showing || v.before || !v.rows;
    ui.show.textContent = v.showing ? W.enough : W.show;
    if (ui.ab) { ui.was.disabled = ui.now.disabled = v.busy || v.showing; ui.was.setAttribute('aria-pressed', String(v.before)); ui.now.setAttribute('aria-pressed', String(!v.before)); }
    if (!v.busy && !v.before && (last.step !== v.step || last.done !== v.done)) {
      last = { step: v.step, done: v.done };
      var was = kept()[L.name], s = v.step + (v.done ? 1 : 0);
      if (s < steps.length) { if (!was || !was.d) keep(L.name, { s: s, d: 0 }); } else keep(L.name, { s: 0, d: 1 });
    }
  }
  /* a recording of the page plays: the FM-1 is quiet meanwhile */
  ['play', 'pause', 'ended'].forEach(function (t) {
    document.addEventListener(t, function () {
      if (!player || !player.fm1.out) return;
      player.fm1.hush([].some.call(document.querySelectorAll('audio'), function (a) { return !a.paused && !a.muted; }));
    }, true);
  });
  door();
})();
