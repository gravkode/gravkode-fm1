/* SPDX-License-Identifier: MPL-2.0 */
/* Terykons' steps around an install (fm1.toml install_app: fm1-base's web/installer.html takes this expression as its
   APP): nothing before; after, once the new firmware runs, the install counted twice over: by our own count, and
   (firmware_install, its version) in Google Analytics, there only with the visitor's yes (the block below; the same bar
   as the front page's) */
(function () {
  /* analytics: (one block, the same in site/index.html and web/install_app.js: tests/site_analytics_test.py checks)
     Google Analytics, only once the visitor says yes: until then a bar at the bottom in the page's language (English or
     Ukrainian), the choice kept in this browser; no, or taken back, and nothing is loaded or sent. GA_ID empty: no bar,
     nothing at all */
  var TK_GA = (function () {
    var GA_ID = 'G-CTNNFBX543', KEEP = 'terykons-analytics', loaded = false, shown = null;
    function choice() { try { return localStorage.getItem(KEEP); } catch (e) { return null; } }
    function keep(v) { try { localStorage.setItem(KEEP, v); } catch (e) {} }
    function load() {
      window['ga-disable-' + GA_ID] = false;
      if (loaded) return;
      loaded = true;
      window.dataLayer = window.dataLayer || [];
      window.gtag = function () { window.dataLayer.push(arguments); };
      window.gtag('js', new Date());
      window.gtag('config', GA_ID);
      var s = document.createElement('script');
      s.async = true;
      s.src = 'https://www.googletagmanager.com/gtag/js?id=' + encodeURIComponent(GA_ID);
      document.head.appendChild(s);
    }
    function forget() {                        /* a yes taken back: GA off on this page, its cookies gone */
      window['ga-disable-' + GA_ID] = true;
      document.cookie.split(';').forEach(function (c) {
        var n = c.split('=')[0].trim();
        if (/^_ga/.test(n))
          ['', '; domain=' + location.hostname, '; domain=.' + location.hostname].forEach(function (d) {
            document.cookie = n + '=; Max-Age=0; path=/' + d;
          });
      });
    }
    function bar() {
      if (shown) return;
      if (!document.getElementById('tk-consent-css')) {
        var st = document.createElement('style');
        st.id = 'tk-consent-css';
        st.textContent =
          '.tk-consent{position:fixed;left:12px;right:12px;bottom:12px;z-index:1000;max-width:760px;margin:0 auto;' +
          'display:flex;flex-wrap:wrap;gap:12px 18px;align-items:center;padding:14px 18px;background:#0d1016;color:#eef1f5;' +
          'border:1px solid #262c37;border-radius:14px;box-shadow:0 12px 40px rgba(0,0,0,.55);font-family:inherit;' +
          'font-size:15px;line-height:1.5;text-align:left}' +
          '.tk-consent p{margin:0;flex:1 1 300px}.tk-consent div{display:flex;gap:10px;flex-wrap:wrap}' +
          '.tk-consent button{font:inherit;font-weight:600;margin:0;padding:8px 18px;border-radius:10px;' +
          'border:1px solid #3a4250;background:#1b2029;color:#eef1f5;cursor:pointer;width:auto}' +
          '.tk-consent button:hover{background:#262c37}.tk-consent button:focus-visible{outline:2px solid #e8b04a;' +
          'outline-offset:2px}html:not([lang="uk"]) .tk-consent [lang="uk"],html[lang="uk"] .tk-consent [lang="en"]' +
          '{display:none}';
        document.head.appendChild(st);
      }
      var b = shown = document.createElement('div');
      b.className = 'tk-consent';
      b.setAttribute('role', 'region');
      b.setAttribute('aria-label', 'Google Analytics');
      b.innerHTML =
        '<p><span lang="en">May this site count visits and installs with Google Analytics? It uses cookies; nothing is ' +
        'sent unless you allow it.</span><span lang="uk">Дозволити сайту рахувати відвідування й встановлення через ' +
        'Google Analytics? Він використовує cookies; без вашого дозволу нічого не надсилається.</span></p>' +
        '<div><button type="button" data-a="yes"><span lang="en">Allow</span><span lang="uk">Дозволити</span></button>' +
        '<button type="button" data-a="no"><span lang="en">No, thanks</span><span lang="uk">Ні, дякую</span></button></div>';
      Array.prototype.forEach.call(b.querySelectorAll('button'), function (x) {
        x.addEventListener('click', function () {
          var yes = x.getAttribute('data-a') === 'yes';
          keep(yes ? 'yes' : 'no');
          b.parentNode.removeChild(b);
          document.body.style.paddingBottom = pad;
          shown = null;
          if (yes) load();
          else forget();
        });
      });
      document.body.appendChild(b);
      var pad = document.body.style.paddingBottom;   /* (room under the page while it shows: nothing hidden under it) */
      document.body.style.paddingBottom = b.offsetHeight + 24 + 'px';
    }
    function start() {
      var c = choice();
      if (!GA_ID) return;
      if (c === 'yes') load();
      else if (c !== 'no') bar();
    }
    if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', start);
    else start();
    return {
      on: function () { return !!GA_ID; },
      ask: function () { if (GA_ID) bar(); },  /* the footer's link: the bar again, to change one's mind */
      event: function (name, params) {         /* (only with a yes, GA loaded) */
        if (loaded && choice() === 'yes') window.gtag('event', name, params || {});
      }
    };
  })();
  /* :analytics */
  /* count: our own, without Google Analytics: {"v": "1.9.1"} to a script of the author's that writes to their
     Telegram. No cookie goes with it, no address of the page, nothing about the visitor. The page says so beside
     its box #count; the box cleared (kept in this browser), or a page without the box, and nothing is sent. Whoever has said
     no to the analytics finds it cleared. COUNT empty: off, and the box does not show */
  var COUNT = 'https://script.google.com/macros/s/AKfycbyHg2Pz1JU84SAhVGVdsNY0NZl0D_ym_C_cU3Xg_ozWJMolxc0E3qLzCFa7MuDrLuu_lQ/exec',
      TELL = 'terykons-count';
  function kept(k) { try { return localStorage.getItem(k); } catch (e) { return null; } }
  function tell() {
    var box = document.getElementById('count'), row = document.getElementById('tell');
    if (!COUNT || !box || !row) return;
    box.checked = (kept(TELL) || kept('terykons-analytics')) !== 'no';
    box.addEventListener('change', function () { try { localStorage.setItem(TELL, box.checked ? 'yes' : 'no'); } catch (e) {} });
    row.hidden = false;
  }
  function count(version) {
    var box = document.getElementById('count');
    if (!COUNT || !box || !box.checked) return;
    fetch(COUNT, { method: 'POST', mode: 'no-cors', credentials: 'omit', referrerPolicy: 'no-referrer', keepalive: true,
                   headers: { 'Content-Type': 'text/plain' }, body: JSON.stringify({ v: version }) }).catch(function () {});
  }
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', tell);
  else tell();
  return {
    after: async function () {
      var v = typeof meta === 'object' && meta ? meta.version : '';
      count(v);
      TK_GA.event('firmware_install', { firmware_version: v });
    }
  };
})()
