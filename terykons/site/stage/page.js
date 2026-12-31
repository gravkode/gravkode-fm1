/* SPDX-License-Identifier: MPL-2.0 */
/* The stage on its page (theme/pages/visuals.html): the buttons, the keys, the full screen, the frames. The words, the songs and
 * their addresses come from #sg-data (gen/extra.py page_visuals). Addresses with ?scene=dust, ?song=techno&at=60, ?auto=1. */
(function () {
  'use strict';
  const $ = (i) => document.getElementById(i), box = $('stage'), d = JSON.parse($('sg-data').textContent), w = d.ui, ask = new URLSearchParams(location.search);
  const song = $('sg-song'), say = (t) => { $('sg-say').textContent = t || ''; };

  Stage.calmMotion = matchMedia('(prefers-reduced-motion: reduce)').matches;
  Stage.samples = +ask.get('samples') || 0;
  Stage.names = d.latin ? 1 : 0;                          /* the towns' names: Ukrainian, or as on the FM-1's screen */
  let none;
  try { none = Stage.start($('sg-cv')); } catch (e) { console.error(e); none = 'shader'; }
  if (none) {                                             /* no WebGL 2, or one that cannot draw this: a picture of it, and it is said */
    const i = new Image(); i.src = d.poster; i.alt = ''; $('sg-cv').replaceWith(i);
    box.classList.add('none'); say(w.gl);
    return;
  }

  /* the scenes: a button each, and the one that lets them change by themselves */
  const tabs = [...box.querySelectorAll('[data-scene]')], at = (id) => Stage.scenes.findIndex((s) => s.id === id);
  const auto = (on) => { Stage.auto = on === undefined ? !Stage.auto : on; $('sg-auto').setAttribute('aria-pressed', Stage.auto); };
  Stage.onscene = (id) => { tabs.forEach((b) => b.setAttribute('aria-pressed', b.dataset.scene === id)); box.classList.toggle('paper', !!Stage.scenes[Stage.at].paper); };      /* (id may be the one to come; paper: the one that is on) */
  tabs.forEach((b) => { b.onclick = () => Stage.go(at(b.dataset.scene)); });
  document.querySelectorAll('a[data-go]').forEach((a) => a.addEventListener('click', (e) => {        /* the pictures further down */
    e.preventDefault(); Stage.go(at(a.dataset.go)); box.scrollIntoView({ block: 'end' });
  }));
  $('sg-auto').onclick = () => auto();
  Stage.at = Math.max(0, at(ask.get('scene'))); auto(ask.get('auto') === '1'); Stage.onscene(Stage.scenes[Stage.at].id);

  function look() {                                       /* the panel, as things are */
    const s = Music.source === 'song' && Music.title();
    $('sg-play').hidden = !s; $('sg-play').textContent = Music.playing ? w.pause : w.play;
    box.classList.toggle('on', Music.playing || !!s || !!Music.port());
    if (!Music.playing) box.classList.remove('away');
    if (Music.source === 'midi') say(Music.port() ? (Music.playing ? '' : w.ok) : w.none);
    awake();
  }
  Music.onstate = look;
  Music.onnote = Stage.note;
  async function play(id, from) {
    const s = d.songs.find((x) => x.id === id);
    if (!s) return;
    song.value = id; say('');
    try { await Music.song(s, from); } catch (e) { if (e.name !== 'AbortError' && e.name !== 'NotAllowedError') say(w.bad); }      /* (not allowed: the browser wants a click first, and Play is there) */
    look();
  }
  Music.onended = () => { const i = d.songs.findIndex((s) => s.id === song.value); play(d.songs[(i + 1) % d.songs.length].id); };
  const mono = () => { Stage.mono = !Stage.mono; $('sg-mono').setAttribute('aria-pressed', Stage.mono); };
  const full = () => document.fullscreenElement ? document.exitFullscreen() : box.requestFullscreen().catch(() => {});
  $('sg-midi').onclick = async () => { song.value = ''; const r = await Music.connect(); say(w[r]); look(); };
  song.onchange = () => { play(song.value); song.blur(); };
  $('sg-play').onclick = () => Music.toggle(); $('sg-mono').onclick = mono; $('sg-full').onclick = full;
  $('sg-full').hidden = !document.fullscreenEnabled;      /* (an iPhone has none) */

  /* the keys, while the stage is in sight and nothing else has the focus */
  let seen = true;
  new IntersectionObserver((e) => { seen = e[e.length - 1].intersectionRatio > .1; }, { threshold: [0, .1, .2] }).observe(box);
  addEventListener('keydown', (e) => {
    if (e.metaKey || e.ctrlKey || e.altKey || !seen || e.target === song || e.target !== document.body && !box.contains(e.target)) return;
    const k = e.key.toLowerCase(), n = d.songs[+k - 1];
    if (k === 'arrowright' || k === 'arrowleft') Stage.step(k === 'arrowright' ? 1 : -1);
    else if (e.code === 'KeyA') auto(); else if (e.code === 'KeyF') { if (document.fullscreenEnabled) full(); } else if (e.code === 'KeyM') mono(); else if (n) play(n.id);
    else if (k === ' ' && e.target.tagName !== 'BUTTON') { if (Music.toggle()) e.preventDefault(); }
  });

  /* the panel goes away while the music plays and nobody moves the mouse; the screen stays awake */
  let moved = performance.now(), lock = null;
  for (const n of ['pointermove', 'pointerdown', 'keydown', 'focusin']) addEventListener(n, () => { moved = performance.now(); box.classList.remove('away'); });
  async function awake() {
    if (Music.playing && !lock && navigator.wakeLock && !document.hidden) { try { lock = await navigator.wakeLock.request('screen'); lock.addEventListener('release', () => { lock = null; }); } catch (e) { lock = null; } }
    else if (!Music.playing && lock) lock.release();
  }
  document.addEventListener('visibilitychange', awake);

  /* the frames; a computer that cannot keep up gets a coarser picture, a finer one again when it can (by the middle one of
   * 150 frames: a stumble does not count; where coarser did not help, it is the screen that is slow) */
  let last = 0, before = 0, top = 1, well = 0, times = [];
  function judge(mid) {
    if (document.hidden || before < 0 || mid > .09) return;       /* (.09: a window nobody sees, slowed by the system) */
    if (before && mid > before * .92) { Stage.scale = 1; before = -1; return; }
    before = 0;
    if (mid > .0195) { if (well < 0) top = Stage.scale * .8; well = 0; if (Stage.scale > .4) { before = mid; Stage.scale *= .8; } }
    else if (mid < .0175 && Stage.scale < top && ++well > 1) { Stage.scale = Math.min(top, Stage.scale * 1.25); well = -1; }
  }
  function frame(t) {
    const dt = Math.min(.1, (t - last) / 1000 || .016); last = t;
    Music.step(dt);
    if (seen) {                                           /* (scrolled away it draws nothing) */
      Stage.frame(dt);
      times.push(dt);
      if (times.length === 150) { judge(times.sort((a, b) => a - b)[75]); times = []; }
    }
    if (Music.playing && t - moved > 3500) box.classList.add('away');
    requestAnimationFrame(frame);
  }
  requestAnimationFrame(frame);
  if (ask.get('song')) play(ask.get('song'), +ask.get('at') || 0);
})();
