/* SPDX-License-Identifier: MPL-2.0 */
/* The page "a bug or an idea" (feedback/): what is written there goes to the script that also counts the installs
   (web/install_app.js, COUNT), and from there to the author's Telegram. Its answer is "ok" or "busy"; anything else is
   not sent, and the page says so and keeps the text. Only what the visitor sees goes: the words, the version, the
   contact, and the installer's log or the FM-1's record of a crash, when the install page has sent them here with it
   (sessionStorage, #log). Only from the site itself: a trial build sends nothing. */
(function () {
  'use strict';
  var $ = function (i) { return document.getElementById(i); }, form = $('fb'), W = JSON.parse($('fb-say').textContent);
  var text = $('fb-text'), back = $('fb-back'), bad = $('fb-bad'), go = $('fb-go'), KEEP = 'terykons-report', LOG = 2200, log = '';

  function kind() { return form.elements.kind.value; }
  function show() {
    var k = kind();
    $('fb-ask').textContent = W[k].ask;
    $('fb-hint').textContent = W[k].hint;
    $('fb-ver').hidden = k !== 'bug' || !!log;               /* (the log says the version itself) */
    $('fb-log').hidden = !log;
  }
  /* too long: its beginning (which FM-1, which page) and its end, where it stopped */
  function cut(s) { return s.length <= LOG ? s : s.slice(0, 500) + '\n…\n' + s.slice(503 - LOG); }
  function drop() { log = ''; try { sessionStorage.removeItem(KEEP); } catch (e) {} show(); }
  function take() {
    if (location.hash !== '#log') return;
    try {
      var r = JSON.parse(sessionStorage.getItem(KEEP));
      if (!r || !r.t) return;
      log = cut(String(r.t).trim());
      $('fb-logh').textContent = W.log[r.w === 'crash' ? 'crash' : 'install'];
      $('fb-logt').textContent = log;
    } catch (e) {}
  }

  /* where to answer: an address, or a name on Instagram (@name, or the link to it); '' for none, null for neither */
  function contact(s) {
    s = s.trim();
    if (!s || /^[^\s@]+@[^\s@]+\.[^\s@]{2,}$/.test(s)) return s;
    var m = /^(?:(?:https?:\/\/)?(?:www\.)?instagram\.com\/|@)?([\w.]{1,30})\/?(?:\?\S*)?$/i.exec(s);
    return m ? m[1] : null;
  }
  function wrong(what, field) {
    bad.textContent = what ? W.bad[what] : '';
    if (what === 'fail') { var a = document.createElement('a'); a.href = 'https://www.instagram.com/gravcode_'; a.textContent = 'Instagram'; bad.append(' ', a); }
    [text, back].forEach(function (f) { f === field ? f.setAttribute('aria-invalid', 'true') : f.removeAttribute('aria-invalid'); });
    if (field) field.focus();
  }

  function post(body) {
    if (location.hostname !== form.getAttribute('data-site')) return Promise.resolve('');
    var stop = new AbortController(), t = setTimeout(function () { stop.abort(); }, 40000);
    return fetch(form.getAttribute('data-to'), { method: 'POST', credentials: 'omit', referrerPolicy: 'no-referrer', signal: stop.signal, headers: { 'Content-Type': 'text/plain' }, body: JSON.stringify(body) })
      .then(function (r) { return r.text(); }).catch(function () { return ''; }).finally(function () { clearTimeout(t); });
  }
  form.addEventListener('submit', function (e) {
    e.preventDefault();
    if (go.disabled) return;
    var t = text.value.trim(), c = contact(back.value);
    if (t.length < 3 && !log) return wrong('empty', text);
    if (c === null) return wrong('back', back);
    wrong('');
    go.disabled = true;
    go.textContent = W.sending;
    post({ k: kind(), t: t, c: c, v: $('fb-ver').hidden ? '' : $('fb-v').value, l: log }).then(function (a) {
      go.disabled = false;
      go.textContent = W.send;
      if (a !== 'ok') return wrong(a === 'busy' ? 'busy' : 'fail');
      text.value = '';
      drop();
      form.hidden = true;
      $('fb-done').hidden = false;
      $('fb-done').focus();
    });
  });
  form.addEventListener('change', function (e) { if (e.target.name === 'kind') show(); });
  $('fb-drop').addEventListener('click', function () { drop(); text.focus(); });
  $('fb-more').addEventListener('click', function () { $('fb-done').hidden = true; form.hidden = false; text.focus(); });
  take();
  show();
})();
