/* SPDX-License-Identifier: MPL-2.0 */
/* The oscilloscope: the notes as ink on paper. A note is a point going round; the points of the notes that sound are added up,
 * and the sum leaves 48 000 dots a second on a sheet that runs away from it. Two notes go round opposite ways, so the figure is
 * their interval, brought into one octave: p:q has p + q petals, an octave three, a fifth five, a fourth seven.
 *   S1 S2 S3 S4   on every beat the lowest note and the newest take the pen, a third one trims the line; each swells the figure
 *                 as it is struck, and the newest dots have the colours of their tracks
 *   D1 kick       its falling pitch: a wide bell that closes to a point; the figure gives way to it
 *   D2 D3 D4      a few of the dots fly off the line: D2 a cloud, D3 a spray, D4 a ring
 * The camera looks at the figure from its mouth, from the side, from its far end, another way every eight bars; without a kick
 * it draws back until all ten seconds are in sight, with their scale. */
(function () {
  'use strict';
  const S = window.Stage, { mixf } = S;
  const RATE = 48000, HZ = 100, SLOTS = 1024, SECS = 10, N = RATE * SECS, PENS = 3, ROWS = PENS + 2, FAST = 6.4;      /* a slot: what sounds, a hundredth of a second of it; FAST: how far the sheet runs in a second */
  const PAPER = 'vec3(.560, .520, .455)';
  const COMMON = `
const float FAST = ${FAST.toFixed(2)};
const vec3 INK = vec3(.030, .026, .030);
vec3 inkOf(int t) { vec3 h = uHue[t].rgb; h /= max(h.r, max(h.g, h.b)); return pow(h, vec3(1.25)) * vec3(.62, .50, .66); }
`;
  /* the sheet: paper with the faint millimetres of a mine surveyor's, that move with the camera's look a little */
  const SHEET_F = COMMON + `in vec3 vD; out vec4 o;
float rule(vec2 p, float step1, float w) { vec2 a = abs(fract(p / step1 - .5) - .5) * step1; return smoothstep(w, w * .35, min(a.x, a.y)); }
void main() {
  vec2 p = gl_FragCoord.xy / uSize.y * 100.; float px = 100. / uSize.y;
  vec3 c = ${PAPER} * (1. + .050 * (fbm(p * .07) - .5) + .035 * (noise(p * 2.3) - .5) + .03 * (noise(p * vec2(.6, 5.)) - .5));
  float g = rule(p, 1.25, px * 1.1) * .030 + rule(p, 6.25, px * 1.4) * .055 + rule(p, 12.5, px * 1.7) * .070; c *= 1. - g * vec3(.35, 1., 1.25);
  o = vec4(c, 1.);
}`;
  const DOT_V = COMMON + `uniform highp sampler2D uTape; uniform ivec2 uAt; uniform float uAge; uniform vec4 uLook; out vec4 vC;
vec2 turn(float a) { a = fract(a) * 6.2831853; return vec2(cos(a), sin(a)); }
void main() {                           /* uAt: the newest slot, the slots there are; uAge: how old its end is */
  gl_Position = vec4(2., 2., 2., 1.); gl_PointSize = 0.; vC = vec4(0.);
  int back = gl_VertexID / ${RATE / HZ}, sub = ${RATE / HZ - 1} - gl_VertexID % ${RATE / HZ}, k = uAt.x - 1 - back; if (back >= uAt.y - 1) return;
  int x = k & ${SLOTS - 1}, x1 = (k + 1) & ${SLOTS - 1}; float dt = (float(sub) + .5) / ${RATE}., f = (float(sub) + .5) / ${RATE / HZ}., age = uAge + (float(back) + 1. - f) / ${HZ}.;
  vec4 z0 = texelFetch(uTape, ivec2(x, ${PENS + 1}), 0), z = mix(z0, texelFetch(uTape, ivec2(x1, ${PENS + 1}), 0), f); int some = int(z0.w);      /* the drums' noise; which of the notes sound */
  vec2 p = vec2(0.); vec3 hue = vec3(0.); float sum = 1e-3;
  for (int i = 0; i <= ${PENS}; i++) {
    if ((some >> i & 1) == 0) continue; vec4 a = texelFetch(uTape, ivec2(x, i), 0); float am = mix(a.x, texelFetch(uTape, ivec2(x1, i), 0).x, f);
    float dir = i == 1 ? -1. : 1.; p += am * turn(a.y + a.z * dt) * vec2(1., dir); int t = int(a.w); if (i < ${PENS}) { hue += inkOf(t) * am; sum += am; }
  }
  vec3 r = h3(ivec3(k, sub, 3)), q = h3(ivec3(k, sub, 9)); float g = sqrt(-2. * log(max(r.x, 1e-5))), an = r.y * 6.2831853; vec2 no = vec2(cos(an), sin(an)) * g;
  float sn = z.x * step(r.z, .13), ht = z.y * step(.965, r.z), pk = z.z * step(q.x, .07);      /* (a few of the dots: the line itself stays whole) */
  p += no * (sn * 2.3 + z.x * .010) + normalize(no + 1e-4) * (ht * (6.5 + 2.5 * g) + pk * (4.6 + .15 * g));
  float len = length(p); p *= 1. / (1. + len * .055); float zz = age * FAST + (q.z - .5) * (sn * 2.2 + ht * .8);
  vec3 at = vec3(p, zz); float w = dot(at - uCam.xyz, uF.xyz); if (w < .7) return;
  /* the ink: black, the newest in their tracks' colours, a drum's noise in its own */
  float fresh = exp(-age * .9), tint = .10 + .85 * fresh; vec3 ink = mix(INK, hue / sum * .8, tint * smoothstep(.02, .3, sum)); float d2 = step(.12, sn), d3 = step(.06, ht), d4 = step(.08, pk);
  ink = mix(ink, inkOf(5), d2 * .85); ink = mix(ink, inkOf(6), d3 * .85); ink = mix(ink, inkOf(7), d4 * .8);
  float px = .0150 * (1. + .8 * fresh) / (w * uSize.z), s = max(px, .80), dark = min(px * px / (s * s), 1.) * uLook.x * smoothstep(.7, 3., w) * smoothstep(${SECS}., ${SECS - 1.5}, age) * (1. - .35 * max(d2, d3)) * exp(-pow(age / uLook.z, 3.));
  vC = vec4(1. - ink, dark); gl_Position = project(at); gl_PointSize = clamp(s * 2., 1.6, 22.);
}`;
  const DOT_F = `in vec4 vC; out vec4 o; void main() { vec2 p = gl_PointCoord * 2. - 1.; o = vec4(vC.rgb * vC.a * smoothstep(1., .35, dot(p, p)), 0.); }`;
  /* the pen itself: the black dot the line comes out of */
  const PEN_V = COMMON + `uniform vec2 uPen; out vec4 vC; void main() { vec3 p = vec3(uPen / (1. + length(uPen) * .055), 0.); gl_Position = project(p); float w = dot(p - uCam.xyz, uF.xyz); gl_PointSize = w < .7 ? 0. : clamp(.34 / (w * uSize.z), 5., 60.); vC = vec4(1. - INK, 1.); }`;
  /* the seconds, along the sheet */
  const TICK_V = COMMON + `uniform vec4 uLook; out vec4 vC;
void main() {
  int i = gl_VertexID / 2, e = gl_VertexID & 1; bool ax = i == ${SECS * 10 + 1}; bool big = i % 10 == 0; vec3 p = ax ? vec3(0., -7.6, e == 0 ? 0. : ${SECS}. * FAST) : vec3(0., -7.6 - (e == 0 ? 0. : big ? .9 : .4), float(i) * .1 * FAST);
  vC = vec4(1. - INK, .75 * uLook.y); gl_Position = project(p);
}`;
  const TICK_F = `in vec4 vC; out vec4 o; void main() { o = vec4(vC.rgb * vC.a, 0.); }`;
  /* what sounds, written in the corner: the interval, the notes, how often they swing */
  const WORD_V = `uniform vec4 uBox; out vec2 vU; void main() { vec2 p = vec2(gl_VertexID & 1, gl_VertexID >> 1); vU = vec2(p.x, 1. - p.y); gl_Position = vec4(uBox.xy + uBox.zw * p, 0., 1.); }`;
  const WORD_F = COMMON + `in vec2 vU; out vec4 o; uniform sampler2D uWord; void main() { o = vec4((1. - INK) * texture(uWord, vU).a * .92, 0.); }`;

  let gl, P = {}, V = {}, tape, word, cv, g2, slot = 0, first = 0, over = 0, said = '', saidAt = 0, view = null, idle = 0, idleAt = 0, keys = false, beat = null;
  const row = new Float32Array(ROWS * 4), cam = { x: 0, y: 0, z: -14, org: 0, yaw: 0, pitch: 0, roll: 0, fov: .47 }, kick = { v: 0, age: 9, ph: 0 }, noise = [0, 0, 0], dot = [0, 0];
  const pens = Array.from({ length: PENS }, () => ({ a: 0, to: 0, r: 1, t: 1, n: 0, of: null }));      /* a pen: how far out it goes, how often round (in the lowest one's turns), whose note it is */
  const BIG = [3.4, 3.2, .30], TWIST = .055;              /* TWIST: how often a second the whole figure turns: the sheet shows it as a screw */
  const NAMES = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'], JUST = [[1, 1], [15, 16], [8, 9], [5, 6], [4, 5], [3, 4], [5, 7], [2, 3], [5, 8], [3, 5], [5, 9], [8, 15]];
  const hz = (n) => 440 * Math.pow(2, (n - 69) / 12), fold = (f, lo) => { while (f < lo) f *= 2; while (f >= lo * 2) f /= 2; return f; };
  const ratio = (d) => d > 0 && d % 12 === 0 ? [1, 2] : JUST[d % 12];      /* (brought into one octave) */

  function pick(notes) {                                  /* the notes that take the pens: [track, number], the lowest first, then the newest */
    pens.forEach((q, i) => { const x = notes[i]; q.of = x || null; if (x) { q.t = x[0]; q.n = x[1]; const [a, b] = ratio(q.n - notes[0][1]); q.r = b / a; } });
  }
  function choose() {                                     /* on a beat: of the notes still ringing, or struck since the last one */
    const M = Music, t = M.now(), all = [], since = 1.3 * 60 / M.bpm;
    for (let i = 0; i < 4; i++) for (const q of M.tracks[i].last) if (q.on || t - q.t < since) all.push([i, q.n, q.t]);
    if (!all.length) { pick([]); return; }
    const low = all.reduce((a, b) => b[1] < a[1] ? b : a), got = [low];
    for (const q of all.sort((a, b) => b[2] - a[2])) if (got.length < PENS && q[1] !== low[1] && !got.some((x) => (x[1] - q[1]) % 12 === 0 && (x[0] === q[0] || got.length > 1))) got.push(q);
    pick(got);
  }
  function alone(dt) {                                    /* nothing plays: two notes, an interval at a time; the keys come before it */
    idle -= dt; if (keys && Music.tracks.some((k, i) => i < 4 && k.held.size)) idle = Math.max(idle, 2);
    if (idle > 0) return;
    keys = false;
    pick([[1, 45], [idleAt & 1 ? 2 : 0, 45 + [12, 7, 5, 4, 9, 3][idleAt++ % 6]]]); idle = 3.4;
  }
  function write(live) {                               /* a slot of the tape */
    const c = slot & (SLOTS - 1), T = slot / HZ, base = fold(hz(pens[0].n), 110), hit = Math.max(0, Math.exp(-kick.age * 8.5) - .10) / .9, duck = 1 - Math.min(1, hit * 1.6) * .92; let some = 0;      /* (drawn between 110 and 220 turns a second, whatever the octave: a short note has its petals too; the kick ducks it) */
    pens.forEach((q, i) => {
      const lv = live ? Music.tracks[q.t].lv : .8 * (1 - Math.exp(-(3.4 - idle) * 5)), to = q.of ? BIG[i] * (.30 + .75 * lv) * (pens[1].of || i ? 1 : 1.35) : 0;
      q.a += (to - q.a) * (to > q.a ? .42 : .14); if (q.a < .01) q.a = 0;
      const f = base * q.r + (i === 1 ? -TWIST : TWIST); if (q.a) some |= 1 << i; row.set([q.a * duck, f * T % 1, f, q.t], i * 4);      /* (the turns counted from the tape's beginning: the same notes draw the same figure again) */
    });
    const f = base + 480 * Math.exp(-kick.age * 26), ka = (.4 + .6 * kick.v) * 6.2 * hit; kick.ph = (kick.ph + f / HZ) % 1; if (ka > .01) some |= 1 << PENS; row.set([ka, kick.ph, f, 4], PENS * 4); kick.age += 1 / HZ;
    row.set([noise[0], noise[1], noise[2], some], PENS * 4 + 4); noise[0] *= .915; noise[1] *= .80; noise[2] *= .90;
    gl.texSubImage2D(gl.TEXTURE_2D, 0, c, 0, 1, ROWS, gl.RGBA, gl.FLOAT, row); slot++;
  }
  function tell() {                                       /* the interval, and the notes of the pens */
    const on = pens.filter((q) => q.of), small = on.map((q) => ['S' + (q.t + 1), NAMES[q.n % 12] + (Math.floor(q.n / 12) - 1), hz(q.n).toFixed(1) + ' Hz']);
    const big = on.length > 1 ? ratio(on[1].n - on[0].n).join(':') : '1', s = big + JSON.stringify(small); if (!on.length || s === said || S.time - saidAt < .12) return; said = s; saidAt = S.time;
    g2.clearRect(0, 0, 1024, 512); g2.fillStyle = '#000'; g2.textBaseline = 'alphabetic'; g2.font = "700 150px 'Barlow Semi Condensed', 'Arial Narrow', sans-serif"; g2.fillText(big, 0, 128);
    g2.font = "600 46px 'Barlow Semi Condensed', 'Arial Narrow', sans-serif"; small.forEach((q, i) => { g2.fillText(q[0], 4, 212 + i * 58); g2.fillText(q[1], 92, 212 + i * 58); g2.fillText(q[2], 212, 212 + i * 58); });
    gl.activeTexture(gl.TEXTURE6); gl.bindTexture(gl.TEXTURE_2D, word); gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, true); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, cv); gl.generateMipmap(gl.TEXTURE_2D); gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, false); gl.activeTexture(gl.TEXTURE0);
  }
  function start() {
    gl = S.gl;
    P.sheet = S.P.scopeSheet = S.program(S.SKY_V, SHEET_F); P.dot = S.P.scopeDot = S.program(DOT_V, DOT_F); P.pen = S.P.scopePen = S.program(PEN_V, DOT_F); P.tick = S.P.scopeTick = S.program(TICK_V, TICK_F); P.word = S.P.scopeWord = S.program(WORD_V, WORD_F);
    const set = (min) => { for (const [k, v] of [[gl.TEXTURE_MIN_FILTER, min], [gl.TEXTURE_MAG_FILTER, min === gl.NEAREST ? min : gl.LINEAR], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, k, v); };
    tape = gl.createTexture(); gl.activeTexture(gl.TEXTURE5); gl.bindTexture(gl.TEXTURE_2D, tape); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.RGBA32F, SLOTS, ROWS); set(gl.NEAREST);
    cv = document.createElement('canvas'); cv.width = 1024; cv.height = 512; g2 = cv.getContext('2d'); word = gl.createTexture(); gl.activeTexture(gl.TEXTURE6); gl.bindTexture(gl.TEXTURE_2D, word); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, cv); set(gl.LINEAR_MIPMAP_LINEAR); gl.generateMipmap(gl.TEXTURE_2D); gl.activeTexture(gl.TEXTURE0);
    Promise.all([700, 600].map((w) => document.fonts.load(w + " 46px 'Barlow Semi Condensed'"))).then(() => { said = ''; }, () => {});      /* (written anew once the letters are there) */
  }
  function note(t, v) {
    if (t < 4) { if (!Music.playing) { keys = true; idle = 4; choose(); } else if (!pens[0].of) choose(); } else if (t === 4) { kick.v = v; kick.age = 0; kick.ph = 0; } else noise[t - 5] = Math.max(noise[t - 5], (t === 5 ? .95 : t === 6 ? .55 : .85) * (.3 + .7 * v));
  }
  /* where the camera looks from: round the point (0, up, z), so far off; how dark a dot is; the scale */
  const VIEWS = [
    { yaw: .72, pitch: .17, d: 17, z: 6, up: 0, roll: -.05, ink: .85, tail: 9, tick: 0 },     /* aslant */
    { yaw: .06, pitch: -.04, d: 12.5, z: 0, up: 0, roll: 0, ink: .80, tail: 1.5, tick: 0 },   /* the mouth: the figure as it is drawn */
    { yaw: 1.40, pitch: -.05, d: 23, z: 16, up: 0, roll: 0, ink: .95, tail: 12, tick: .6 },   /* the side */
    { yaw: 2.55, pitch: .06, d: 17, z: 5, up: 0, roll: -.04, ink: .85, tail: 4, tick: 0 },    /* from behind, over what is drawn already */
    { yaw: -.62, pitch: .28, d: 16, z: 6, up: 0, roll: -.10, ink: .85, tail: 9, tick: 0 }];
  const WHOLE = { yaw: 1.5708, pitch: 0, d: 42, z: 32, up: -.8, roll: 0, ink: 1, tail: 30, tick: 1 };
  function step(dt) {
    const M = Music, e = S.calm * S.calm * (3 - 2 * S.calm), s = S.time, soft = S.calmMotion ? 0 : 1, tall = S.canvas.clientWidth < S.canvas.clientHeight;
    if (!M.playing) alone(dt); else { const b = Math.floor(M.beat - M.one + .02); if (b !== beat || idle) choose(); beat = b; idle = 0; keys = false; }
    gl.activeTexture(gl.TEXTURE5); gl.bindTexture(gl.TEXTURE_2D, tape); over = Math.min(over + dt * HZ, 40); while (over >= 1) { write(M.playing || keys); over--; } gl.activeTexture(gl.TEXTURE0);
    dot[0] = dot[1] = 0; for (let i = 0; i <= PENS; i++) { const a = (row[i * 4 + 1] + row[i * 4 + 2] * over / HZ) * 2 * Math.PI; dot[0] += row[i * 4] * Math.cos(a); dot[1] += (i === 1 ? -1 : 1) * row[i * 4] * Math.sin(a); }
    const bar = Math.max(0, Math.floor((M.beat - M.one) / 4)), to = VIEWS[Math.floor(bar / 8) % VIEWS.length], far = M.playing ? e : 0;
    if (!view) view = { ...to };
    for (const k in to) { const want = mixf(to[k], WHOLE[k], far); let d = want - view[k]; if (k === 'yaw' && far < .01) d -= 2 * Math.PI * Math.round(d / 2 / Math.PI); view[k] += d * (1 - Math.exp(-dt * 1.7)); }
    const q = { ...view }, live = 1 - far, asp = S.canvas.clientWidth / S.canvas.clientHeight; q.d *= mixf(1, tall ? 1.05 : Math.max(1, 1.72 / asp), far); q.yaw += live * (.16 * Math.sin(s * .21)); q.pitch += live * .09 * Math.sin(s * .17 + 1); q.d -= .7 * S.kick * soft * live;
    if (tall) { q.roll += Math.PI / 2 * smooth(.6, 1.3, Math.abs(q.yaw)); q.d *= mixf(1.25, 1, smooth(.6, 1.3, Math.abs(q.yaw))); }
    cam.yaw = q.yaw; cam.pitch = q.pitch; cam.roll = q.roll + live * .05 * Math.sin(s * .13); cam.fov = .47;
    const a = Math.cos(q.pitch); cam.x = -Math.sin(q.yaw) * a * q.d; cam.y = q.up - Math.sin(q.pitch) * q.d; cam.z = q.z - Math.cos(q.yaw) * a * q.d; cam.ink = q.ink; cam.tick = q.tick; cam.tail = q.tail;
    tell(); return cam;
  }
  function smooth(a, b, x) { x = Math.min(1, Math.max(0, (x - a) / (b - a))); return x * x * (3 - 2 * x); }
  function draw() {
    gl.disable(gl.DEPTH_TEST); gl.depthMask(false); gl.bindVertexArray(S.V.none);
    gl.useProgram(P.sheet.p); gl.drawArrays(gl.TRIANGLES, 0, 3);
    gl.enable(gl.BLEND); gl.blendFunc(gl.ZERO, gl.ONE_MINUS_SRC_COLOR);      /* (ink: every dot takes its light off the paper) */
    const k = Math.pow(gl.drawingBufferHeight / 1440, .5), d = P.dot;
    if (cam.tick > .01) { gl.useProgram(P.tick.p); gl.uniform4f(P.tick.u.uLook, 0, cam.tick, 0, 0); gl.drawArrays(gl.LINES, 0, (SECS * 10 + 2) * 2); }
    gl.useProgram(d.p); S.bind(5, gl.TEXTURE_2D, tape); gl.uniform1i(d.u.uTape, 5); gl.uniform2i(d.u.uAt, slot - 1, Math.min(slot - first, SLOTS - 4)); gl.uniform1f(d.u.uAge, over / HZ); gl.uniform4f(d.u.uLook, cam.ink * k, 0, cam.tail, 0); gl.drawArrays(gl.POINTS, 0, N);
    gl.useProgram(P.pen.p); gl.uniform2f(P.pen.u.uPen, dot[0], dot[1]); gl.drawArrays(gl.POINTS, 0, 1);
    const w = gl.drawingBufferWidth, h = gl.drawingBufferHeight, m = Math.min(w * .62, h * .56), x = Math.max(w * .045, 18), y = h * .07;
    gl.useProgram(P.word.p); S.bind(6, gl.TEXTURE_2D, word); gl.uniform1i(P.word.u.uWord, 6); gl.uniform4f(P.word.u.uBox, x / w * 2 - 1, 1 - (y + m / 2) / h * 2, m / w * 2, m / h); gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4);
    gl.activeTexture(gl.TEXTURE0); gl.enable(gl.DEPTH_TEST);
  }
  S.scenes.push({ id: 'scope', paper: true, start, enter() { view = null; first = slot; idle = 0; keys = false; beat = null; pick([]); for (const q of pens) q.a = 0; }, step, note, draw });
})();
