/* SPDX-License-Identifier: MPL-2.0 */
/* The fern: what the coal was. A ball of fern crowns hangs in the dark, drawn in thin lines, some four hundred thousand of them;
 * every crown is a track's, its fronds wound up into fiddleheads.
 *   every track   its crowns unroll while it sounds; a note runs along their fronds as light, from the root to the tips
 *   D1 kick       a lamp in the middle of the ball, its light going out through the leaves; the ball breathes
 *   D2 D3 D4      spores off the tips
 *   S1 S4         the air takes their colour
 *   S2 bass       turns the ball
 * Without a kick the fronds wind up again and the camera comes near; the kick opens them. */
(function () {
  'use strict';
  const S = window.Stage, { rnd, mixf } = S;
  const CROWNS = 40, EACH = 7, LONG = 6.4, CORE = 3.2, SPORES = 2600, CS = 96, CO = 64;
  const COMMON = `
const vec3 KEY = normalize(vec3(-.62, .66, -.42)), RIM = normalize(vec3(.70, .10, .70));
vec3 airOf() { return vec3(.0022, .0027, .0040) + uHue[0].rgb * uLv[0].y * .008 + uHue[3].rgb * uLv[3].y * .008 + vec3(1., .40, .11) * uTime.z * uSize.w * .003; }
float front(float r) {                  /* the kicks' light, going out from the middle */
  float s = 0.; for (int i = 0; i < 4; i++) { vec4 q = uNote[16 + i]; float x = (r - 1. - q.x * 38.) / (1.2 + q.x * 4.); s += q.y * exp(-x * x) * exp(-q.x * 5.); } return s * uSize.w;
}
`;
  /* aF: along the frond, along a leaflet (its sign the side), along a lobe of it (its sign too), a number of its own.
   * iA: the crown's way out, its track; iB: the frond's way round the crown, a number of its own */
  const LEAF_V = COMMON + `layout(location = 0) in vec4 aF; layout(location = 1) in vec4 iA; layout(location = 2) in vec4 iB; uniform sampler2D uCurl; uniform mat3 uTurn; out vec3 vC;
void main() {
  int t = int(iA.w); vec3 A = iA.xyz, E = iB.xyz, B = cross(A, E); float s = aF.x, u = abs(aF.y), sd = sign(aF.y), v = abs(aF.z), sv = sign(aF.z), own = iB.w;
  /* how far it is unrolled: with its track, a little with every kick; wound up in a break */
  float o = mix(.60, .16, uTime.w) + .46 * smoothstep(0., .55, uLv[t].y) + .10 * uLv[t].z + .05 * uTime.z * uSize.w; o = clamp(o + .16 * (own - .5) + .02 * sin(uTime.x * .7 + own * 40.), .04, 1.);
  vec4 k = textureLod(uCurl, vec2((s * ${CS - 1}. + .5) / ${CS}., (o * ${CO - 1}. + .5) / ${CO}.), 0.); float th = k.z, un = k.w;       /* where the stalk is, which way it goes, how unrolled here */
  vec3 T = A * cos(th) + E * sin(th), N = E * cos(th) - A * sin(th); float big = ${LONG.toFixed(2)} * (.78 + .44 * fract(own * 7.3));
  /* the notes, from the root to the tips */
  float e = 0.; for (int i = 0; i < 4; i++) { vec4 q = uNote[t * 4 + i]; float x = (s + u * .12 - q.x * (t < 4 ? 1.7 : 2.8)) / (.06 + q.x * .16); e += q.y * exp(-x * x) * exp(-q.x * (t < 4 ? 1.6 : 3.0)); }
  float pro = pow(clamp(s * 5.5, 0., 1.), .8) * pow(1. - s, .72) * step(.055, s), L = big * .34 * pro * (.085 + .915 * un);      /* a frond's shape: broad low down, a long tip */
  vec3 d = normalize(B * sd + T * (.42 + .5 * u) + N * (.22 * un - .35 * (1. - un)) + N * .10 * sin(own * 60. + s * 30.));
  vec3 p = A * ${CORE.toFixed(2)} + E * .32 + (A * k.x + E * k.y) * big + d * L * u - N * L * u * u * .22;
  float l = big * .0200 * (.25 + .75 * un) * smoothstep(0., .25, L) * (1. - .72 * u * u) * (.75 + .5 * aF.w) * step(.001, v); vec3 lo = normalize(T * sv * .8 + d * (.75 + .5 * aF.w) - N * .18); p += lo * l * v - N * l * v * v * .3;
  p += N * e * .22 * sin(s * 9. - uTime.x * 5.) * uSize.w; p *= 1. + .035 * uTime.z * uSize.w;
  float r = length(p); vec3 q = uTurn * p, n = uTurn * normalize(N + T * sv * .5 * v + B * sd * .25), to = q - uCam.xyz; float w = dot(to, uF.xyz); vec3 V = normalize(to);
  /* the light: a lamp from the left, a pale one from behind, the kick from the middle; the inside of the ball is dark */
  float dif = abs(dot(n, KEY)) * .75 + .25, side = smoothstep(-.5, .9, dot(q / max(r, .1), KEY)), in1 = smoothstep(2.2, 8.8, r), back = pow(1. - abs(dot(n, V)), 2.) * smoothstep(-.2, .9, dot(q / max(r, .1), RIM));
  vec3 hue = uHue[t].rgb; hue = mix(vec3(dot(hue, vec3(.3, .5, .2))), hue, 1.08);
  vec3 al = mix(vec3(.10, .130, .080), vec3(.31, .345, .235), aF.w * .55 + .45 * v); al = mix(al, vec3(.30, .16, .07), smoothstep(.02, .0, u) * .85 + .35 * step(.86, fract(own * 13.)));      /* (moss, rust along the stalks, some leaves dry) */
  al = mix(al, dot(al, vec3(.4)) * (hue + .12) * 2.2, .12);
  vec3 c = al * (vec3(1., .88, .70) * dif * (.10 + 1.05 * side) + vec3(.45, .58, .85) * back * .8 + vec3(.035, .045, .06)) * (.10 + .90 * in1) * (.80 + .20 * un) * (1. + .6 * uTime.w);
  c += al * vec3(1., .46, .13) * front(r) * 1.5 * (.35 + .65 * un) + hue * al * uLv[t].y * .10;
  float tip = smoothstep(.0, 1., max(u, v)), x = e * (.22 + .9 * tip * tip) * (.35 + .65 * aF.w); c += hue * .62 * (1. - exp(-x * 1.2)) * (.25 + .75 * in1) * mix(1., .25, clamp((w - length(uCam.xyz) + 6.) / 14., 0., 1.));
  c += hue * step(.93, aF.w) * step(.99, v) * uLv[6].x * .7;             /* (the hats at the tips of a few lobes) */
  float far = smoothstep(-7.5, 8.5, w - dot(-uCam.xyz, uF.xyz)); vC = mix(c * mix(1.25, .20, far), airOf(), far * .5); gl_Position = project(q);
}`;
  const LEAF_F = `in vec3 vC; out vec4 o; void main() { o = vec4(max(vC, 0.), 1.); }`;
  /* the dark round it */
  const ROOM_F = COMMON + `in vec3 vD; out vec4 o;
void main() { vec3 d = normalize(vD); float c = dot(d, normalize(-uCam.xyz)); vec3 a = airOf(); o = vec4(a * (.35 + 2.6 * pow(max(c, 0.), 18.) * (.6 + .8 * noise(d * 5. + uTime.x * .04))), 1.); }`;
  /* the lamp in the middle: seen where no leaf is before it */
  const CORE_V = COMMON + `out vec3 vC; void main() { gl_Position = project(vec3(0.)); float w = dot(-uCam.xyz, uF.xyz); gl_PointSize = min(2.6 / (w * uSize.z), 400.); vC = LAMP * vec3(1., .9, 1.6) * (.05 * (1. - uTime.w) + .8 * uTime.z * uSize.w); }`;
  /* spores: they hang round the ball, the kick pushes them out */
  const SPORE_V = COMMON + `layout(location = 0) in vec4 aL; uniform mat3 uTurn; out vec3 vC;
void main() {
  float r = 8. + 11. * aL.w * aL.w + .8 * sin(uTime.x * (.2 + .3 * aL.w) + aL.w * 50.); for (int i = 0; i < 3; i++) { vec4 q = uNote[16 + i]; float x = (r - 3. - q.x * 26.) / (2. + q.x * 6.); r += 1.3 * q.y * exp(-x * x) * exp(-q.x * 1.8) * uSize.w; }
  r *= mix(1., .74, uTime.w * uTime.w); float a = uTime.x * .05 * (aL.w - .3), c = cos(a), s = sin(a); vec3 g = uTurn * aL.xyz; vec3 p = vec3(g.x * c - g.z * s, g.y, g.x * s + g.z * c) * r;
  float w = dot(p - uCam.xyz, uF.xyz), px = (.018 + .05 * pow(fract(aL.w * 91.), 8.)) / (max(w, .5) * uSize.z); int t = int(fract(aL.w * 17.) * 8.);
  vC = (vec3(.62, .66, .48) * (.10 + .40 * smoothstep(-.5, .9, dot(p / r, KEY))) + vec3(1., .52, .17) * front(r) * 1.6 + uHue[t].rgb * uLv[t].x * 1.3) * min(px * px * .8, 1.) * smoothstep(1., 4., w); gl_Position = project(p); gl_PointSize = w < .5 ? 0. : clamp(px * 2., 1.7, 30.);
}`;

  let gl, P = {}, V = {}, curl, turn = 0, spin = 0, lastBeat = null; const M3 = new Float32Array(9), tips = [];
  const cam = { x: 0, y: 0, z: 0, org: 0, yaw: 0, pitch: 0, roll: 0, fov: .47 };

  /* a frond's stalk at every step of its unrolling: it goes straight from the root, then winds into a coil, tighter to the tip */
  function curls() {
    const d = new Float32Array(CS * CO * 4), sub = 6;
    for (let j = 0; j < CO; j++) {
      const o = j / (CO - 1), f = -.10 + 1.22 * o; let x = 0, y = 0, th = mixf(.10, .62, o);
      for (let i = 0; i < CS; i++) {
        const c = (s) => { const q = Math.min(1, Math.max(0, (s - f + .06) / .22)); return q * q * (3 - 2 * q); }, s0 = i / (CS - 1), g = Math.min(1, Math.max(0, (f + .10 - s0) / .36));
        d.set([x, y, th, g * g * (3 - 2 * g)], (j * CS + i) * 4);
        for (let q = 0; q < sub; q++) { const s = (i + q / sub) / (CS - 1), h = 1 / (CS - 1) / sub, w = c(s); th += h * ((1 - w) * 1.9 * s * o - w * 15 * (1 + 2.3 * Math.max(0, s - f))); x += Math.cos(th) * h; y += Math.sin(th) * h; }
      }
    }
    curl = gl.createTexture(); gl.activeTexture(gl.TEXTURE4); gl.bindTexture(gl.TEXTURE_2D, curl); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA16F, CS, CO, 0, gl.RGBA, gl.FLOAT, d);
    for (const [k, v] of [[gl.TEXTURE_MIN_FILTER, gl.LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, k, v);
    gl.activeTexture(gl.TEXTURE0);
  }
  function frond() {                                      /* in lines: the stalk, its leaflets, the lobes on them */
    const o = [], line = (a, b) => o.push(...a, ...b); let k = 1; const PAIRS = 30, LOBES = 17;
    for (let i = 0; i < 70; i++) line([i / 70, 0, 0, .3], [(i + 1) / 70, 0, 0, .3]);
    for (let i = 0; i < PAIRS; i++) for (const sd of [-1, 1]) {
      const s = .06 + .925 * Math.pow((i + (sd > 0 ? .25 : 0)) / PAIRS, .92), n = Math.max(3, Math.round(LOBES * (1 - .55 * i / PAIRS))), r = rnd(++k);
      for (let j = 0; j < 5; j++) line([s, sd * Math.max(j / 5, 1e-4), 0, r], [s, sd * (j + 1) / 5, 0, r]);
      for (let j = 0; j < n; j++) for (const sv of [-1, 1]) { const q = rnd(++k), u = sd * (.08 + .89 * (j + (sv > 0 ? .4 : 0) + .7 * (rnd(++k) - .5)) / n); line([s, u, sv * .002, q], [s, u, sv, q]); }
    }
    return new Float32Array(o);
  }
  function start() {
    gl = S.gl;
    P.leaf = S.P.leaf = S.program(LEAF_V, LEAF_F); P.room = S.P.fernRoom = S.program(S.SKY_V, ROOM_F); P.core = S.P.fernCore = S.program(CORE_V, S.POINT_F); P.spore = S.P.spore = S.program(SPORE_V, S.POINT_F);
    curls();
    const f = frond(), I = [], cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], unit = (a) => { const l = Math.hypot(...a) || 1; return a.map((v) => v / l); };
    for (let i = 0; i < CROWNS; i++) {                    /* the crowns at the golden angle, their tracks in turn */
      const y = 1 - 2 * (i + .5) / CROWNS, a = i * 2.39996, q = Math.sqrt(1 - y * y), A = [Math.cos(a) * q, y, Math.sin(a) * q], X = unit(cross(A, Math.abs(y) > .9 ? [1, 0, 0] : [0, 1, 0])), Y = cross(A, X), t = S.RING[i % 8];
      tips.push([t, A]);
      for (let j = 0; j < EACH; j++) { const b = (j + .5 * rnd(i * 31 + j)) * 2 * Math.PI / EACH + i, c = Math.cos(b), s = Math.sin(b); I.push(...A, t, ...X.map((v, k) => v * c + Y[k] * s), rnd(i * 97 + j * 7 + 5)); }
    }
    V.leaf = gl.createVertexArray(); gl.bindVertexArray(V.leaf); S.buffer(f); S.attr(0, 4, 4, 0); S.buffer(new Float32Array(I)); S.attr(1, 4, 8, 0, 1); S.attr(2, 4, 8, 4, 1); V.leafN = f.length / 4;
    const L = []; for (let i = 0; i < SPORES; i++) { const y = 2 * rnd(i * 5 + 1) - 1, a = rnd(i * 5 + 2) * 6.283, q = Math.sqrt(1 - y * y); L.push(Math.cos(a) * q, y, Math.sin(a) * q, rnd(i * 5 + 3)); }
    V.spore = gl.createVertexArray(); gl.bindVertexArray(V.spore); S.buffer(new Float32Array(L)); S.attr(0, 4, 4, 0); gl.bindVertexArray(null);
  }
  function note(t, v) {
    if (t < 5) return;
    const at = S.time, c = S.HL[t], R = Math.random, on = tips.filter((q) => q[0] === t), n = Math.round((t === 5 ? 110 : t === 6 ? 26 : 50) * (.35 + .65 * v));
    for (let i = 0; i < n; i++) {
      const A = on[i % on.length][1], g = [0, 1, 2].map((k) => M3[k] * A[0] + M3[3 + k] * A[1] + M3[6 + k] * A[2]), j = g.map((x) => x + 1.0 * (R() - .5)), l = Math.hypot(...j), s = (t === 5 ? 9 : 5) * (.3 + .7 * R());
      S.spark(j.map((x) => x / l * (6.5 + 3 * R())), j.map((x) => x / l * s + 2.4 * (R() - .5)), .8 + 1.5 * R(), c.map((x) => (x + .06) * (2 + 5 * v)), .03 + .09 * R() * R(), at);
    }
  }
  function step(dt) {
    const M = Music, go = lastBeat === null ? 0 : Math.max(0, Math.min(8, M.beat - lastBeat)), e = S.calm * S.calm * (3 - 2 * S.calm), s = S.time, soft = S.calmMotion ? 0 : 1; lastBeat = M.beat;
    spin += (M.tracks[1].lv * .55 * soft - spin) * (1 - Math.exp(-dt * 3)); turn += go * 2 * Math.PI / 96 + dt * spin;
    const a = Math.cos(turn), b = Math.sin(turn), t = .42 * Math.sin(s * .061) + .25, x = Math.cos(t), y = Math.sin(t); M3.set([a, b * y, -b * x, 0, x, y, b, -a * y, a * x]);
    const d = mixf(22.5, 14.5, e) - 1.1 * S.kick * soft, h = .22 * Math.sin(s * .09), w = .3 * Math.sin(s * .071);
    cam.yaw = w; cam.pitch = h; cam.x = -Math.sin(w) * Math.cos(h) * d; cam.y = -Math.sin(h) * d; cam.z = -Math.cos(w) * Math.cos(h) * d; cam.roll = .05 * Math.sin(s * .13); cam.fov = .47;
    return cam;
  }
  function draw() {
    gl.depthMask(false); gl.useProgram(P.room.p); gl.bindVertexArray(S.V.none); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.depthMask(true);
    gl.useProgram(P.leaf.p); S.bind(4, gl.TEXTURE_2D, curl); gl.uniform1i(P.leaf.u.uCurl, 4); gl.uniformMatrix3fv(P.leaf.u.uTurn, false, M3); gl.bindVertexArray(V.leaf); gl.drawArraysInstanced(gl.LINES, 0, V.leafN, CROWNS * EACH); gl.activeTexture(gl.TEXTURE0);
    S.lights(true);
    gl.useProgram(P.core.p); gl.bindVertexArray(S.V.none); gl.drawArrays(gl.POINTS, 0, 1);
    gl.useProgram(P.spore.p); gl.uniformMatrix3fv(P.spore.u.uTurn, false, M3); gl.bindVertexArray(V.spore); gl.drawArrays(gl.POINTS, 0, SPORES);
    S.drawSparks([0, 0, 0], -1e6);
  }
  S.scenes.push({ id: 'fern', start, enter() { lastBeat = null; }, step, note, draw });
})();
