/* SPDX-License-Identifier: MPL-2.0 */
/* The documentation's search: the index of this language is fetched when the field is used, and nothing leaves the page.
   docs/?q=sidechain opens with its results. */
(function () {
  'use strict';
  var form = document.querySelector('.find.big'), q = document.getElementById('q'), hits = document.getElementById('hits'), said = document.getElementById('said'), index = null, wait = null, t = null;
  function plain(s) { return s.toLowerCase().replace(/ё/g, 'е').replace(/[ʼ’'`]/g, '').normalize('NFD').replace(/[\u0300-\u0305\u0307\u0309-\u036f]/g, '').normalize('NFC'); }
  function words(s) { return plain(s).split(/[^\p{L}\p{N}+]+/u).filter(Boolean); }
  /* endings change (фільтр, фільтра, фільтром): a long word is looked for by its beginning */
  function stem(w) { return /^[a-z0-9+]+$/.test(w) ? (w.length > 5 ? w.replace(/(es|s|ing|ed)$/, '') : w) : w.length > 7 ? w.slice(0, -2) : w.length > 4 ? w.slice(0, -1) : w; }
  function load() {
    wait = wait || fetch(form.dataset.index).then(function (r) { if (!r.ok) throw 0; return r.json(); }).then(function (rows) {
      index = rows.map(function (r) { return { r: r, a: ' ' + words(r[1]).join(' '), b: ' ' + words(r[2]).join(' '), c: ' ' + words(r[3]).join(' ') }; });
    }).catch(function () { wait = null; });
    return wait;
  }
  function find(text) {
    var ws = words(text), st = ws.map(stem);
    if (!ws.length) return [];
    var out = [];
    index.forEach(function (x) {
      var s = 0;
      for (var i = 0; i < ws.length; i++) {
        var w = ' ' + st[i], full = ' ' + ws[i], p = 0;
        if (x.a.indexOf(w) >= 0) p += (x.a + ' ').indexOf(full + ' ') >= 0 ? 14 : 9;
        if (x.b.indexOf(w) >= 0) p += 3;
        if (x.c.indexOf(w) >= 0) p += (x.c + ' ').indexOf(full + ' ') >= 0 ? 2.5 : 1.5;
        if (!p) return;
        s += p;
      }
      if (ws.length > 1 && x.a.indexOf(' ' + ws.join(' ')) >= 0) s += 10;
      out.push([s - x.a.length / 200, x.r]);
    });
    return out.sort(function (a, b) { return b[0] - a[0]; }).slice(0, 24).map(function (x) { return x[1]; });
  }
  function marked(el, text, st) {
    var at = 0;
    text.replace(/[\p{L}\p{N}+’'ʼ]+/gu, function (w, i) {
      if (st.some(function (s) { return plain(w).indexOf(s) === 0; })) { el.append(text.slice(at, i)); var m = document.createElement('mark'); m.textContent = w; el.append(m); at = i + w.length; }
      return w;
    });
    el.append(text.slice(at));
  }
  function near(text, st) {
    var from = -1;
    text.replace(/[\p{L}\p{N}+’'ʼ]+/gu, function (w, i) { if (from < 0 && st.some(function (s) { return plain(w).indexOf(s) === 0; })) from = i; return w; });
    var a = Math.max(0, from - 60); if (a) a = text.indexOf(' ', a) + 1;
    var b = text.length > a + 200 ? text.lastIndexOf(' ', a + 200) : text.length;
    return (a ? '… ' : '') + text.slice(a, b) + (b < text.length ? ' …' : '');
  }
  function show() {
    var text = q.value.trim();
    try { history.replaceState(null, '', text ? '?q=' + encodeURIComponent(text) : location.pathname); } catch (e) { /* file: */ }
    hits.textContent = ''; said.textContent = '';
    if (!text) return;
    load().then(function () {
      if (q.value.trim() !== text) return;
      if (!index) { said.textContent = form.dataset.fail; return; }
      var found = find(text), st = words(text).map(stem);
      said.textContent = found.length ? form.dataset.said.replace('{n}', found.length) : form.dataset.none;
      found.forEach(function (r) {
        var li = document.createElement('li'), a = document.createElement('a'), b = document.createElement('b'), p = document.createElement('p');
        a.href = form.dataset.top + r[0]; marked(b, r[1], st); a.append(b);
        if (r[2] || r[4]) { var s = document.createElement('small'); s.textContent = r[2] + (r[4] ? ' · ' + r[4] : ''); a.append(s); }
        marked(p, near(r[3], st), st); li.append(a, p); hits.append(li);
      });
    });
  }
  q.addEventListener('focus', load);
  q.addEventListener('input', function () { clearTimeout(t); t = setTimeout(show, 160); });
  form.addEventListener('submit', function (e) { e.preventDefault(); clearTimeout(t); show(); });
  var m = /[?&]q=([^&]*)/.exec(location.search);
  if (m) { m = m[1].replace(/\+/g, ' '); try { m = decodeURIComponent(m); } catch (e) { /* (a lone %: as it is) */ } q.value = m; show(); }
})();
