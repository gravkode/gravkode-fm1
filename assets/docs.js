/* SPDX-License-Identifier: MPL-2.0 */
/* A chapter's list: open beside the text on a wide screen, folded on a phone */
(function () {
  'use strict';
  var d = document.querySelector('.book details'), wide = matchMedia('(min-width: 1000px)'), box = document.querySelector('.book nav');
  function fit() { d.open = wide.matches; }
  fit(); wide.addEventListener('change', fit);
  var now = box.querySelector('[aria-current]');
  if (now && wide.matches) box.scrollTop = Math.max(0, now.offsetTop - box.clientHeight / 3);
  /* the heading on the screen, marked in the list */
  var links = [].slice.call(box.querySelectorAll('ul a')), by = {};
  links.forEach(function (a) { by[a.getAttribute('href').slice(1)] = a; });
  if (!window.IntersectionObserver || !links.length) return;
  var seen = new IntersectionObserver(function (es) {
    es.forEach(function (e) { if (e.isIntersecting && by[e.target.id]) { links.forEach(function (a) { a.classList.remove('on'); }); by[e.target.id].classList.add('on'); } });
  }, { rootMargin: '-80px 0px -65% 0px' });
  [].forEach.call(document.querySelectorAll('.booktext h2[id]'), function (h) { seen.observe(h); });
})();
