/* A page in another language than the reader's: said on top, in theirs, with the way there. Never a redirect. The language is
   the one chosen before (terykons-lang), else the browser's first that the site has; "stay here" is kept. Runs before the page
   is painted, so nothing jumps. A: { code: [address, text, open, stay] }, H: this page's language */
(function (A, H) {
  function get(k) { try { return localStorage.getItem(k); } catch (e) { return null; } }
  var l = get('terykons-lang'), n = navigator.languages || [navigator.language || ''], i;
  if (!l) for (i = 0; i < n.length && !l; i++) { var c = String(n[i]).toLowerCase().split('-')[0]; if (c === H || A[c]) l = c; }
  if (!l || l === H || !A[l] || get('terykons-lang-stay') === H + l) return;
  var b = document.getElementById('tk-also'), a = A[l], p = document.createElement('p'), go = document.createElement('a'), no = document.createElement('button');
  b.lang = l; p.textContent = a[1];
  go.href = a[0] + location.hash; go.textContent = a[2]; go.setAttribute('data-lang', l);
  no.type = 'button'; no.textContent = a[3];
  no.onclick = function () { b.hidden = true; try { localStorage.setItem('terykons-lang-stay', H + l); } catch (e) {} };
  b.append(p, go, no); b.hidden = false;
})
