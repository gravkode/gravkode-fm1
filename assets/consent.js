/* SPDX-License-Identifier: MPL-2.0 */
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
      if (loaded || location.hostname !== 'gravkode.github.io') return;   /* (1.13: the site alone; a copy counts nobody) */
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
        ".tk-consent{position:fixed;left:12px;right:12px;bottom:12px;z-index:1000;max-width:860px;margin:0 auto;display:flex;flex-wrap:wrap;gap:10px 20px;align-items:center;padding:14px 18px;background:#1b181d;color:#ddd3c1;border:2px solid #f3e4c6;border-radius:18px;box-shadow:0 18px 50px rgba(0,0,0,.6);font:400 16px/1.45 Barlow,\"Fira Sans\",system-ui,sans-serif;text-align:left}.tk-consent p{margin:0;flex:1 1 340px}.tk-consent div{display:flex;gap:10px;flex-wrap:wrap}.tk-consent button{font:600 16px/1.2 Barlow,\"Fira Sans\",system-ui,sans-serif;margin:0;min-height:44px;padding:8px 18px;border-radius:12px;border:1px solid #8d8389;background:#2b262f;color:#f8edd6;cursor:pointer;width:auto}.tk-consent button:hover{background:#3a343f}.tk-consent button:focus-visible{outline:3px solid #ffab2e;outline-offset:2px}@media (max-width:600px){.tk-consent{padding:10px 12px;gap:8px 12px;font-size:14.5px;line-height:1.35;left:8px;right:8px;bottom:8px}.tk-consent p{flex-basis:100%}.tk-consent button{font-size:15px;padding:6px 16px}}.tk-consent [lang]{display:none}html[lang=\"uk\"] .tk-consent [lang=\"uk\"],html[lang=\"en\"] .tk-consent [lang=\"en\"],html[lang=\"ru\"] .tk-consent [lang=\"ru\"],html[lang=\"es\"] .tk-consent [lang=\"es\"],html[lang=\"fr\"] .tk-consent [lang=\"fr\"],html[lang=\"de\"] .tk-consent [lang=\"de\"]{display:inline}";
      document.head.appendChild(st);
      }
      var b = shown = document.createElement('div');
      b.className = 'tk-consent';
      b.setAttribute('role', 'region');
      b.setAttribute('aria-label', 'Google Analytics');
      b.innerHTML =
      "<p><span lang=\"uk\">Дозволити сайту рахувати відвідування й встановлення через Google Analytics? Він використовує cookies; без твого дозволу Google нічого не отримає.</span><span lang=\"en\">May this site count visits and installs with Google Analytics? It uses cookies; Google gets nothing unless you allow it.</span><span lang=\"ru\">Разрешить сайту считать посещения и установки через Google Analytics? Он использует cookies; без твоего разрешения Google ничего не получит.</span><span lang=\"es\">¿Permites que este sitio cuente visitas e instalaciones con Google Analytics? Usa cookies; sin tu permiso, Google no recibe nada.</span><span lang=\"fr\">Ce site peut-il compter les visites et les installations avec Google Analytics ? Il utilise des cookies ; sans ton accord, Google ne reçoit rien.</span><span lang=\"de\">Darf diese Website Besuche und Installationen mit Google Analytics zählen? Dafür werden Cookies gesetzt; ohne deine Erlaubnis bekommt Google nichts.</span></p>" +
      "<div><button type=\"button\" data-a=\"yes\"><span lang=\"uk\">Дозволити</span><span lang=\"en\">Allow</span><span lang=\"ru\">Разрешить</span><span lang=\"es\">Permitir</span><span lang=\"fr\">Autoriser</span><span lang=\"de\">Erlauben</span></button><button type=\"button\" data-a=\"no\"><span lang=\"uk\">Ні, дякую</span><span lang=\"en\">No, thanks</span><span lang=\"ru\">Нет, спасибо</span><span lang=\"es\">No, gracias</span><span lang=\"fr\">Non, merci</span><span lang=\"de\">Nein, danke</span></button></div>";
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
(function () {                               /* the footer's Analytics: the bar again */
  var a = document.getElementById('tk-analytics');
  if (!a || !TK_GA.on()) return;
  document.getElementById('tk-analytics-li').hidden = false;
  a.addEventListener('click', function (e) { e.preventDefault(); TK_GA.ask(); });
})();
