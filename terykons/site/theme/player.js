/* SPDX-License-Identifier: MPL-2.0 */
/* The sound pages: one thing sounds at a time, nothing is fetched before a press. Without this script each piece has the browser's own player. */
(function () {
  var box = document.querySelector('[data-player]'), say = box ? JSON.parse(box.dataset.player) : {}, now = null;
  function all(q, e) { return [].slice.call((e || document).querySelectorAll(q)); }
  function el(tag, cls, text) { var x = document.createElement(tag); if (cls) x.className = cls; if (text) x.textContent = text; return x; }
  function clock(s) { s = Math.max(0, Math.floor(s)); return Math.floor(s / 60) + ':' + ('0' + s % 60).slice(-2); }
  function take(p) { if (now && now !== p) now.stop(); now = p; }

  /* a piece: a button, its wave to seek in */
  all('.deck[data-src]').forEach(function (d) {
    var a = d.querySelector('audio'), w = d.querySelector('.wave'), r = w.querySelector('input'), secs = +d.dataset.secs, held = false;
    var b = el('button', 'pl'), t = el('span', 'time', clock(0) + ' / ' + clock(secs)), err = el('p', 'err');
    a.controls = false; a.hidden = true; w.hidden = false;
    b.type = 'button'; b.append(el('i')); b.setAttribute('aria-label', say.play + ': ' + d.dataset.title); err.setAttribute('role', 'status');
    d.prepend(b); d.append(t, err); d.classList.add('on');
    function long() { return a.duration && isFinite(a.duration) ? a.duration : secs; }
    function draw(at) {
      w.style.setProperty('--p', (100 * at / long()).toFixed(2) + '%');
      if (!held) r.value = Math.round(1000 * at / long());
      r.setAttribute('aria-valuetext', clock(at) + ' / ' + clock(long()));
      t.textContent = clock(at) + ' / ' + clock(long());
    }
    var me = { stop: function () { a.pause(); } };
    function look(on) { b.setAttribute('aria-label', (on ? say.stop : say.play) + ': ' + d.dataset.title); b.classList.toggle('going', on); d.classList.toggle('going', on); }
    function start() { take(me); err.textContent = ''; look(true); a.play().catch(function (e) { look(false); if (e.name !== 'AbortError') err.textContent = say.fail; }); }
    b.addEventListener('click', function () { if (a.paused) start(); else a.pause(); });
    a.addEventListener('pause', function () { look(false); });
    a.addEventListener('ended', function () { a.currentTime = 0; draw(0); });
    a.addEventListener('timeupdate', function () { if (!held) draw(a.currentTime); });
    var want = null;                                             /* (asked for before the sound has come: there once it has) */
    a.addEventListener('loadedmetadata', function () { if (want !== null) a.currentTime = want; want = null; });
    function move(to) { if (a.readyState) a.currentTime = to; else want = to; draw(to); }
    function seek() {
      var to = r.value / 1000 * long();
      held = false;
      move(to);
      if (a.paused) start();
    }
    r.addEventListener('input', function () { held = true; draw(r.value / 1000 * long()); });
    r.addEventListener('change', seek);
    r.addEventListener('keydown', function (e) {                /* (five seconds a press, not a thousandth) */
      var k = { ArrowLeft: -5, ArrowDown: -5, ArrowRight: 5, ArrowUp: 5, PageUp: 20, PageDown: -20 }[e.key];
      if (k) { e.preventDefault(); r.value = +r.value + 1000 * k / long(); move(r.value / 1000 * long()); }
    });
  });

  /* a comparison: its sides run together, one of them heard, so that a change comes in the middle of a bar */
  all('.sides').forEach(function (u) {
    var li = all('li', u), at = -1, going = false;
    var A = li.map(function (x) { var a = x.querySelector('audio'); a.controls = false; a.hidden = true; a.loop = true; return a; });
    var same = li.every(function (x) { return x.dataset.secs === li[0].dataset.secs; });
    var B = li.map(function (x, i) {
      var b = el('button'), s = x.querySelector('.sn');
      b.type = 'button'; b.append(el('i'), s); b.setAttribute('aria-pressed', 'false'); x.append(b);
      b.addEventListener('click', function () { if (going && at === i) me.stop(); else hear(i); });
      return b;
    });
    var err = el('p', 'err'); err.setAttribute('role', 'status'); u.after(err); u.classList.add('on');
    var me = { stop: function () { going = false; A.forEach(function (a) { a.pause(); }); look(); } };
    function look() { B.forEach(function (b, i) { b.setAttribute('aria-pressed', String(going && i === at)); }); }
    function hear(i) {
      var t = going && same ? A[at].currentTime : 0;
      take(me); at = i; err.textContent = '';
      A.forEach(function (a, k) {
        a.muted = k !== i;
        if (!same && k !== i) { a.pause(); return; }
        if (!going || !same) { if (a.readyState) a.currentTime = 0; a.play().catch(function (e) { if (k === at && e.name !== 'AbortError') { me.stop(); err.textContent = say.fail; } }); }
        else if (k === i && Math.abs(a.currentTime - t) > .06) a.currentTime = t;
      });
      going = true; look();
    }
  });

  /* the sounds of one bank */
  all('.bankpick').forEach(function (p) {
    p.hidden = false;
    p.addEventListener('click', function (e) {
      var b = e.target.closest('button'); if (!b) return;
      all('button', p).forEach(function (x) { x.setAttribute('aria-pressed', String(x === b)); });
      all('.sounds li').forEach(function (x) { x.hidden = !!b.dataset.bank && !x.classList.contains(b.dataset.bank); });
      all('.sounds').forEach(function (x) { var none = !x.querySelector('li:not([hidden])'); x.hidden = none; x.previousElementSibling.hidden = none; });
    });
  });
})();
