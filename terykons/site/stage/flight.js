/* SPDX-License-Identifier: MPL-2.0 */
/* The flight over the terricons: a night on the steppe, a lake down the valley, a heap for each track on its shores, the
 * mines between them; the flight goes a heap a bar. HOME's scene (ui/scene.c, theme/hero.js) grown to a wall: its rock in
 * stripes, its gullies, its colours, its moon, its yellow ribbon, its stars living on their own.
 *   every track   a note is a ring of light running down the gullies of its heaps (a high note from the top), the heap grows
 *   D1 kick       a wave through the ground from under the camera, the glow on the horizon flares
 *   D2 D3 D4      sparks from their heaps; D4 the windows of the winding houses too
 *   S1 S4         the sky: curtains of light in their colours; S4 the mist
 *   S2 bass       the lake: its swell, rings running ahead
 *   S3 lead       lanterns over the water, as high as the note
 * Without a kick for two bars the camera climbs over the heaps; the kick brings it down to the water. */
(function () {
  'use strict';
  const S = window.Stage, { RING, rnd, mixf } = S;
  const SLOT = 30, ORG = 960, NC = 12, FINE = 9;          /* a heap every SLOT along the lake; the origin moves by ORG; the heaps that light the ground; those drawn finely */
  const lake = (z) => 20 * Math.sin(z * .0105) + 9 * Math.sin(z * .0237 + 1);
  const GROUND = `
float mid(float z) { return 20. * sin(z * .0105 + uOrg.x) + 9. * sin(z * .0237 + 1. + uOrg.y); }
float land(vec2 p) {                    /* the ground: under 0 the lake */
  vec2 w = vec2(p.x, p.y + uOrg.z); float d = abs(p.x - mid(p.y)) - 13. - 7. * noise(w * .045); if (d < 40.) d -= 1.6 * noise(w * .31);
  return d < 0. ? d * .12 : 2.0 * (1. - exp(-d * .045)) + (d > 50. ? smoothstep(50., 240., d) * 13. * fbm(w * .011) : 0.);
}
`;
  const PLAIN_V = GROUND + `layout(location = 0) in vec2 aG; out vec3 vP, vS; uniform vec4 uHeaps[${NC}];
void main() {
  vec2 p = vec2(uCam.x + sign(aG.x) * pow(abs(aG.x), 1.7) * 420., uCam.z - 14. + aG.y * aG.y * 760.);
  float h = land(p); vP = vec3(p.x, max(h, 0.) + step(0., h) * 1.1 * shock(length(p - uCam.xz)) * smoothstep(0., 1., h), p.y); gl_Position = project(vP);
  vS = vec3(0.);                        /* the heaps' light on the ground and on the water */
  for (int i = 0; i < ${NC}; i++) { vec4 q = uHeaps[i]; int t = int(q.w); vS += uHue[t].rgb * uLv[t].y * exp(-max(length(vP.xz - q.xy) - q.z * .72, 0.) * .10); }
}`;
  const PLAIN_F = S.LIGHT + GROUND + `in vec3 vP, vS; out vec4 o; uniform sampler2D uRefl;
void main() {
  vec3 to = vP - uCam.xyz; float l = length(to), h = land(vP.xz), sh = shock(length(to.xz)); vec3 v = to / l, c;
  vec3 spill = vS;
  vec2 w = vec2(vP.x, vP.z + uOrg.z);
  if (h < 0.) {
    /* the lake: small waves, the bass's swell, its rings running ahead */
    float bass = uSum.z, tt = uTime.x, far = 1. / (1. + l * .022); vec2 s = vec2(0.);
    for (int i = 0; i < 5; i++) { float a = float(i) * 1.9 + .4, f = .35 + .33 * float(i); vec2 u = vec2(cos(a), sin(a)); s += u * cos(dot(u, w) * f + tt * (.7 + .5 * float(i)) + float(i)) * (.018 + .055 * bass) / (1. + float(i) * .4); }
    s += (vec2(noise(vec3(w * 1.4, tt * .8)), noise(vec3(w * 1.4 + 31., tt * .8))) - .5) * .085;
    float ring = 0.;
    for (int i = 0; i < 4; i++) { vec4 q = uNote[4 + i]; float x = l - 7. - q.x * 46., k = exp(-x * x / (18. + q.x * 60.)) * q.y * exp(-q.x * 1.15); ring += k; s += normalize(to.xz) * cos(x * 1.15) * k * .20; }
    s *= far; vec3 n = normalize(vec3(-s.x, 1., -s.y));
    vec2 uv = gl_FragCoord.xy / uSize.xy + vec2(s.x * .30, -abs(s.y) * .55 - s.y * .15);
    vec3 re = textureLod(uRefl, clamp(uv, .002, .998), 0.).rgb;
    float fr = mix(.10, 1., pow(1. - max(dot(-v, n), 0.), 2.6));
    c = re * fr * .92 + vec3(.0016, .0036, .0085) + spill * .035 + uHue[1].rgb * ring * (.05 + .25 * max(s.y, 0.) / far) * smoothstep(0., -1.2, h);
    c += vec3(1., .42, .12) * sh * (.020 + .16 * max(s.y / far, 0.));
    float edge = smoothstep(-.10, 0., h); c = mix(c, vec3(.05, .06, .085) + spill * .1, edge * .55);
  } else {
    vec3 n = vec3(0., 1., 0.);
    float nr = 1. - smoothstep(20., 140., l), gr = noise(w * 1.7) * .6 + noise(w * 5.3) * .4, big = fbm(w * .06);
    n = normalize(n + vec3(noise(w * 2.3) - .5, 0., noise(w * 2.3 + 40.) - .5) * .7 * nr + vec3(noise(w * .08) - .5, 0., noise(w * .08 + 20.) - .5) * .5);
    vec3 al = mix(vec3(.030, .026, .027), vec3(.055, .060, .068), smoothstep(.35, .7, big)) * mix(1., .55 + .9 * gr, nr);
    c = al * light(n) * 1.5 + spill * (al * 3.4 + .012);
    c += vec3(1., .44, .14) * sh * (.030 + .30 * pow(gr, 4.)) * smoothstep(0., .4, h);
  }
  o = vec4(fog(c, to), 1.);
}`;
  const LAMPS_V = GROUND + `layout(location = 0) in vec4 aL; out vec3 vC;
void main() {                           /* the villages' lights: a stretch of them, over and over */
  float z = uCam.z - 10. + mod(aL.z - uCam.z + 10., ${ORG}.), x = mid(z) + aL.x; vec3 p = vec3(x, land(vec2(x, z)) + aL.y, z);
  float w = dot(p - uCam.xyz, uF.xyz), on = step(.25, fract(aL.w * 13. + floor(uTime.x * .11 + aL.w * 9.) * .618));
  float px = .34 / (max(w, 1.) * uSize.z);
  vC = mix(LAMP, vec3(.8, .75, .62), step(.7, aL.w)) * on * (.85 + .15 * sin(uTime.x * 2. + aL.w * 60.)) * (.9 + 1.4 * uLv[7].y) * min(px * px * .5, 1.) * exp(-w * .0030) * 4.5;
  gl_Position = project(p); gl_PointSize = clamp(px * 1.6, 1.6, 14.);
}`;

  let gl, plain, lamps, V = {}, heaps = [], lit, lastBeat = null;
  const cam = { z: 0, x: 0, y: 14, yaw: 0, pitch: 0, roll: 0, org: 0, fov: .47 };

  function start() {
    gl = S.gl;
    plain = S.P.plain = S.program(PLAIN_V, PLAIN_F); lamps = S.P.lamps = S.program(LAMPS_V, S.POINT_F);
    V.plain = S.sheet(S.grid(150, 230, (x, y) => [x * 2 - 1, y]));
    const L = []; for (let i = 0, k = 0; i < 130; i++) { const s = i % 2 ? 1 : -1, x = s * (34 + 240 * Math.pow(rnd(i * 9 + 1), 1.4)), z = rnd(i * 9 + 2) * ORG; for (let j = 0, n = 4 + Math.floor(12 * rnd(i * 9 + 3)); j < n; j++, k++) L.push(x + 34 * (rnd(k * 11 + 5) - .5), 1.2 + 2.6 * rnd(k * 11 + 6), z + 46 * (rnd(k * 11 + 7) - .5), rnd(k * 11 + 8)); }
    V.lamps = gl.createVertexArray(); gl.bindVertexArray(V.lamps); S.buffer(new Float32Array(L)); S.attr(0, 4, 4, 0); V.lampsN = L.length / 4;
  }
  function layout() {                                     /* the heaps in sight: along the lake, and far off */
    const near = [], far = [], k0 = Math.floor((cam.z - 70) / SLOT);
    for (let k = k0; k < k0 + 21; k++) {
      const i = ((k % 8) + 8) % 8, t = RING[i], big = t < 4, r = rnd(k * 13 + 5), h = big ? 33 + 9 * r : 17 + 5 * r, R = h * (big ? 1.24 : 1.3), side = i % 2 ? -1 : 1, z = k * SLOT + 6 * (rnd(k * 13 + 6) - .5);
      near.push({ x: lake(z) + side * (17 + R * .84 + 4 * rnd(k * 13 + 7)), z, h, R, t, seed: Math.floor(rnd(k * 13 + 8) * 8), a: rnd(k * 13 + 9) * 6.283 });
    }
    const f0 = Math.floor((cam.z - 60) / 52);
    for (let k = f0; k < f0 + 15; k++) for (const side of [-1, 1]) {
      const s = k * 29 + (side > 0 ? 7 : 0), h = 34 + 40 * Math.pow(rnd(s + 1), 1.6), z = k * 52 + 30 * rnd(s + 2);
      far.push({ x: lake(z) + side * (150 + 150 * rnd(s + 3)), z, h, R: h * 1.3, t: Math.floor(rnd(s + 4) * 8), seed: Math.floor(rnd(s + 5) * 8), a: rnd(s + 6) * 6.283 });
    }
    heaps = near;
    S.setHeaps(near.slice(0, FINE), near.slice(FINE), far, cam.org);
    lit = new Float32Array(NC * 4); near.slice(1, 1 + NC).forEach((q, i) => lit.set([q.x, q.z - cam.org, q.R, q.t], i * 4));
  }
  function note(t, v, p) {                          /* what a note throws: sparks from its heaps, a lantern over the water */
    const at = S.time, c = S.HL[t], R = Math.random;
    if (t === 2) {
      for (let i = 0; i < 3; i++) { const z = cam.z + 34 + 120 * R(), x = lake(z) + 22 * (R() - .5); S.spark([x, 1.4 + p * 13 + R(), z - cam.org], [.5 * (R() - .5), .9 + .5 * R(), 2], 2.2 + R(), c.map((q) => (q + .05) * (1.2 + 2 * v)), -.55, at + i * .03); }
    } else if (t > 4) {
      const n = Math.round((t === 5 ? 46 : t === 6 ? 12 : 20) * (.35 + .65 * v)), up = t === 5 ? 15 : t === 6 ? 8 : 11;
      let done = 0;
      for (const q of heaps) {
        if (q.t !== t || q.z < cam.z + 8 || q.z > cam.z + 420) continue;
        const top = q.h * (.86 + .15 * S.grow[t]) * .985;
        for (let i = 0; i < n; i++) { const a = R() * 6.283, s = (t === 5 ? 7 : 5) * Math.sqrt(R()); S.spark([q.x + Math.cos(a) * .7, top, q.z + Math.sin(a) * .7 - cam.org], [Math.cos(a) * s, up * (.4 + .8 * R()), Math.sin(a) * s], .7 + 1.1 * R(), c.map((x) => (x + .05) * (3 + 8 * v)), (t === 5 ? .30 : .20) + .2 * R(), at); }
        if (++done === 3) break;
      }
    }
  }
  function step(dt) {
    const M = Music, t = M.now(), go = lastBeat === null ? 0 : Math.max(0, Math.min(8, M.beat - lastBeat)), soft = S.calmMotion ? 0 : 1;
    lastBeat = M.beat; cam.z += go / 4 * SLOT;
    const k = Math.exp(-Math.max(0, t - M.lastKick) * 7) * M.tracks[4].last[0].v, s = S.time, e = S.calm * S.calm * (3 - 2 * S.calm), zz = cam.z;
    cam.x = lake(zz + 6) + 2.2 * Math.sin(s * .13); cam.y = mixf(5.4, 33, e) + .5 * Math.sin(s * .31) - .22 * k * soft;
    const ahead = mixf(62, 120, e), dx = lake(zz + ahead) - cam.x, bend = (lake(zz + 50) - 2 * lake(zz + 25) + lake(zz)) * .006;
    cam.yaw = Math.atan2(dx, ahead) * .9 + .03 * Math.sin(s * .09); cam.pitch = mixf(.115, -.02, e) + .012 * Math.sin(s * .17) - .004 * k * soft; cam.roll = -bend + .008 * Math.sin(s * .21);
    cam.fov = .47 + .05 * S.calm;
    if (cam.z - cam.org > ORG + 200) { cam.org += ORG; S.shift(ORG); }    /* the origin after the camera, for the numbers to stay small */
    cam.px = cam.org * .0105 % (2 * Math.PI); cam.pz = cam.org * .0237 % (2 * Math.PI);
    layout(); return cam;
  }
  function draw(mirror) {
    S.drawHeaps();
    const m = S.P.mine; gl.useProgram(m.p); gl.bindVertexArray(S.V.mine);      /* the mines: one every four bars, a side each */
    const m0 = Math.floor((cam.z - 40) / 120);
    for (let k = m0; k < m0 + 5; k++) { const z = k * 120 + 74, side = k & 1 ? -1 : 1; gl.uniform4f(m.u.uAt, lake(z) + side * 27, .8, z - cam.org, side * .92); gl.drawArrays(gl.TRIANGLES, 0, S.V.mineN); }
    if (!mirror) {
      gl.useProgram(plain.p); S.bind(2, gl.TEXTURE_2D, S.T.refl.t); gl.uniform1i(plain.u.uRefl, 2); gl.uniform4fv(plain.u.uHeaps, lit);
      gl.bindVertexArray(V.plain.v); gl.drawElements(gl.TRIANGLES, V.plain.n, gl.UNSIGNED_INT, 0);
    }
    S.drawSky(); S.lights(true);
    if (!mirror) { gl.useProgram(lamps.p); gl.bindVertexArray(V.lamps); gl.drawArrays(gl.POINTS, 0, V.lampsN); }
    S.drawSparks([0, -4.2, 0], .1);
  }
  S.scenes.push({ id: 'flight', mirror: true, start, enter() { lastBeat = null; }, step, note, draw });
})();
