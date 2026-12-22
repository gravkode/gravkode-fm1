/* SPDX-License-Identifier: MPL-2.0 */
/* The engines' page: the filter, and an engine's drawing fetched when its card is opened */
(function () {
  'use strict';
  var all = function (s, r) { return [].slice.call((r || document).querySelectorAll(s)); };
  var bar = document.querySelector('.filter'), cards = all('.eng'), said = document.querySelector('[data-count]');
  function show(f) {
    var n = 0;
    cards.forEach(function (c) { var on = f === 'all' || c.dataset.t.split(' ').indexOf(f) >= 0; c.hidden = !on; n += on; });
    all('button', bar).forEach(function (b) { b.setAttribute('aria-pressed', String(b.dataset.f === f)); });
    return n;
  }
  bar.hidden = false;
  bar.addEventListener('click', function (e) { var b = e.target.closest('button'); if (b) said.textContent = said.dataset.count + ' ' + show(b.dataset.f); });
  cards.forEach(function (c) {
    c.querySelector('details').addEventListener('toggle', function () {
      var d = c.querySelector('.lazy');
      c.classList.toggle('open', this.open);
      if (!this.open || !d) return;
      d.classList.remove('lazy');
      fetch(d.dataset.src).then(function (r) { if (!r.ok) throw 0; return r.text(); }).then(function (t) { d.innerHTML = t; d.tabIndex = 0; }).catch(function () { d.remove(); });
    });
  });
  /* engines/#va-vcf opens the card */
  function at() { var c = location.hash && document.getElementById(location.hash.slice(1)); if (c && c.classList.contains('eng')) { show('all'); c.querySelector('details').open = true; c.scrollIntoView(); } }
  addEventListener('hashchange', at); at();
})();
