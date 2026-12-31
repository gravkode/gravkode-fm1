/* SPDX-License-Identifier: MPL-2.0 */
/* The interactive drawings: gen/widgets.py makes them whole, these make them move. A slider is an input of the browser's, so
   a finger, the arrow keys and a screen reader work it as any other */
(function () {
  'use strict';
  var all = function (s, r) { return [].slice.call((r || document).querySelectorAll(s)); };

  /* LIVE's effects: a key picked, its two bars; the cart goes over them, a sixteenth at a time */
  all('[data-w=cuts]').forEach(function (w) {
    var picks = all('.picks button', w), rows = all('.fxs li', w), cart = w.querySelector('.cart'), run = w.querySelector('.run'), on = 0, at = 0, t = null;
    function draw() {
      rows.forEach(function (r, i) {
        r.hidden = i !== on;
        all('.c', r).forEach(function (c, k) { c.classList.toggle('now', !!t && i === on && k === at); });
      });
      picks.forEach(function (b, i) { b.setAttribute('aria-pressed', i === on); });
      cart.classList.toggle('jump', !at);
      cart.style.setProperty('--x', at / 31);
    }
    function stop() { clearInterval(t); t = null; at = 0; run.textContent = w.dataset.play; run.setAttribute('aria-pressed', 'false'); draw(); }
    picks.forEach(function (b, i) { b.addEventListener('click', function () { on = i; draw(); }); });
    run.addEventListener('click', function () {
      if (t) return stop();
      run.textContent = w.dataset.stop; run.setAttribute('aria-pressed', 'true');
      t = setInterval(function () { at = (at + 1) % 32; draw(); }, 125); draw();
    });
    w.classList.add('on'); draw();
  });

  /* LIVE's knobs: how finely the effects cut; the filter's cutoff (dsp/grav_engine.c); what the other two add (performance.c) */
  all('[data-w=livek]').forEach(function (w) {
    var say = JSON.parse(w.dataset.say);
    function hz(v) {
      var f = 440 * Math.pow(2, ((v < 0 ? 135 : 15) + 2.1 * v - 69) / 12), s = f >= 1000 ? (f / 1000).toFixed(1) + ' kHz' : Math.round(f) + ' Hz';
      return say.comma ? s.replace('.', ',') : s;
    }
    all('.mac', w).forEach(function (m) {
      var r = m.querySelector('input'), kind = m.dataset.kind;
      function draw() {
        var v = +r.value;
        all('output', m).forEach(function (o) {
          var to;
          if (kind === 'cut') { o.textContent = say.fine[v > 87 ? 3 : v > 62 ? 2 : v > 24 ? 1 : 0]; to = v; }
          else if (kind === 'filter') { o.textContent = v ? hz(v) + ', ' + (v < 0 ? say.lp : say.hp) : say.off; to = v + 50; }
          else { to = Math.min(100, +o.dataset.base + o.dataset.depth * v / 100); o.textContent = Math.round(to); }
          o.parentNode.querySelector('.now').style.left = to + '%';
        });
      }
      r.addEventListener('input', draw); draw();
    });
  });

  /* the song: where the slider stands, the row that plays */
  all('[data-w=song]').forEach(function (w) {
    var song = JSON.parse(w.dataset.song), say = JSON.parse(w.dataset.say), r = w.querySelector('input'), b = w.querySelector('.ctl button'), out = w.querySelector('.said'), head = w.querySelector('.lanes em'), blk = all('.blk', w), t = null;
    function draw() {
      var at = r.value - 1, i = 0, from = 0;
      while (at >= from + song[i][1]) from += song[i++][1];
      var s = song[i];
      blk.forEach(function (x, k) { x.classList.toggle('now', k === i); });
      head.style.left = (at + .5) / r.max * 100 + '%';
      var text = say.said.replace('{r}', i + 1).replace('{p}', 'P' + s[0]).replace('{i}', at - from + 1).replace('{n}', s[1]).replace('{m}', s[2].length ? say.muted.replace('{t}', s[2].join(', ')) : say.all);
      if (!t) out.textContent = text; else { out.setAttribute('aria-live', 'off'); out.textContent = text; }
      r.setAttribute('aria-valuetext', r.value + ' / ' + r.max);
    }
    function stop() { clearInterval(t); t = null; b.textContent = say.play; b.setAttribute('aria-pressed', 'false'); out.removeAttribute('aria-live'); }
    b.addEventListener('click', function () {
      if (t) return stop();
      if (r.value === r.max) r.value = 1;
      b.textContent = say.stop; b.setAttribute('aria-pressed', 'true');
      t = setInterval(function () { if (+r.value >= +r.max) stop(); else { r.value = +r.value + 1; draw(); } }, 700); draw();
    });
    r.addEventListener('input', draw); draw();
  });

  /* a step taken through the sequencer's questions */
  all('[data-w=step]').forEach(function (w) {
    var said = JSON.parse(w.dataset.s), cells = all('.cellsx button', w), li = all('.flow li', w), off = w.querySelector('.offsay'), run = w.querySelector('.run'), t = null;
    function show(i) {
      var s = said[i];
      cells.forEach(function (c) { c.setAttribute('aria-pressed', String(+c.dataset.i === i)); });
      off.hidden = !!s; li[0].parentNode.hidden = !s;
      if (s) li.forEach(function (l, k) { l.querySelector('span').innerHTML = s[k][0]; l.classList.toggle('lit', s[k][1]); });
    }
    function stop() { clearInterval(t); t = null; run.textContent = w.dataset.run; run.setAttribute('aria-pressed', 'false'); w.querySelector('.flow').setAttribute('aria-live', 'polite'); }
    cells.forEach(function (c) { c.addEventListener('click', function () { stop(); show(+c.dataset.i); }); });
    run.addEventListener('click', function () {
      if (t) return stop();
      var i = 0; run.textContent = w.dataset.stop; run.setAttribute('aria-pressed', 'true'); w.querySelector('.flow').setAttribute('aria-live', 'off');
      t = setInterval(function () { i = i % 16 + 1; show(i); }, 1100); show(i = 1);
    });
    show(7);
  });

  /* one of a list, its words under it */
  all('[data-w=pick]').forEach(function (w) {
    var b = all('.wires button', w);
    b.forEach(function (x) { x.addEventListener('click', function () {
      b.forEach(function (y) { y.setAttribute('aria-pressed', String(y === x)); });
      all('.told p', w).forEach(function (p) { p.hidden = p.dataset.i !== x.dataset.i; });
    }); });
  });

  /* Link: the three ways as tabs (arrows go between them), the beat stopped by its button or by "less motion" */
  all('[data-w=net]').forEach(function (w) {
    var tabs = all('[role=tab]', w), b = w.querySelector('.beat button'), on = true;
    w.classList.add('js');
    function show(i, focus) {
      tabs.forEach(function (t, k) { var me = k === i; t.setAttribute('aria-selected', String(me)); t.tabIndex = me ? 0 : -1; document.getElementById(t.getAttribute('aria-controls')).hidden = !me; if (me && focus) t.focus(); });
    }
    tabs.forEach(function (t, i) {
      t.addEventListener('click', function () { show(i); });
      t.addEventListener('keydown', function (e) { var d = e.key === 'ArrowRight' ? 1 : e.key === 'ArrowLeft' ? tabs.length - 1 : 0; if (d) { e.preventDefault(); show((i + d) % tabs.length, true); } });
    });
    function move(x) { on = x; w.classList.toggle('still', !x); all('svg', w).forEach(function (s) { x ? s.unpauseAnimations() : s.pauseAnimations(); }); b.textContent = x ? b.dataset.stop : b.dataset.go; }
    b.addEventListener('click', function () { move(!on); });
    show(0);
    if (matchMedia('(prefers-reduced-motion: reduce)').matches) move(false);
  });

  /* the control map's modes: another drawing, other words */
  all('.modes').forEach(function (w) {
    w.addEventListener('click', function (e) {
      var b = e.target.closest('button'); if (!b) return;
      all('button', w).forEach(function (x) { x.setAttribute('aria-pressed', String(x === b)); });
      all('.mv[data-m], .modesay [data-m]').forEach(function (x) { x.hidden = x.dataset.m !== b.dataset.m; });
    });
  });

  /* blocks described one at a time: [data-b] chooses; "show all" lists them; without this script all are there */
  all('[data-w=oneby]').forEach(function (w) {
    var parts = all('article', w), links = all('a[data-b]'), b = document.createElement('button'), p = document.createElement('p'), whole = false, at = null;
    b.type = 'button'; b.className = 'btn small'; p.className = 'acts showall'; p.append(b); w.after(p);
    parts.forEach(function (x) { x.tabIndex = -1; });
    function show(id, go) {
      at = document.getElementById(id) && parts.indexOf(document.getElementById(id)) >= 0 ? id : at || parts[0].id;
      parts.forEach(function (x) { x.hidden = !whole && x.id !== at; });
      links.forEach(function (a) { if (a.dataset.b === at) a.setAttribute('aria-current', 'true'); else a.removeAttribute('aria-current'); });
      b.textContent = whole ? w.dataset.one : w.dataset.all;
      if (go) {
        var el = document.getElementById(at), r = el.getBoundingClientRect();
        el.focus({ preventScroll: true });
        if (r.top < 90 || r.top > innerHeight * .72) el.scrollIntoView({ block: 'start' });
      }
    }
    links.forEach(function (a) { a.addEventListener('click', function (e) { e.preventDefault(); history.replaceState(null, '', '#' + a.dataset.b); show(a.dataset.b, true); }); });
    b.addEventListener('click', function () { whole = !whole; show(at); });
    function mine() { return parts.indexOf(document.getElementById(location.hash.slice(1))) >= 0; }      /* (not #main, the way past the header) */
    addEventListener('hashchange', function () { if (mine()) show(location.hash.slice(1), true); });
    show(location.hash.slice(1), mine());
  });

  /* the demos on the front page: one at a time, nothing fetched before the first press */
  (function () {
    var list = all('[data-audio]'), a = null, on = null;
    function stop() { if (on) on.setAttribute('aria-pressed', 'false'); on = null; if (a) a.pause(); }
    list.forEach(function (b) {
      b.addEventListener('click', function () {
        if (on === b) return stop();
        stop();
        if (!a) { a = new Audio(); a.preload = 'none'; a.addEventListener('ended', stop); a.addEventListener('error', stop); }
        a.src = b.dataset.audio;
        on = b; b.setAttribute('aria-pressed', 'true');
        a.play().catch(function (e) { if (e.name !== 'AbortError') stop(); });      /* (aborted: another one pressed meanwhile, its own now) */
      });
    });
  })();
})();
