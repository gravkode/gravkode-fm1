/* SPDX-License-Identifier: MPL-2.0 */
/* The language of a tool page (installer, Wi-Fi, emulator, companion): ?lang= in the address, else the one chosen before
   (terykons-lang), else the browser's, else Ukrainian. In the head, before anything is painted. TKL.lang is it; a change
   (the switch in the header) is an event, tk-lang, and never a reload: an install may be running.
   TKL.tr(rules) puts a page whose own words are English into the language as they appear: { English: words }, {1} .. what
   stands in between, {1!} the same put into words too. W: made by gen/tools.py */
var TKL = (function (W) {
  'use strict';
  var kept = null, roots = [], rules = null, back = new WeakMap();
  try { kept = localStorage.getItem('terykons-lang'); } catch (e) {}
  function ok(l) { return l && W.langs.indexOf(l) >= 0 ? l : null; }
  function browser() {
    var n = navigator.languages || [navigator.language || ''];
    for (var i = 0; i < n.length; i++) { var l = ok(String(n[i]).toLowerCase().split('-')[0]); if (l) return l; }
    return null;
  }
  var ask = /[?&]lang=([\w-]+)/.exec(location.search);
  var T = { lang: ok(ask && ask[1]) || ok(kept) || browser() || W.default, words: W };
  function title() { if (W.title) document.title = W.title[T.lang]; document.documentElement.lang = T.lang; }

  /* the header and the footer: the words of data-s, the addresses of data-h */
  function fill(root) {
    var w = W.words[T.lang], up = W.up, pre = W.prefix;
    [].forEach.call(root.querySelectorAll('[data-s]'), function (e) { e.textContent = w[e.getAttribute('data-s')]; });
    [].forEach.call(root.querySelectorAll('[data-s-aria-label]'), function (e) { e.setAttribute('aria-label', w[e.getAttribute('data-s-aria-label')]); });
    [].forEach.call(root.querySelectorAll('[data-h]'), function (e) {
      var h = e.getAttribute('data-h');
      if (h === '?') e.href = e.getAttribute('href').split('?')[0] + '?lang=' + T.lang;
      else if (h === 'manual') e.href = up + (T.lang === 'uk' ? 'manual/uk/' : 'manual/');
      else { var p = h.split('#')[0], l = (W.have[p] || []).indexOf(T.lang) >= 0 ? T.lang : W.fallback; e.href = up + pre[l] + h; }
    });
    [].forEach.call(root.querySelectorAll('[data-lang]'), function (e) { e.getAttribute('data-lang') === T.lang ? e.setAttribute('aria-current', 'true') : e.removeAttribute('aria-current'); });
    var now = root.querySelector('.langbtn .now');
    if (now) now.textContent = W.short[T.lang];
  }
  T.head = function (host) {
    var r = host.shadowRoot;
    if (!r) {                                    /* (a browser without declarative shadow trees) */
      var t = host.querySelector('template');
      r = host.attachShadow({ mode: 'open' });
      r.append(t.content);
    }
    roots.push(r);
    fill(r);
    [].forEach.call(r.querySelectorAll('button[data-lang]'), function (b) { b.addEventListener('click', function () { T.set(b.getAttribute('data-lang')); }); });
    if (r.querySelector('.tk-bar')) tk(r, host);
    var a = r.getElementById('tk-analytics');
    if (a && typeof W.analytics !== 'undefined' && W.analytics) {
      r.getElementById('tk-analytics-li').hidden = false;
      a.addEventListener('click', function (e) { e.preventDefault(); dispatchEvent(new CustomEvent('tk-ask')); });
    }
  };
  T.set = function (l) {
    if (!ok(l)) return;
    T.lang = l;
    try { localStorage.setItem('terykons-lang', l); } catch (e) {}
    try { var u = new URL(location.href); u.searchParams.set('lang', l); history.replaceState(history.state, '', u); } catch (e) {}
    title();
    roots.forEach(fill);
    if (rules) all();
    dispatchEvent(new CustomEvent('tk-lang', { detail: l }));
  };

  /* ---- a page's English into the language */
  function esc(s) { return s.replace(/[.*+?^${}()|[\]\\]/g, '\\$&'); }
  function plural(forms, n) {                    /* [one, few, many]: by the number */
    var k = new Intl.PluralRules(T.lang).select(+n), i = forms.length === 2 ? (k === 'one' ? 0 : 1) : k === 'one' ? 0 : k === 'few' ? 1 : 2;
    return forms[i];
  }
  T.say = function (s) {
    var d = rules && rules[T.lang];
    if (!d) return s;
    var core = s.trim().replace(/\s+/g, ' ');
    if (!core) return s;
    var out = d.exact[core];
    if (out === undefined) {
      for (var i = 0; i < d.like.length && out === undefined; i++) {
        var m = d.like[i][0].exec(core);
        if (!m) continue;
        out = d.like[i][1];
        if (Array.isArray(out)) out = plural(out.slice(1), m[out[0]]);
        out = out.replace(/\{(\d)(!?)\}/g, function (_, n, deep) { return deep ? T.say(m[n]) : m[n]; });
      }
    }
    return out === undefined ? s : /^\s*/.exec(s)[0] + out + /\s*$/.exec(s)[0];
  };
  var ATTR = ['aria-label', 'aria-description', 'aria-valuetext', 'title', 'placeholder'];
  function skip(n) { var e = n.nodeType === 1 ? n : n.parentElement; return !e || e.closest('script,style,textarea,pre,[data-tk],' + rules.skip); }
  function text(n) {
    if (!n.data.trim()) return;
    var b = back.get(n), src = b && b.now === n.data ? b.src : n.data, now = T.say(src);
    back.set(n, { src: src, now: now });
    if (n.data !== now) n.data = now;
  }
  function attrs(e) {
    var b = back.get(e) || {};
    ATTR.forEach(function (a) {
      var v = e.getAttribute(a);
      if (!v) return;
      var src = b[a] && b[a].now === v ? b[a].src : v, now = T.say(src);
      b[a] = { src: src, now: now };
      if (v !== now) e.setAttribute(a, now);
    });
    back.set(e, b);
  }
  function walk(n) {
    if (skip(n)) return;
    if (n.nodeType === 3) return text(n);
    if (n.nodeType !== 1) return;
    attrs(n);
    for (var c = n.firstChild; c; c = c.nextSibling) walk(c);
  }
  function all() { walk(document.body); }
  T.tr = function (table, not) {
    rules = { skip: not || '[data-tk]' };
    Object.keys(table).forEach(function (l) {
      var d = rules[l] = { exact: Object.create(null), like: [] };
      Object.keys(table[l]).forEach(function (k) {
        if (!/\{\d\}/.test(k)) { d.exact[k] = table[l][k]; return; }
        d.like.push([new RegExp('^' + k.split(/(\{\d\})/).map(function (p) { return /^\{\d\}$/.test(p) ? '([\\s\\S]+?)' : esc(p); }).join('') + '$'), table[l][k]]);
      });
    });
    var ask = window.confirm;
    window.confirm = function (m) { return ask.call(window, T.say(String(m))); };
    all();
    new MutationObserver(function (l) {
      l.forEach(function (m) {
        if (m.type === 'childList') [].forEach.call(m.addedNodes, walk);
        else if (m.type === 'characterData') { if (!skip(m.target)) text(m.target); }
        else if (!skip(m.target)) attrs(m.target);
      });
    }).observe(document.body, { subtree: true, childList: true, characterData: true, attributes: true, attributeFilter: ATTR });
  };
  title();
  if (window.top !== window) document.documentElement.classList.add('tk-framed');   /* (a lesson's emulator: no header in it) */
  return T;
})(/*WORDS*/null);
