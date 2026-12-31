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
})({"langs": ["uk", "en", "ru", "es", "fr", "de"], "default": "uk", "fallback": "en", "up": "../", "prefix": {"uk": "", "en": "en/", "ru": "ru/", "es": "es/", "fr": "fr/", "de": "de/"}, "short": {"uk": "UA", "en": "EN", "ru": "", "es": "ES", "fr": "FR", "de": "DE"}, "have": {"": ["uk", "en", "ru", "es", "fr", "de"], "features/": ["uk", "en", "ru", "es", "fr", "de"], "engines/": ["uk", "en", "ru", "es", "fr", "de"], "live/": ["uk", "en", "ru", "es", "fr", "de"], "song/": ["uk", "en", "ru", "es", "fr", "de"], "link/": ["uk", "en", "ru", "es", "fr", "de"], "usb/": ["uk", "en", "ru", "es", "fr", "de"], "music/": ["uk", "en", "ru", "es", "fr", "de"], "visuals/": ["uk", "en", "ru", "es", "fr", "de"], "packs/": ["uk", "en", "ru", "es", "fr", "de"], "story/": ["uk", "en", "ru", "es", "fr", "de"], "docs/": ["uk", "en", "ru", "es", "fr", "de"], "docs/midi/": ["uk", "en", "ru", "es", "fr", "de"], "docs/faq/": ["uk", "en", "ru", "es", "fr", "de"], "docs/troubleshooting/": ["uk", "en", "ru", "es", "fr", "de"], "feedback/": ["uk", "en", "ru", "es", "fr", "de"], "guide/": ["uk", "en", "ru", "es", "fr", "de"], "guide/panel/": ["uk", "en", "ru", "es", "fr", "de"], "guide/signal/": ["uk", "en", "ru", "es", "fr", "de"], "guide/sequencer/": ["uk", "en", "ru", "es", "fr", "de"], "academy/": ["uk", "en", "ru", "es", "fr", "de"], "changelog/": ["uk", "en", "ru", "es", "fr", "de"]}, "title": {"uk": "Копія патернів і звуків FM-1 · Companion · Terykons", "en": "Back up FM-1 patterns and sounds · Companion · Terykons", "ru": "Копия паттернов и звуков FM-1 · Companion · Terykons", "es": "Copia de patrones y sonidos del FM-1 · Companion · Terykons", "fr": "Sauvegarder patterns et sons du FM-1 · Companion · Terykons", "de": "Backup für FM-1-Patterns und -Sounds · Companion · Terykons"}, "analytics": false, "words": {"uk": {"foot.analytics": "Аналітика", "foot.by": "Автор:", "foot.feedback": "Баг чи ідея", "foot.licence": "Ліцензії й автори", "foot.line": "Відкрита прошивка для M-VAVE FM-1", "foot.manual": "Посібник однією сторінкою", "foot.marks": "M-VAVE і FM-1 належать їхнім власникам. Ableton і Link — торгові марки Ableton AG. Terykons не пов'язаний із M-VAVE, Mutable Instruments чи Ableton.", "foot.source": "Код", "nav.academy": "Академія", "nav.changelog": "Що змінилося", "nav.companion": "Companion", "nav.docs": "Документація", "nav.emu": "Емулятор", "nav.engines": "Рушії", "nav.features": "Можливості", "nav.feedback": "Баг чи ідея", "nav.guide": "Інтерактивні схеми", "nav.install": "Встановлення", "nav.instrument": "Інструмент", "nav.learn": "Навчання", "nav.link": "Ableton Link", "nav.listen": "Музика", "nav.live": "LIVE", "nav.music": "Демо", "nav.packs": "Заводські набори", "nav.song": "Song Mode", "nav.story": "Міста, які звучать", "nav.tools": "Застосунки", "nav.usb": "USB-аудіо", "nav.visuals": "Візуали", "nav.wifi": "Wi-Fi", "navs.academy": "Уроки на емуляторі", "navs.changelog": "Усі версії коротко", "navs.companion": "Копія патернів і звуків", "navs.docs": "Посібники, PDF, пошук", "navs.emu": "FM-1 у вкладці", "navs.engines": "21 для синтів, 6 для барабанів", "navs.features": "Що вміє FM-1 із Terykons", "navs.guide": "Панель, звук, секвенсор", "navs.install": "Просто з браузера", "navs.link": "Один темп із Live і телефоном", "navs.live": "М'юти, нарізка, петлі, чотири ручки", "navs.music": "Шість стилів, у кожного демо й пісня", "navs.packs": "195 звуків у чотирьох банках", "navs.song": "Пісня з патернів", "navs.story": "Торецьк і назви звуків", "navs.usb": "Десять каналів у DAW", "navs.visuals": "Сцени на проєктор під ноти FM-1", "navs.wifi": "Дати FM-1 мережу", "ui.install": "Встановити", "ui.language": "Мова", "ui.menu": "Меню", "ui.skip": "До змісту"}, "en": {"foot.analytics": "Analytics", "foot.by": "By", "foot.feedback": "A bug or an idea", "foot.licence": "Licences and credits", "foot.line": "Open firmware for the M-VAVE FM-1", "foot.manual": "The manual on one page", "foot.marks": "M-VAVE and FM-1 belong to their owners. Ableton and Link are trademarks of Ableton AG. Terykons is not affiliated with M-VAVE, Mutable Instruments or Ableton.", "foot.source": "Source", "nav.academy": "Academy", "nav.changelog": "Changelog", "nav.companion": "Companion", "nav.docs": "Documentation", "nav.emu": "Emulator", "nav.engines": "Engines", "nav.features": "Features", "nav.feedback": "Bug or idea", "nav.guide": "Interactive guide", "nav.install": "Install", "nav.instrument": "Instrument", "nav.learn": "Learn", "nav.link": "Ableton Link", "nav.listen": "Music", "nav.live": "LIVE", "nav.music": "Demos", "nav.packs": "Factory packs", "nav.song": "Song Mode", "nav.story": "Towns you can hear", "nav.tools": "Apps", "nav.usb": "USB audio", "nav.visuals": "Visuals", "nav.wifi": "Wi-Fi", "navs.academy": "Lessons on the emulator", "navs.changelog": "Every version in brief", "navs.companion": "Back up patterns and sounds", "navs.docs": "Manuals, PDFs, search", "navs.emu": "An FM-1 in a tab", "navs.engines": "21 for synths, 6 for drums", "navs.features": "What an FM-1 does with Terykons", "navs.guide": "Panel, sound, sequencer", "navs.install": "Straight from the browser", "navs.link": "One tempo with Live and a phone", "navs.live": "Mutes, cuts, loops, four knobs", "navs.music": "Six styles, a demo and a song each", "navs.packs": "195 sounds in four banks", "navs.song": "A song out of patterns", "navs.story": "Toretsk and the names of the sounds", "navs.usb": "Ten channels into a DAW", "navs.visuals": "Scenes for a projector, drawn by the FM-1", "navs.wifi": "Give the FM-1 a network", "ui.install": "Install", "ui.language": "Language", "ui.menu": "Menu", "ui.skip": "Skip to the content"}, "ru": {"foot.analytics": "Аналитика", "foot.by": "Автор:", "foot.feedback": "Баг или идея", "foot.licence": "Лицензии и авторы", "foot.line": "Открытая прошивка для M-VAVE FM-1", "foot.manual": "Руководство одной страницей (англ.)", "foot.marks": "M-VAVE и FM-1 принадлежат их владельцам. Ableton и Link — торговые марки Ableton AG. Terykons не связан с M-VAVE, Mutable Instruments или Ableton.", "foot.source": "Код", "nav.academy": "Академия", "nav.changelog": "Что изменилось", "nav.companion": "Companion", "nav.docs": "Документация", "nav.emu": "Эмулятор", "nav.engines": "Движки", "nav.features": "Возможности", "nav.feedback": "Баг/идея", "nav.guide": "Интерактивные схемы", "nav.install": "Установка", "nav.instrument": "Инструмент", "nav.learn": "Обучение", "nav.link": "Ableton Link", "nav.listen": "Музыка", "nav.live": "LIVE", "nav.music": "Демо", "nav.packs": "Заводские наборы", "nav.song": "Song Mode", "nav.story": "Города, которые звучат", "nav.tools": "Приложения", "nav.usb": "USB-аудио", "nav.visuals": "Визуалы", "nav.wifi": "Wi-Fi", "navs.academy": "Уроки на эмуляторе", "navs.changelog": "Все версии коротко", "navs.companion": "Копия паттернов и звуков", "navs.docs": "Руководства, PDF, поиск", "navs.emu": "FM-1 во вкладке", "navs.engines": "21 для синтов, 6 для барабанов", "navs.features": "Что умеет FM-1 с Terykons", "navs.guide": "Панель, звук, секвенсор", "navs.install": "Прямо из браузера", "navs.link": "Один темп с Live и телефоном", "navs.live": "Мьюты, нарезка, петли, четыре ручки", "navs.music": "Шесть стилей, у каждого демо и песня", "navs.packs": "195 звуков в четырёх банках", "navs.song": "Песня из паттернов", "navs.story": "Торецк и названия звуков", "navs.usb": "Десять каналов в DAW", "navs.visuals": "Сцены на проектор под ноты FM-1", "navs.wifi": "Дать FM-1 сеть", "ui.install": "Установить", "ui.language": "Язык", "ui.menu": "Меню", "ui.skip": "К содержанию"}, "es": {"foot.analytics": "Analítica", "foot.by": "Autor:", "foot.feedback": "Un fallo o una idea", "foot.licence": "Licencias y autores", "foot.line": "Firmware abierto para el M-VAVE FM-1", "foot.manual": "El manual en una página (en inglés)", "foot.marks": "M-VAVE y FM-1 pertenecen a sus propietarios. Ableton y Link son marcas de Ableton AG. Terykons no tiene relación con M-VAVE, Mutable Instruments ni Ableton.", "foot.source": "Código", "nav.academy": "Academia", "nav.changelog": "Cambios", "nav.companion": "Companion", "nav.docs": "Documentación", "nav.emu": "Emulador", "nav.engines": "Motores", "nav.features": "Funciones", "nav.feedback": "Fallo o idea", "nav.guide": "Guía interactiva", "nav.install": "Instalación", "nav.instrument": "Instrumento", "nav.learn": "Aprender", "nav.link": "Ableton Link", "nav.listen": "Música", "nav.live": "LIVE", "nav.music": "Demos", "nav.packs": "Bancos de fábrica", "nav.song": "Song Mode", "nav.story": "Ciudades que suenan", "nav.tools": "Aplicaciones", "nav.usb": "Audio USB", "nav.visuals": "Visuales", "nav.wifi": "Wi-Fi", "navs.academy": "Lecciones en el emulador", "navs.changelog": "Todas las versiones en breve", "navs.companion": "Copia de patrones y sonidos", "navs.docs": "Manuales, PDF, búsqueda", "navs.emu": "Un FM-1 en una pestaña", "navs.engines": "21 para sintes, 6 para percusión", "navs.features": "Lo que hace un FM-1 con Terykons", "navs.guide": "Panel, sonido, secuenciador", "navs.install": "Desde el navegador", "navs.link": "Un mismo tempo con Live y el móvil", "navs.live": "Mutes, cortes, bucles, cuatro mandos", "navs.music": "Seis estilos, cada uno con demo y canción", "navs.packs": "195 sonidos en cuatro bancos", "navs.song": "Una canción hecha de patrones", "navs.story": "Toretsk y los nombres de los sonidos", "navs.usb": "Diez canales hacia el DAW", "navs.visuals": "Escenas para un proyector, al son del FM-1", "navs.wifi": "Dale una red al FM-1", "ui.install": "Instalar", "ui.language": "Idioma", "ui.menu": "Menú", "ui.skip": "Ir al contenido"}, "fr": {"foot.analytics": "Statistiques", "foot.by": "Par", "foot.feedback": "Un bug ou une idée", "foot.licence": "Licences et crédits", "foot.line": "Firmware libre pour le M-VAVE FM-1", "foot.manual": "Le manuel sur une page (en anglais)", "foot.marks": "M-VAVE et FM-1 appartiennent à leurs propriétaires. Ableton et Link sont des marques d'Ableton AG. Terykons n'est lié ni à M-VAVE, ni à Mutable Instruments, ni à Ableton.", "foot.source": "Code", "nav.academy": "Académie", "nav.changelog": "Versions", "nav.companion": "Companion", "nav.docs": "Documentation", "nav.emu": "Émulateur", "nav.engines": "Moteurs", "nav.features": "Fonctions", "nav.feedback": "Bug ou idée", "nav.guide": "Guide interactif", "nav.install": "Installation", "nav.instrument": "Instrument", "nav.learn": "Apprendre", "nav.link": "Ableton Link", "nav.listen": "Musique", "nav.live": "LIVE", "nav.music": "Démos", "nav.packs": "Packs d'usine", "nav.song": "Song Mode", "nav.story": "Des villes qu'on entend", "nav.tools": "Applications", "nav.usb": "Audio USB", "nav.visuals": "Visuels", "nav.wifi": "Wi-Fi", "navs.academy": "Des leçons sur l'émulateur", "navs.changelog": "Tout l'historique en bref", "navs.companion": "Sauvegarder patterns et sons", "navs.docs": "Manuels, PDF, recherche", "navs.emu": "Un FM-1 dans un onglet", "navs.engines": "21 pour les synthés, 6 pour la batterie", "navs.features": "Ce que fait un FM-1 avec Terykons", "navs.guide": "Façade, son, séquenceur", "navs.install": "Depuis le navigateur", "navs.link": "Un même tempo avec Live et le téléphone", "navs.live": "Mutes, découpes, boucles, quatre potards", "navs.music": "Six styles, une démo et un morceau chacun", "navs.packs": "195 sons dans quatre banques", "navs.song": "Un morceau fait de patterns", "navs.story": "Toretsk et les noms des sons", "navs.usb": "Dix canaux vers la DAW", "navs.visuals": "Des scènes à projeter, dessinées par le FM-1", "navs.wifi": "Donner un réseau au FM-1", "ui.install": "Installer", "ui.language": "Langue", "ui.menu": "Menu", "ui.skip": "Aller au contenu"}, "de": {"foot.analytics": "Statistik", "foot.by": "Von", "foot.feedback": "Bug oder Idee", "foot.licence": "Lizenzen und Credits", "foot.line": "Offene Firmware für den M-VAVE FM-1", "foot.manual": "Das Handbuch auf einer Seite (englisch)", "foot.marks": "M-VAVE und FM-1 gehören ihren Eigentümern. Ableton und Link sind Marken der Ableton AG. Terykons steht in keiner Verbindung zu M-VAVE, Mutable Instruments oder Ableton.", "foot.source": "Quellcode", "nav.academy": "Akademie", "nav.changelog": "Changelog", "nav.companion": "Companion", "nav.docs": "Dokumentation", "nav.emu": "Emulator", "nav.engines": "Engines", "nav.features": "Funktionen", "nav.feedback": "Bug oder Idee", "nav.guide": "Interaktiver Guide", "nav.install": "Installation", "nav.instrument": "Instrument", "nav.learn": "Lernen", "nav.link": "Ableton Link", "nav.listen": "Musik", "nav.live": "LIVE", "nav.music": "Demos", "nav.packs": "Werks-Packs", "nav.song": "Song Mode", "nav.story": "Städte, die klingen", "nav.tools": "Apps", "nav.usb": "USB-Audio", "nav.visuals": "Visuals", "nav.wifi": "WLAN", "navs.academy": "Lektionen am Emulator", "navs.changelog": "Alle Versionen in Kürze", "navs.companion": "Backup für Patterns und Sounds", "navs.docs": "Handbücher, PDFs, Suche", "navs.emu": "Ein FM-1 im Browser-Tab", "navs.engines": "21 für Synths, 6 für Drums", "navs.features": "Was ein FM-1 mit Terykons kann", "navs.guide": "Bedienfeld, Klang, Sequenzer", "navs.install": "Direkt aus dem Browser", "navs.link": "Ein Tempo mit Live und Handy", "navs.live": "Mutes, Cuts, Loops, vier Regler", "navs.music": "Sechs Stile, je ein Demo und ein Song", "navs.packs": "195 Sounds in vier Bänken", "navs.song": "Ein Song aus Patterns", "navs.story": "Torezk und die Namen der Sounds", "navs.usb": "Zehn Kanäle in die DAW", "navs.visuals": "Szenen für den Beamer, vom FM-1 gespielt", "navs.wifi": "Gib dem FM-1 ein Netz", "ui.install": "Installieren", "ui.language": "Sprache", "ui.menu": "Menü", "ui.skip": "Zum Inhalt"}}});
