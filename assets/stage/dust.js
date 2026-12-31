/* SPDX-License-Identifier: MPL-2.0 */
/* Coal dust: eight lumps of anthracite in the light of two lamps, and the dust round them, a couple of hundred thousand
 * grains the graphics card moves by itself (a transform feedback: the places of a frame are read by the next).
 *   every track   its lump: a note runs through its cracks from where the pitch is, throws the dust off it in its colour
 *   D1 kick       the big lump in the middle: a wave through all the dust
 *   D2 D3 D4      sparks off their lumps
 *   S1 S4         the air takes their colour
 *   S2 bass       turns the dust round the middle; rings on the dust that lies on the floor
 * Without a kick the dust settles into a terricon, the lumps on its slopes; the kick blows it up again. */
(function () {
  'use strict';
  const S = window.Stage, { rnd, mixf } = S;
  const N = 420000, FLOOR = -12;
  const COMMON = `
uniform vec4 uLump[8];
const float FLOOR = ${FLOOR}.;
const vec3 LA = vec3(-27., 25., -9.), LB = vec3(25., 27., 15.), CA = vec3(1., .80, .56), CB = vec3(.62, .74, 1.);
float cone(vec3 p, vec3 a, float w) { vec3 d = p - a; float l = length(d), c = dot(d / l, normalize(vec3(0., -3., 0.) - a)); return smoothstep(1. - w, 1. - w * .25, c) * 900. / (l * l + 300.); }
vec3 lamps(vec3 p) { return CA * cone(p, LA, .13) + CB * .55 * cone(p, LB, .10); }
vec3 glow(vec3 p) { vec3 c = vec3(0.); for (int t = 0; t < 8; t++) c += uHue[t].rgb * (uLv[t].y * .6 + uLv[t].x * .6) * exp(-max(length(p - uLump[t].xyz) - uLump[t].w, 0.) * .34); return c; }
float front(float d) { float s = 0.; for (int i = 0; i < 4; i++) { vec4 q = uNote[16 + i]; float x = (d - 5. - q.x * 62.) / (2.6 + q.x * 9.); s += q.y * exp(-x * x) * exp(-q.x * 2.3); } return s * uSize.w; }
`;
  /* where the grains go */
  const MOVE_V = COMMON + `layout(location = 0) in vec4 aP; layout(location = 1) in vec4 aV; uniform float uDt; out vec4 oP; out vec4 oV;
void main() {                           /* aP.w: the lump that lit it, and its own number; aV.w: its heat */
  vec3 p = aP.xyz, v = aV.xyz, r = h3(ivec3(gl_VertexID, 5, 9)); float t = floor(aP.w), heat = aV.w * exp(-uDt * 2.4), T = uTime.x, R = length(p.xz) + .01, l = length(p) + .01;
  vec3 f = 1.5 * vec3(sin(p.y * .16 + T * .21) + cos(p.z * .13 - T * .17), .6 * (sin(p.z * .17 - T * .19) + cos(p.x * .14 + T * .13)), sin(p.x * .15 + T * .16) + cos(p.y * .18 - T * .22));
  f += 1.1 * vec3(sin(p.z * .47 + T * .5) + .6 * sin(p.y * 1.1 - T), sin(p.x * .43 - T * .4) + .6 * sin(p.z * 1.2 + T), sin(p.y * .51 + T * .45) + .6 * sin(p.x * 1.15 + T * .8));
  f += vec3(-p.z, 0., p.x) / R * (1.3 + 13. * uSum.z) * smoothstep(55., 14., R);
  f += vec3(p.x / R, 0., p.z / R) * (5. + 25. * r.x - R) * 1.1; f.y += ((r.z - .42) * 23. * (1. - .5 * r.x) - p.y) * .8;      /* (each has its own place in the cloud) */ f.y += 1.1 * smoothstep(-6., -12., p.y);
  vec3 a = (f - v) * 1.7;
  for (int i = 0; i < 2; i++) { vec4 q = uNote[16 + i]; float x = (l - 4. - q.x * 62.) / (2.5 + q.x * 8.); a += (p / l + vec3(0., .25, 0.)) * q.y * exp(-x * x) * exp(-q.x * 2.4) * (38. + 90. * r.y * r.y) * uSize.w; }
  for (int i = 0; i < 8; i++) {
    vec3 d = p - uLump[i].xyz; float m = length(d) + .01, s = uLump[i].w; vec4 q = uNote[i * 4];
    a += d / m * 90. * smoothstep(s * 1.12, s * .7, m) * (1. - uTime.w);
    float k = q.y * exp(-q.x * 9.) * smoothstep(s * 1.5 + 4., s, m); a += (d / m + (r - .5) * 1.2) * k * (i < 4 ? 80. : 120.);
    if (k > .12 && r.x < .45) { t = float(i); heat = max(heat, q.y * (.6 + .4 * r.z)); }
  }
  /* a break: each grain to its own place on a terricon */
  float e = clamp(uTime.w * 1.5 - .5 * r.z, 0., 1.), rr = sqrt(r.x), an = r.y * 6.2831853, h = 1. - sqrt(rr * rr + .004) + .06;
  float gu = pow(1. - abs(2. * noise(vec2(cos(an), sin(an)) * 5.6 + 40. + rr * 1.2) - 1.), 3.) * smoothstep(.05, .35, rr);
  vec3 goal = vec3(cos(an) * rr * 31., FLOOR + 25. * h - 2.6 * gu - .8 * r.z * r.z, sin(an) * rr * 31.);
  a = mix(a, (goal - p) * 7. - v * 4.4, e * e);
  v += a * uDt; v *= min(1., 60. / (length(v) + .01)); p += v * uDt; if (p.y < FLOOR) { p.y = FLOOR; v.y = abs(v.y) * .2; v.xz *= .9; }
  if (length(p) > 90.) { p = vec3(cos(an) * 24., (r.z - .5) * 20., sin(an) * 24.); v = vec3(0.); }
  oP = vec4(p, t + fract(aP.w)); oV = vec4(v, heat); gl_Position = vec4(0.);
}`;
  const MOVE_F = `out vec4 o; void main() { o = vec4(0.); }`;
  const GRAIN_V = COMMON + `layout(location = 0) in vec4 aP; layout(location = 1) in vec4 aV; out vec4 vC;
void main() {
  vec3 p = aP.xyz, to = p - uCam.xyz; float w = dot(to, uF.xyz), sd = fract(aP.w); gl_Position = project(p); gl_PointSize = 0.; vC = vec4(0.);
  if (w < 1.5) { gl_Position = vec4(2., 2., 2., 1.); return; }
  float still = uTime.w * uTime.w, big = (.021 + .085 * pow(fract(sd * 91.), 10.)) * (1. + .55 * still), px = big / (w * uSize.z), blur = max(0., 13. - w) * .002 / (w * uSize.z) , s = max(px + blur, .75);
  vec3 lit = (CA * cone(p, LA, .24) + CB * .6 * cone(p, LB, .20)) * 1.25 * (.55 + .9 * step(.93, fract(sd * 57.))) + glow(p) * .42 + vec3(1., .40, .11) * front(length(p)) * .34 + vec3(.010, .013, .022);
  float R = length(p.xz) + .01, h = noise(p.xz * .55) * .6 + noise(p.xz * 1.7) * .4;     /* (lying in a heap: its slope to the lamps, darker and lighter patches) */
  vec3 n = normalize(vec3(p.x / R * .8 + noise(p.xz * .8 + 9.) - .5, .62, p.z / R * .8 + noise(p.xz * .8 + 29.) - .5)); vec3 slope = CA * cone(p, LA, .13) * max(dot(n, normalize(LA - p)), 0.) + CB * .55 * cone(p, LB, .10) * max(dot(n, normalize(LB - p)), 0.);
  lit = mix(lit, slope * .95 * (.30 + 1.3 * h) + glow(p) * .5 + vec3(.034, .038, .052) * (.5 + h), still);
  vec3 c = mix(vec3(.035, .032, .032), vec3(.30, .26, .23), step(.36 - .12 * still, fract(sd * 31.))) * lit + uHue[int(aP.w)].rgb * aV.w * aV.w * aV.w * step(.62, fract(sd * 13.)) * .9;     /* (half of them black) */
  float k = min(px * px / (s * s), 1.) * exp(-w * .006) * smoothstep(1.5, 5., w); vC = vec4(c * k, k * .92); gl_PointSize = min(s * 2., 40.);
}`;
  const GRAIN_F = `in vec4 vC; out vec4 o; void main() { vec2 p = gl_PointCoord * 2. - 1.; o = vC * smoothstep(1., .45, dot(p, p)); }`;
  /* the room: the dark, the two beams in the dust, the floor of dust */
  const ROOM_F = COMMON + `in vec3 vD; out vec4 o;
vec3 beam(vec3 d, vec3 a, float far, vec3 col, float w) {     /* a lamp's beam along the look: where the look passes it nearest */
  vec3 ax = normalize(vec3(0., -3., 0.) - a), q = uCam.xyz - a; float b = dot(d, ax), den = max(1. - b * b, .02), s = clamp((dot(q, d) * -b + dot(q, ax)) / den, .5, 90.), t = clamp(dot(a + ax * s - uCam.xyz, d), 0., far);
  vec3 p = uCam.xyz + d * t, m = p - a; s = max(dot(m, ax), .0); float r = length(m - ax * s), W = 1.2 + s * w; return col * exp(-r * r / (W * W)) * (.05 + 2.2 / (s + 9.)) * (.5 + .8 * noise(p * .13 + vec3(0., uTime.x * .1, uTime.x * .07))) * step(.01, s);
}
void main() {
  vec3 d = normalize(vD); float far = d.y < -.001 ? (FLOOR - .15 - uCam.y) / d.y : 1e4; vec3 air = vec3(.0030, .0034, .0052) + uHue[0].rgb * uLv[0].y * .007 + uHue[3].rgb * uLv[3].y * .007 + vec3(1., .36, .10) * uTime.z * .004 * uSize.w, c = air * (.7 + .8 * noise(d * 3. + uTime.x * .03));
  if (far < 400.) {
    vec3 p = uCam.xyz + d * far; float R = length(p.xz), g = noise(p.xz * 1.9) * .5 + noise(p.xz * 6.1) * .5, b = 0.;
    for (int i = 0; i < 4; i++) { vec4 q = uNote[4 + i]; float x = R - 3. - q.x * 34.; b += cos(x * 1.3) * exp(-x * x / (20. + q.x * 70.)) * q.y * exp(-q.x * 1.2); }
    vec3 n = normalize(vec3((noise(p.xz * .7) - .5) * .8 + (noise(p.xz * 2.6) - .5) * .7, 1., (noise(p.xz * .7 + 30.) - .5) * .8 + (noise(p.xz * 2.6 + 30.) - .5) * .7) - vec3(p.x, 0., p.z) / (R + .1) * b * .8);
    vec3 al = vec3(.040, .037, .036) * (.5 + g), k = al * (CA * cone(p, LA, .13) * max(dot(n, normalize(LA - p)), 0.) + CB * .55 * cone(p, LB, .10) * max(dot(n, normalize(LB - p)), 0.)) * 2.2;
    k += (al * 2.2 + .002) * glow(p) + vec3(1., .40, .11) * front(R) * (al * 1.3 + .002) + uHue[1].rgb * max(b, 0.) * .025;
    c = mix(k, air, 1. - exp(-pow(far * .0135, 1.8)));
  }
  c += beam(d, LA, far, CA, .20) * .30 + beam(d, LB, far, CB, .17) * .17;
  o = vec4(c, 1.);
}`;
  /* anthracite: flat faces like glass, its cracks */
  const COAL_V = COMMON + `layout(location = 0) in vec3 aP; layout(location = 1) in vec3 aN; layout(location = 2) in float aE; uniform mat3 uTurn; uniform int uT; out vec3 vP, vN, vL; out float vE;
void main() { vec3 p = aP * uLump[uT].w * (1. + .05 * uLv[uT].z); vL = aP; vN = uTurn * aN; vP = uLump[uT].xyz + uTurn * p; vE = aE; gl_Position = project(vP); }`;
  const COAL_F = COMMON + `in vec3 vP, vN, vL; in float vE; out vec4 o; uniform int uT;
vec3 soft(vec3 r, vec3 p, vec3 L, vec3 c) { float d = max(dot(r, normalize(L - p)), 0.); return c * (pow(d, 120.) * 3.4 + pow(d, 14.) * .40 + pow(d, 3.) * .030); }
void main() {
  vec3 to = vP - uCam.xyz, v = normalize(to), n0 = normalize(vN), q = vL * 5. + float(uT) * 9.; float l = length(to);
  /* a shell-like break: fine rings on each face, chips, scratches of dust */
  float sh = noise(q * .9 + 3.), rg = sin(length(vL - n0.yzx * .9) * 34. + sh * 9.), chip = noise(q * 2.7), fine = noise(q * 9.3);
  vec3 n = normalize(n0 + (vec3(sh, noise(q * .9 + 21.), noise(q * .9 + 47.)) - .5) * .55 + (vec3(chip, noise(q * 2.7 + 21.), noise(q * 2.7 + 47.)) - .5) * .60 * smoothstep(.30, .7, sh) + (vec3(fine, noise(q * 9.3 + 21.), noise(q * 9.3 + 47.)) - .5) * .30 + n0.zxy * rg * .035);
  vec3 r = reflect(v, n); float fr = .055 + .945 * pow(1. - max(dot(-v, n), 0.), 5.);
  vec3 env = soft(r, vP, LA, CA * 1.5) + soft(r, vP, LB, CB) + vec3(.010, .012, .018) * (1.2 + r.y) + vec3(1., .40, .11) * uTime.z * uSize.w * pow(max(dot(r, normalize(-vP + .01)), 0.), 6.) * step(.5, float(uT != 4)) * .9;
  for (int i = 0; i < 8; i++) if (i != uT) env += uHue[i].rgb * (uLv[i].x + uLv[i].y) * pow(max(dot(r, normalize(uLump[i].xyz - vP)), 0.), 24.) * .30;
  float du = smoothstep(.45, .85, noise(q * .7 + 11.) * .6 + fine * .4) * smoothstep(-.2, .8, n.y);      /* dust lying on it */
  vec3 al = mix(vec3(.010, .010, .012), vec3(.085, .078, .074), du), li = CA * cone(vP, LA, .13) * max(dot(n, normalize(LA - vP)), 0.) + CB * .55 * cone(vP, LB, .10) * max(dot(n, normalize(LB - vP)), 0.);
  vec3 c = al * (li * 2.0 + glow(vP) * .25 + .012) + env * (fr + .05) * (1. - du * .85) * (.75 + .5 * chip);
  /* its cracks: along the breaks, and through the faces */
  float ed = vE + (chip - .5) * .07 + (fine - .5) * .03, w1 = 1. - abs(2. * noise(vL * 3.1 + float(uT) * 5.) - 1.), w2 = 1. - abs(2. * noise(vL * 7.3 + 9.) - 1.);
  float torn = smoothstep(.50, .72, noise(vL * 2.3 + float(uT) * 3.)), cr = (smoothstep(.030, .0, ed) * .28 + smoothstep(.958, .998, w1)) * torn + smoothstep(.965, 1., w2) * .5 * smoothstep(.42, .7, sh), e = 0.;
  for (int i = 0; i < 4; i++) { vec4 m = uNote[uT * 4 + i]; float x = uT < 4 ? (abs(vL.y - mix(-.8, .8, m.z)) - m.x * 1.9) / (.22 + m.x * .6) : 0.; e += m.y * exp(-x * x) * exp(-m.x * (uT < 4 ? 1.4 : 4.)); }
  vec3 hue = uHue[uT].rgb; hue = mix(vec3(dot(hue, vec3(.3, .5, .2))), hue, 1.12); float em = .5 + .5 * noise(vL * 6. + uTime.x * .5), x = cr * (e * 2.6 + uLv[uT].y * .45 + .010) * em * (.4 + 1.2 * fine);
  c += hue * .95 * (1. - exp(-x * 1.0)) + hue * al * e * 1.2;
  c += vec3(1., .40, .11) * front(length(vP)) * (al * 1.4 + fr * .3) * step(.5, float(uT != 4));
  vec3 air = vec3(.0030, .0034, .0052); o = vec4(mix(c, air, 1. - exp(-pow(l * .009, 2.))), 1.);
}`;

  let gl, P = {}, V = {}, B = [], F = [], side = 0, lastBeat = null, turn = .6, dt1 = .016;
  const cam = { x: 0, y: 0, z: 0, org: 0, yaw: 0, pitch: 0, roll: 0, fov: .47 }, lump = new Float32Array(32);
  const RINGED = [0, 5, 1, 6, 2, 7, 3], SIZE = [4.1, 4.5, 3.6, 4.2, 6.0, 3.5, 2.9, 3.1];    /* round the big one: a synth, a drum, by turns */

  /* a lump: a few blocks run together, each cut out of the rock by planes */
  function coal(seed) {
    const o = [], sub = (a, b) => a.map((v, i) => v - b[i]), dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], unit = (a) => { const l = Math.hypot(...a) || 1; return a.map((v) => v / l); };
    let k = seed * 1000; const R = () => rnd(++k * 7 + 3);
    for (let b = 0; b < 9; b++) {
      const m = b ? unit([R() - .5, R() - .5, R() - .5]).map((v) => v * (.30 + .34 * R())) : [0, 0, 0], s = b ? .30 + .26 * R() : .74, cut = [], K = b ? 13 : 30;
      for (let i = 0; i < K; i++) { const y = 1 - 2 * (i + .5) / K, a = i * 2.39996 + seed + b, q = Math.sqrt(1 - y * y); cut.push([unit([Math.cos(a) * q + (R() - .5) * .7, y + (R() - .5) * .7, Math.sin(a) * q + (R() - .5) * .7]), s * (.80 + .24 * R())]); }
      for (const [n, d] of cut) {
        const u = unit(cross(n, Math.abs(n[1]) > .9 ? [1, 0, 0] : [0, 1, 0])), w = cross(n, u);
        let f = [[-3, -3], [3, -3], [3, 3], [-3, 3]].map(([i, j]) => n.map((v, q) => v * d + u[q] * i + w[q] * j));
        for (const [n2, d2] of cut) {
          if (n2 === n) continue; const g = [];
          for (let i = 0; i < f.length; i++) { const p = f[i], q = f[(i + 1) % f.length], a = dot(p, n2) - d2, c = dot(q, n2) - d2; if (a <= 0) g.push(p); if (a * c < 0) g.push(p.map((v, j) => v + (q[j] - v) * a / (a - c))); }
          f = g; if (f.length < 3) break;
        }
        if (f.length < 3) continue;
        const c = f.reduce((a, p) => a.map((v, i) => v + p[i] / f.length), [0, 0, 0]);
        for (let i = 0; i < f.length; i++) { const p = f[i], q = f[(i + 1) % f.length], e = unit(sub(q, p)), h = Math.hypot(...cross(sub(c, p), e)); for (const [v, x] of [[c, h], [p, 0], [q, 0]]) o.push(...v.map((y, j) => y + m[j]), ...n, x); }
      }
    }
    return new Float32Array(o);
  }
  function start() {
    gl = S.gl;
    P.move = S.P.move = S.program(MOVE_V, MOVE_F, ['oP', 'oV']); P.grain = S.P.grain = S.program(GRAIN_V, GRAIN_F); P.room = S.P.room = S.program(S.SKY_V, ROOM_F); P.coal = S.P.coal = S.program(COAL_V, COAL_F);
    const a = new Float32Array(N * 4), b = new Float32Array(N * 4);
    for (let i = 0; i < N; i++) { const q = 6 + 30 * Math.sqrt(Math.random()), w = Math.random() * 6.283; a.set([Math.cos(w) * q, FLOOR + 26 * Math.random(), Math.sin(w) * q, Math.floor(Math.random() * 8) + .001 + .997 * Math.random()], i * 4); }
    for (let i = 0; i < 2; i++) {                          /* the grains twice: read from one, written to the other */
      const p = S.buffer(a, gl.DYNAMIC_COPY), v = S.buffer(b, gl.DYNAMIC_COPY), x = gl.createVertexArray(); gl.bindVertexArray(x);
      gl.bindBuffer(gl.ARRAY_BUFFER, p); S.attr(0, 4, 4, 0); gl.bindBuffer(gl.ARRAY_BUFFER, v); S.attr(1, 4, 4, 0); gl.bindVertexArray(null); gl.bindBuffer(gl.ARRAY_BUFFER, null);
      const f = gl.createTransformFeedback(); gl.bindTransformFeedback(gl.TRANSFORM_FEEDBACK, f); gl.bindBufferBase(gl.TRANSFORM_FEEDBACK_BUFFER, 0, p); gl.bindBufferBase(gl.TRANSFORM_FEEDBACK_BUFFER, 1, v); gl.bindTransformFeedback(gl.TRANSFORM_FEEDBACK, null);
      B.push(x); F.push(f);
    }
    gl.bindBufferBase(gl.TRANSFORM_FEEDBACK_BUFFER, 0, null); gl.bindBufferBase(gl.TRANSFORM_FEEDBACK_BUFFER, 1, null);
    V.coal = []; for (let i = 0; i < 8; i++) { const d = coal(i + 1), v = gl.createVertexArray(); gl.bindVertexArray(v); S.buffer(d); S.attr(0, 3, 7, 0); S.attr(1, 3, 7, 3); S.attr(2, 1, 7, 6); V.coal.push({ v, n: d.length / 7 }); }
    gl.bindVertexArray(null);
  }
  function note(t, v) {
    if (t < 5) return;
    const at = S.time, c = S.HL[t], R = Math.random, q = lump.subarray(t * 4, t * 4 + 4), n = Math.round((t === 5 ? 90 : t === 6 ? 30 : 46) * (.35 + .65 * v));
    for (let i = 0; i < n; i++) { const y = 2 * R() - 1, a = R() * 6.283, k = Math.sqrt(1 - y * y), d = [Math.cos(a) * k, y, Math.sin(a) * k], s = (t === 5 ? 17 : 11) * (.35 + .65 * R()); S.spark(d.map((x, j) => q[j] + x * q[3] * .8), [d[0] * s, d[1] * s + 4, d[2] * s], .5 + .9 * R(), c.map((x, j) => (x + .05) * (3 + 6 * v) + [1.2, .5, .15][j]), .04 + .10 * R() * R(), at); }
  }
  function step(dt) {
    const M = Music, go = lastBeat === null ? 0 : Math.max(0, Math.min(8, M.beat - lastBeat)), e = S.calm * S.calm * (3 - 2 * S.calm), s = S.time, soft = S.calmMotion ? 0 : 1; lastBeat = M.beat; dt1 = Math.min(dt, .033);
    turn += go * 2 * Math.PI / 144;
    for (let i = 0; i < 8; i++) {                          /* where the lumps are; in a break on the terricon's slopes */
      const j = RINGED.indexOf(i), a = j * 2 * Math.PI / 7 + s * .021, r = j < 0 ? 0 : 17.5 + 2 * Math.sin(i * 2.1);
      lump.set([Math.cos(a) * r, j < 0 ? mixf(.4 * Math.sin(s * .5), 3, e) : mixf(3.2 * Math.sin(i * 1.9 + 1) + .7 * Math.sin(s * .4 + i), FLOOR + 25 * (1.06 - r / 31) - .5, e), Math.sin(a) * r, SIZE[i]], i * 4);
    }
    const d = mixf(37, 56, e) - 1.2 * S.kick * soft, h = mixf(5 + 3.5 * Math.sin(s * .11), 13, e), look = mixf(-.5, -1.5, e);
    cam.x = -Math.sin(turn) * d; cam.z = -Math.cos(turn) * d; cam.y = h; cam.yaw = turn + .05 * Math.sin(s * .13); cam.pitch = Math.atan2(look - h, d); cam.roll = .03 * Math.sin(s * .17); cam.fov = .47;
    return cam;
  }
  function draw() {
    const m = P.move, g = P.grain, c = P.coal;            /* the grains' next places */
    gl.useProgram(m.p); gl.uniform4fv(m.u.uLump, lump); gl.uniform1f(m.u.uDt, dt1); gl.bindVertexArray(B[side]); gl.bindTransformFeedback(gl.TRANSFORM_FEEDBACK, F[1 - side]);
    gl.enable(gl.RASTERIZER_DISCARD); gl.beginTransformFeedback(gl.POINTS); gl.drawArrays(gl.POINTS, 0, N); gl.endTransformFeedback(); gl.disable(gl.RASTERIZER_DISCARD); gl.bindTransformFeedback(gl.TRANSFORM_FEEDBACK, null); side = 1 - side;
    gl.depthMask(false); gl.useProgram(P.room.p); gl.uniform4fv(P.room.u.uLump, lump); gl.bindVertexArray(S.V.none); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.depthMask(true);
    gl.useProgram(c.p); gl.uniform4fv(c.u.uLump, lump);
    for (let i = 0; i < 8; i++) {
      const s = S.time * (.05 + .02 * (i % 3)) + i, a = Math.cos(s), b = Math.sin(s), t = .5 * Math.sin(s * .7 + i), x = Math.cos(t), y = Math.sin(t);
      gl.uniformMatrix3fv(c.u.uTurn, false, [a, 0, -b, b * y, x, a * y, b * x, -y, a * x]); gl.uniform1i(c.u.uT, i); gl.bindVertexArray(V.coal[i].v); gl.drawArrays(gl.TRIANGLES, 0, V.coal[i].n);
    }
    gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE_MINUS_SRC_ALPHA); gl.depthMask(false);
    gl.useProgram(g.p); gl.uniform4fv(g.u.uLump, lump); gl.bindVertexArray(B[side]); gl.drawArrays(gl.POINTS, 0, N);
    S.lights(true); S.drawSparks([0, -5, 0], FLOOR);
  }
  S.scenes.push({ id: 'dust', start, enter() { lastBeat = null; }, step, note, draw });
})();
