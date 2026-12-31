/* SPDX-License-Identifier: MPL-2.0 */
/* The stage's ears: what the FM-1 plays, as the scene needs it. Two sources, one shape: the FM-1 itself over Web MIDI (its
 * notes, a track a channel, its clock, start and stop), or a song of the site with the same notes beside its sound
 * (Music.song({notes, audio}): the addresses of notes/ID.json, made by pieces.py notes, and of its mp3). The scene reads Music.tracks, Music.beat, Music.playing; it never knows which it is.
 *
 * A track: lv its level now (0..1: struck, falling, held), slow the same smoothed, last its newest notes {t, v, p, n, on}
 * (t: seconds of Music.now(), v: velocity 0..1, p: pitch 0..1 in the track's own range, n: its MIDI number). Music.onnote(track, v, p) is called as each note begins. */
(function () {
  'use strict';
  const TRACKS = ['S1', 'S2', 'S3', 'S4', 'D1', 'D2', 'D3', 'D4'];
  const FALL = [.9, .5, .45, 1.4, .30, .28, .13, .2];     /* seconds a track's level falls in (app/home.c's order, longer: a big picture) */
  const KEEP = 4;                                         /* the newest notes kept of each track */
  const M = window.Music = {
    TRACKS, KEEP, tracks: [], beat: 0, bpm: 120, playing: false, source: 'none', onnote: null, onstate: null,
    lastKick: -1e9, notes: 0, one: 0                      /* one: the beat the tune began on (its bars go from there) */
  };
  const now = M.now = () => performance.now() / 1000;
  for (let i = 0; i < 8; i++) M.tracks.push({ lv: 0, slow: 0, held: new Map(), last: Array.from({ length: KEEP }, () => ({ t: -1e9, v: 0, p: .5, n: 60 })), lo: 48, hi: 72 });

  function on(track, note, vel, at) {
    const k = M.tracks[track], t = at === undefined ? now() : at;
    k.lo = Math.min(k.lo + .02, note); k.hi = Math.max(k.hi - .02, note, k.lo + 12);   /* (the track's own range: its lowest note at the foot, its highest at the top) */
    const n = { t, v: vel / 127, p: (note - k.lo) / (k.hi - k.lo), n: note, on: true };
    k.last.unshift(n); k.last.length = KEEP;
    k.held.set(note, n);
    if (track === 4) M.lastKick = t;
    M.notes++;
    if (M.onnote) M.onnote(track, n.v, n.p);
  }
  function off(track, note) {
    const k = M.tracks[track], n = k.held.get(note);
    if (n) { n.on = false; k.held.delete(note); }
  }
  function quiet() { for (const k of M.tracks) { for (const n of k.held.values()) n.on = false; k.held.clear(); } }

  /* ------------------------------------------------------------------ the FM-1, over MIDI */
  const midi = { access: null, port: null, clocks: [], ticks: 0, first: 0, at: 0 };
  function heard(e) {
    const d = e.data, st = d[0], t = e.timeStamp / 1000 || now();
    if (st === 0xF8) {                                    /* 24 a beat: the tempo from the last two beats of them */
      const c = midi.clocks;
      if (c.length && t - c[c.length - 1] > .5) c.length = 0;
      c.push(t); if (c.length > 49) c.shift();
      midi.ticks++; midi.at = t;
      if (c.length > 6) M.bpm = 60 / ((c[c.length - 1] - c[0]) / (c.length - 1) * 24);
      if (!M.playing && c.length > 12) {                  /* (the FM-1 sends its clock only while it plays: the page was opened in the middle of it) */
        midi.ticks = 0; midi.first = M.one = M.beat; state(true);
      }
    } else if (st === 0xFA || st === 0xFB) {
      if (st === 0xFA) midi.ticks = -1;
      midi.at = t;
      midi.first = M.beat - Math.max(0, midi.ticks) / 24;        /* (the flight goes on from where it is) */
      M.one = midi.first;
      state(true);
    } else if (st === 0xFC) { midi.clocks.length = 0; state(false); quiet(); }
    else if (st < 0xF0 && (st & 15) < 8) {
      const kind = st & 0xF0;
      if (kind === 0x90 && d[2]) on(st & 15, d[1], d[2], t);
      else if (kind === 0x80 || kind === 0x90) off(st & 15, d[1]);
      else if (kind === 0xB0 && (d[1] === 123 || d[1] === 120)) quiet();
    }
  }
  function state(p) { if (M.playing !== p) { M.playing = p; if (M.onstate) M.onstate(); } }

  const ours = (p) => /terykons|fm-?1\b/i.test(p.name || '');
  M.ports = () => midi.access ? [...midi.access.inputs.values()].filter((p) => p.state === 'connected') : [];
  M.port = () => midi.port && midi.port.state === 'connected' ? midi.port : null;
  M.listen = function (port) {
    if (midi.port && midi.port !== port) midi.port.onmidimessage = null;
    midi.port = port || null;
    if (port) { port.onmidimessage = heard; M.source = 'midi'; demo.stop(); }
    if (M.onstate) M.onstate();
  };
  /* asks the browser for MIDI, takes the FM-1 if it is there: 'ok', 'none' (no FM-1 yet: it is taken as it is plugged in),
   * 'no' (this browser has no Web MIDI), 'denied' */
  let last = 0;                                           /* what was asked for last: an answer that comes later than another's is dropped */
  M.connect = async function () {
    if (!navigator.requestMIDIAccess) return 'no';
    if (!midi.access) {
      try { midi.access = await navigator.requestMIDIAccess({ sysex: false }); } catch (e) { return 'denied'; }
      midi.access.onstatechange = () => {
        if (M.source === 'song') return;
        if (!M.port()) { quiet(); state(false); M.listen(M.ports().find(ours)); }
        else if (M.onstate) M.onstate();
      };
    }
    last++; demo.stop(); M.source = 'midi';
    const p = M.ports().find(ours);
    M.listen(p);
    return p ? 'ok' : 'none';
  };

  /* ------------------------------------------------------------------ a song of the site, with its notes */
  const demo = {
    audio: null, song: null, i: 0, offs: [], skew: 0,
    stop() { if (demo.audio) demo.audio.pause(); demo.song = null; quiet(); state(false); },
    seek() {                                              /* where the sound is now: the notes before it are past */
      const ms = demo.audio.currentTime * 1000, n = demo.song.notes;
      quiet(); demo.offs = [];
      let a = 0, b = n.length;
      while (a < b) { const m = a + b >> 1; if (n[m][0] < ms) a = m + 1; else b = m; }
      demo.i = a;
    },
    tick() {
      const a = demo.audio, s = demo.song, ms = a.currentTime * 1000, t = now();
      while (demo.i < s.notes.length && s.notes[demo.i][0] <= ms) {
        const [at, track, note, vel, long] = s.notes[demo.i++];
        if (ms - at < 250) { on(track, note, vel, t - (ms - at) / 1000); demo.offs.push([at + long, track, note]); }
      }
      demo.offs = demo.offs.filter((o) => o[0] > ms || (off(o[1], o[2]), false));
    }
  };
  M.song = async function (of, at) {
    const mine = ++last, r = await fetch(of.notes);
    if (!r.ok) throw new Error(of.notes + ': ' + r.status);
    const s = await r.json();
    if (mine !== last) return null;                       /* (another song, or the FM-1, chosen meanwhile) */
    if (midi.port) { midi.port.onmidimessage = null; midi.port = null; }
    quiet();
    M.source = 'song'; M.bpm = s.bpm; demo.song = null;
    if (!demo.audio) {
      demo.audio = new Audio(); demo.audio.preload = 'auto';
      demo.audio.addEventListener('seeked', () => demo.song && demo.seek());
      demo.audio.addEventListener('play', () => state(true));
      demo.audio.addEventListener('pause', () => { quiet(); state(false); });
      demo.audio.addEventListener('ended', () => { if (M.onended) M.onended(); });
    }
    demo.audio.src = of.audio;
    demo.song = s; demo.i = 0; demo.offs = []; demo.first = M.one = M.beat;
    if (at) demo.audio.currentTime = at;
    await demo.audio.play();
    return s;
  };
  M.toggle = function () { const a = demo.audio; if (demo.song && a) { if (a.paused) a.play(); else a.pause(); return true; } return false; };
  M.title = () => demo.song && M.source === 'song' ? demo.song.style + ' · ' + demo.song.title : '';
  M.at = () => demo.song ? demo.audio.currentTime : 0;

  /* a frame: the beat goes on, the levels fall */
  M.step = function (dt) {
    const t = now();
    if (demo.song && !demo.audio.paused) demo.tick();
    if (M.playing && M.source === 'midi' && t - midi.at > 2) { midi.clocks.length = 0; quiet(); state(false); }      /* (the clock has gone without a stop: the cable, or CLOCK turned off) */
    if (M.playing && M.source === 'song') M.beat = demo.first + demo.audio.currentTime * M.bpm / 60;
    else if (M.playing && t - midi.at < .5) {             /* the clock's beat, gone on evenly between its ticks */
      const want = midi.first + Math.max(0, midi.ticks) / 24 + (t - midi.at) * M.bpm / 60, d = want - M.beat;
      M.beat += dt * M.bpm / 60 + (Math.abs(d) > 1 ? d * .02 : d * .15);
    } else M.beat += dt * (M.playing ? M.bpm / 60 : .7);  /* (nothing plays: a slow drift) */
    for (let i = 0; i < 8; i++) {
      const k = M.tracks[i];
      let lv = 0;
      for (const n of k.last) {
        const age = Math.max(0, t - n.t), fall = n.v * Math.exp(-age / FALL[i]);
        lv = Math.max(lv, n.on && i < 4 ? Math.max(fall, n.v * .5 * Math.exp(-age / 6)) : fall);
      }
      k.lv = lv;
      k.slow += (lv - k.slow) * (1 - Math.exp(-dt / (lv > k.slow ? .05 : .5)));
    }
  };
})();
