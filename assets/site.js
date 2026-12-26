/* SPDX-License-Identifier: MPL-2.0 */
/* Every page's: the menu, the language chosen kept, one player at a time. tk(root) does the header's part, for the document
   and for the tool pages, whose header is in a shadow tree of its own */
function tk(root, host) {
  'use strict';
  var bar = root.querySelector('.tk-bar'), burger = bar.querySelector('.burger'), langbtn = bar.querySelector('.langbtn');
  var groups = [].slice.call(bar.querySelectorAll('.grp > button')), all = groups.concat(langbtn);
  function open(b, on) { b.setAttribute('aria-expanded', String(on)); b.parentNode.classList.toggle('open', on); }
  function closeAll(but) { all.forEach(function (b) { if (b !== but) open(b, false); }); }
  function sheet(on) {
    burger.setAttribute('aria-expanded', String(on)); bar.classList.toggle('sheet', on);
    document.documentElement.classList.toggle('tk-still', on);
  }
  all.forEach(function (b) { b.addEventListener('click', function () { var on = b.getAttribute('aria-expanded') !== 'true'; closeAll(b); open(b, on); if (b === langbtn && on) sheet(false); }); });
  burger.addEventListener('click', function () { var on = burger.getAttribute('aria-expanded') !== 'true'; closeAll(); sheet(on); });
  (host || document).addEventListener('keydown', function (e) {
    if (e.key !== 'Escape') return;
    var b = all.filter(function (x) { return x.getAttribute('aria-expanded') === 'true'; })[0];
    if (b) { closeAll(); b.focus(); } else if (bar.classList.contains('sheet')) { sheet(false); burger.focus(); }
  });
  document.addEventListener('click', function (e) { if (e.composedPath().indexOf(bar) < 0) { closeAll(); sheet(false); } });
  bar.addEventListener('focusout', function (e) { if (e.relatedTarget && !bar.contains(e.relatedTarget)) closeAll(); });
  /* a language chosen: kept, and this place on the page kept with it */
  [].forEach.call(root.querySelectorAll('a[data-lang]'), function (a) {
    a.addEventListener('click', function () {
      try { localStorage.setItem('terykons-lang', a.getAttribute('data-lang')); } catch (e) {}
      if (!a.hasAttribute('data-none') && location.hash) a.href = a.href.split('#')[0] + location.hash;
    });
  });
}
if (!window.TKL) {
  tk(document);
  [].forEach.call(document.querySelectorAll('#tk-also a'), function (a) { a.addEventListener('click', function () { try { localStorage.setItem('terykons-lang', a.getAttribute('data-lang')); } catch (e) {} }); });
}
