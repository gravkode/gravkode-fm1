/* SPDX-License-Identifier: MPL-2.0 */
/* Down the shaft: the cage goes down a coal mine's shaft, a seam of coal a beat; every seam is a track's.
 *   every track   its seams glow in their cracks, a note runs round the shaft from where its pitch is
 *   D1 kick       a wave of warm light down the shaft, the cage shakes; a seam passes the camera on every beat
 *   D2 D3 D4      sparks: D2 off the steel ahead, D3 and D4 off the guides the cage runs on
 *   S1 S4         the air deep down takes their colour
 *   S2 bass       the ropes: a note runs down them
 *   S3 lead       the shaft's lamps, a high note near, a low one deep
 * Without a kick the cage goes slowly and the lamp dims; the kick lets it fall again. Every sixteen beats a gallery opens
 * in the wall, every sixty-four the other cage goes up past this one. The way down is +z here, y is up on the screen. */
(function () {
  'use strict';
  const S = window.Stage, { lin, rnd, mixf } = S;
  const SEAM = 10, ORG = 960, DOCK = 160;                 /* a seam a beat; the origin moves by ORG; a gallery every DOCK */
  const COMMON = `
const float RS = 8.6;
const int RG[8] = int[8](4, 0, 1, 6, 5, 2, 3, 7);
float layer(vec3 p) {                   /* how deep in the rock: its layers lie a little aslant */
  vec2 u = p.xy / max(length(p.xy), .01); float z = p.z + uOrg.z;
  return z + 2.1 * (u.y * .83 + u.x * .56) + .5 * (u.x * u.x - u.y * u.y) + 1.5 * (noise(vec3(p.xy * .33, z * .11)) - .5);
}
int seam(float s, out float d, out float w) {
  float k = floor(s / 10. + .5); d = s - k * 10.; int i = int(mod(k, 96.)); w = .75 + .7 * h1(ivec3(i, 7, 1)); return RG[i & 7];
}
vec3 spill(vec3 p) {                    /* the seams' light on what is near them */
  float s = layer(p), k = floor(s / 10.); vec3 c = vec3(0.);
  for (int j = 0; j < 2; j++) { float q = k + float(j); int t = RG[int(mod(q, 8.))]; c += uHue[t].rgb * (uLv[t].y * .7 + uLv[t].x * .5) * exp(-max(abs(s - q * 10.) - 1., 0.) * .50); }
  return c;
}
void dock(float z, out float at, out vec2 dir) {      /* the nearest gallery: its floor's place, the way it goes */
  float j = floor((z + uOrg.z) / ${DOCK}.); at = j * ${DOCK}. + 84. - uOrg.z; float a = 2.4 + mod(j, 6.) * 2.0944; dir = vec2(cos(a), sin(a));
}
vec3 lampOf(vec3 p, vec3 n, vec3 to, float l) {       /* the lamp on the cage */
  vec3 v = to / l; float c = smoothstep(.62, .97, dot(v, uF.xyz));
  return vec3(1., .86, .66) * (max(dot(n, -v), 0.) * .85 + .15) * (.12 + c) * 46. / (l * l + 60.) * (1. - .22 * uTime.w);
}
float wave(float l) {                   /* the kicks, going down */
  float s = 0.; for (int i = 0; i < 4; i++) { vec4 q = uNote[16 + i]; float x = (l - 5. - q.x * 150.) / (5. + q.x * 12.); s += q.y * exp(-x * x) * exp(-q.x * 1.7); } return s * uSize.w;
}
vec3 deep(vec3 c, float l) {            /* the shaft's air */
  vec3 a = vec3(.0030, .0036, .0062) + uHue[3].rgb * uLv[3].y * .050 + uHue[0].rgb * uLv[0].y * .055 + vec3(1., .36, .10) * (.004 + .035 * uTime.z * uSize.w);
  return mix(c, a, 1. - exp(-pow(l * .0098, 1.35)));
}
`;
  const WALL_V = COMMON + `layout(location = 0) in vec2 aG; out vec3 vP, vS;
void main() {                           /* the rows stand still in the rock: the mesh goes on by whole ones */
  float row = aG.y * 380., z = row < 300. ? row * .4 : 120. + (row - 300.) * 2.6, a = aG.x * 6.2831853; z += floor((uCam.z - 4.) / .4) * .4;
  vec3 u = vec3(cos(a), sin(a), 0.), p = u * RS + vec3(0., 0., z); float wz = z + uOrg.z, d, w; seam(layer(p), d, w);
  float r = RS + (noise(vec3(u.xy * 2.6, wz * .30)) - .5) * 1.9 + (noise(vec3(u.xy * 7.3, wz * .85)) - .5) * .8 + .42 * smoothstep(w + .3, w - .2, abs(d));
  vP = vec3(u.xy * r, z); vS = spill(vP); gl_Position = project(vP);
}`;
  const WALL_F = COMMON + `in vec3 vP, vS; out vec4 o;
float arch(vec2 q) { return max(-q.y, (q.y < 3. ? abs(q.x) : length(vec2(q.x, q.y - 3.))) - 3.); }
vec3 gallery(vec3 p, vec3 v) {          /* p, v: across, up, in. A gallery under steel arches, a lamp every nine metres, rails */
  float t = v.y < 0. ? -p.y / v.y : 1e3, tw = v.x != 0. ? ((v.x > 0. ? 3. : -3.) - p.x) / v.x : 1e3; int k = 0;
  if (tw < t && p.y + v.y * tw < 3.) { t = tw; k = 1; }
  vec2 q = vec2(p.x, p.y - 3.); float A = dot(v.xy, v.xy), Bq = dot(q, v.xy), D = Bq * Bq - A * (dot(q, q) - 9.);
  if (D > 0. && A > 1e-5) { float tc = (-Bq + sqrt(D)) / A; if (tc > 0. && tc < t && p.y + v.y * tc >= 3.) { t = tc; k = 2; } }
  vec3 h = p + v * t; float in1 = h.z, rib = smoothstep(.16, .10, abs(fract(in1 / 1.8) - .5) * 1.8), g = noise(h * 2.7) * .6 + noise(h * 7.1) * .4;
  vec3 al = mix(vec3(.13, .10, .08), vec3(.05, .046, .05), g), n = k == 0 ? vec3(0., 1., 0.) : k == 1 ? vec3(-sign(v.x), 0., 0.) : vec3(-normalize(vec2(h.x, h.y - 3.)), 0.);
  if (k == 0) { float ra = smoothstep(.10, .05, abs(abs(h.x) - .75)); al = mix(al * .7 * (.7 + .5 * step(.5, fract(in1 * .8))), vec3(.42, .40, .38), ra); } else al = mix(al, vec3(.20, .17, .15), rib);
  vec3 c = vec3(0.);
  for (int i = 0; i < 4; i++) { vec3 L = vec3(0., 5.5, 2.5 + 9. * float(i)) - h; float l2 = dot(L, L); c += al * (max(dot(n, L) / sqrt(l2), 0.) + .12) * 9. / (l2 + 3.); }
  return c * vec3(1., .66, .30) * (1.0 + .8 * uLv[5].y) * exp(-in1 * .035);
}
vec4 lumps(vec2 g) {                    /* the coal in its blocks: how far from a crack, the block's own numbers */
  vec2 i = floor(g), f = g - i; float a = 9., b = 9.; vec3 id = vec3(0.);
  for (int y = -1; y < 2; y++) for (int x = -1; x < 2; x++) {
    vec2 c = i + vec2(x, y); vec3 h = h3(ivec3(int(mod(c.x, 56.)), int(mod(c.y, 4096.)), 11)); vec2 d = vec2(x, y) + .12 + .76 * h.xy - f; float l = max(abs(d.x), abs(d.y)) * .6 + length(d) * .4;
    if (l < a) { b = a; a = l; id = h; } else b = min(b, l);
  }
  return vec4(b - a, id);
}
vec3 rk(float k) { int i = int(mod(k, 5.)); vec3 c = i == 0 ? vec3(96., 90., 88.) : i == 1 ? vec3(126., 112., 98.) : i == 2 ? vec3(70., 65., 70.) : i == 3 ? vec3(142., 112., 86.) : vec3(84., 74., 70.); return pow(c / 255., vec3(2.2)); }
void main() {
  vec3 to = vP - uCam.xyz; float l = length(to), wz = vP.z + uOrg.z; vec3 v = to / l, u = vec3(normalize(vP.xy), 0.), q = vec3(vP.xy, wz);
  float zd; vec2 dir; dock(vP.z, zd, dir); vec2 tn = vec2(-dir.y, dir.x), aq = vec2(dot(vP.xy, tn), zd - vP.z); float open = dot(u.xy, dir) > 0. ? arch(aq) : 9.;
  if (open < 0.) {
    vec3 c = gallery(vec3(aq, 0.), vec3(dot(v.xy, tn), -v.z, max(dot(v.xy, dir), .02))) + vS * .02;
    c = mix(vec3(.30, .16, .06) * .5, c, smoothstep(0., -.35, open)); o = vec4(deep(c, l), 1.); return;
  }
  float s = layer(vP), d, w; int t = seam(s, d, w), k = int(mod(floor(s / 10. + .5), 96.));
  float near = 1. - smoothstep(18., 80., l), gr = noise(q * 2.1), gf = noise(q * 6.3), gg = noise(q * 15.1);
  vec3 n = normalize(cross(dFdx(vP), dFdy(vP))); if (dot(n, v) > 0.) n = -n;
  n = normalize(mix(-u, n, .75) + (vec3(gr, noise(q * 2.1 + 17.), noise(q * 2.1 + 31.)) - .5) * .9 + near * (vec3(gf, noise(q * 6.3 + 17.), noise(q * 6.3 + 31.)) - .5) * 1.1);
  /* the rock in its layers, rust and water down it */
  float la = s * 1.3 + 2.4 * noise(vec3(u.xy * 2.7, s * .37)); vec3 al = mix(rk(floor(la)), rk(floor(la) + 1.), smoothstep(.3, .7, fract(la)));
  al *= .45 + .75 * gr + near * (gf - .5) * .9 + near * (gg - .5) * .7;
  float rust = smoothstep(.52, .86, noise(vec3(u.xy * 8.5, wz * .055))), wet = smoothstep(.50, .80, noise(vec3(u.xy * 5.2 + 3., wz * .045)));
  al = mix(al, vec3(.26, .085, .022) * (.4 + gr), rust * .55) * (1. - .45 * wet);
  float in1 = smoothstep(.14, -.14, abs(d) - w + (gr - .5) * .6);
  vec4 co = vec4(1., .5, .5, .5);
  if (abs(d) < w + 1.) { co = lumps(vec2((atan(u.y, u.x) / 6.2831853 + .5) * 56. , s * 1.05) + (vec2(gr, noise(q * 2.1 + 31.)) - .5) * .7); if (in1 > .5) n = normalize(-u + (co.yzw - .5) * 1.7 + (vec3(gf, noise(q * 6.3 + 17.), gg) - .5) * .5); }
  al = mix(al, vec3(.010, .010, .013) * (.5 + gf) * (.5 + co.y), in1);
  float sp = pow(max(dot(reflect(v, n), -v), 0.), 14.) * (in1 * 2.6 + wet * .5) * smoothstep(2., 14., l), hl = 46. / (l * l + 60.) * (1. - .22 * uTime.w);
  vec3 c = max(al, 0.) * lampOf(vP, n, to, l) * 2.7 + vec3(1., .88, .7) * sp * hl * .34 * (.3 + gg);
  c += max(al, 0.) * vS * 1.5 + vS * sp * .10 + max(al, 0.) * vec3(1., .62, .26) * exp(-abs(aq.y - 2.) * .17) * (.5 - .5 * dot(u.xy, dir)) * 1.3;
  /* the notes in the seam: round the shaft from where the pitch is, both ways */
  if (in1 > .01 || abs(d) < w + 1.) {
    float e = 0.;
    for (int i = 0; i < 4; i++) {
      vec4 m = uNote[t * 4 + i]; float a = m.z * 5. + float(k) * 1.7, x = t < 4 ? (acos(clamp(dot(u.xy, vec2(cos(a), sin(a))), -1., 1.)) - m.x * 2.9) / (.34 + m.x * .7) : 0.;
      e += m.y * exp(-x * x) * exp(-m.x * (t < 4 ? 1.5 : 4.2));
    }
    vec3 hue = uHue[t].rgb; hue = mix(vec3(dot(hue, vec3(.3, .5, .2))), hue, 1.12); float em = .55 + .45 * noise(vec3(q.xy * 2., wz * 2. + uTime.x * .5));
    float vein = smoothstep(.13, .0, co.x) * (.35 + .65 * gr) + .10 * smoothstep(.5, .0, co.x) + .30 * smoothstep(.80, .95, co.w) * gf, x = in1 * vein * (e * 3.0 + uLv[t].y * .55 + .010) * em;
    c += hue * 1.15 * (1. - exp(-x * 1.1)) + hue * .10 * e * exp(-abs(abs(d) - w) * 6.) * gr;
  }
  float wv = wave(l); c += vec3(1., .42, .12) * wv * (max(al, 0.) * 2.2 + in1 * sp * .4 + .004);
  c = mix(c, vec3(.17, .11, .07) * (vS * .8 + hl * 1.6 + wv), smoothstep(.42, .30, open) * step(0., aq.y + .4));       /* (the gallery's own steel arch) */
  o = vec4(deep(c, l), 1.);
}`;
  /* the steel: ten metres of it, over and over; the lamps */
  const STEEL_V = COMMON + `layout(location = 0) in vec3 aP; layout(location = 1) in vec3 aN; layout(location = 2) in vec4 aC; uniform vec4 uAt; out vec3 vP, vN, vS; out vec4 vC;
void main() {
  vec3 p = aP; p.z += uAt.w > 0. ? uAt.z : (floor(uCam.z / 10.) - 1. + float(gl_InstanceID)) * 10.; p.xy += uAt.xy; vP = p; vN = aN; vC = aC; vS = spill(p); gl_Position = project(p);
}`;
  const STEEL_F = COMMON + `in vec3 vP, vN, vS; in vec4 vC; out vec4 o; uniform vec4 uAt;
void main() {
  vec3 to = vP - uCam.xyz, n = normalize(vN), q = vec3(vP.xy, vP.z + uOrg.z); float l = length(to); if (dot(n, to) > 0.) n = -n;
  float ru = smoothstep(.35, .75, noise(q * 1.1) * .6 + noise(q * 4.7) * .4), near = 1. - smoothstep(10., 50., l); vec3 al = mix(vC.rgb * .5, vec3(.13, .045, .017), ru) * (.62 + near * (.5 * noise(q * 9.) + .6 * noise(q * 31.) - .25));
  float sp = pow(max(dot(reflect(to / l, n), -to / l), 0.), 10.) * (1. - ru), zd; vec2 dir; dock(vP.z, zd, dir);
  vec3 c = al * lampOf(vP, n, to, l) * 2.6 + vec3(1., .88, .7) * sp * 9. / (l * l + 60.) + al * vS * 2.0 + al * vec3(1., .62, .26) * exp(-abs(zd - vP.z - 2.) * .17) * .9 + vec3(1., .42, .12) * wave(l) * al * 3.;
  if (vC.a > .75) {                     /* a lamp: the lead's, a high note near, a low one deep */
    float e = 0.; for (int i = 0; i < 4; i++) { vec4 m = uNote[8 + i]; float x = (vP.z - uCam.z - 14. - (1. - m.z) * 95. - m.x * 22.) / (9. + m.x * 14.); e += m.y * exp(-x * x) * exp(-m.x * 1.5); }
    c = LAMP * vec3(1., .85, 1.7) * (uAt.w > 0. ? 3.4 : .50) + uHue[2].rgb * e * 9.;
  } else if (vC.a > .25) c = LAMP * vec3(1., .82, 1.8) * 1.3;
  o = vec4(deep(c, l), 1.);
}`;
  /* the ropes under the cage: the bass runs down them */
  const ROPE_V = COMMON + `layout(location = 0) in vec2 aG; uniform vec2 uAt; out vec3 vP, vN; out float vE;
void main() {
  float l = aG.y * aG.y * 260. + .4, a = aG.x * 6.2831853, e = 0., y = 0.;
  for (int i = 0; i < 4; i++) { vec4 q = uNote[4 + i]; float x = l - q.x * 105., k = exp(-x * x / (24. + q.x * 160.)) * q.y * exp(-q.x * 1.1); e += k; y += k * sin(x * .8); }
  float tie = smoothstep(0., 9., l), r = .055 + .0011 * l; vec3 n = vec3(cos(a), sin(a), 0.);
  vP = vec3(uAt + vec2(y * .62, y * .22) * tie * uSize.w, uCam.z + l) + n * r; vN = n; vE = e; gl_Position = project(vP);
}`;
  const ROPE_F = COMMON + `in vec3 vP, vN; in float vE; out vec4 o;
void main() {
  vec3 to = vP - uCam.xyz, n = normalize(vN); float l = length(to), tw = .6 + .4 * sin((vP.z + uOrg.z) * 14. + atan(n.y, n.x) * 2.);
  vec3 c = vec3(.16, .15, .15) * tw * (lampOf(vP, n, to, l) * 1.6 + spill(vP)) + uHue[1].rgb * 1.15 * (1. - exp(-vE * 1.5)) * tw; o = vec4(deep(c, l), 1.);
}`;
  /* drops and coal dust in the lamp's light */
  const DROP_V = COMMON + `layout(location = 0) in vec4 aL; out vec3 vC;
void main() {
  float z = mod(aL.z * 90. + uTime.x * (3. + 9. * aL.w) - uCam.z - uOrg.z, 90.) + .7; vec3 p = vec3(aL.xy + .2 * sin(uTime.x * vec2(.9, .7) + aL.w * 40.), uCam.z + z);
  vec3 to = p - uCam.xyz; float l = length(to), px = (.022 + .03 * aL.w) / (max(dot(to, uF.xyz), .3) * uSize.z);
  vC = (vec3(1., .86, .66) * smoothstep(.6, .97, dot(to / l, uF.xyz)) * 15. / (l * l + 30.) * (1. - .22 * uTime.w) + spill(p) * .30 + vec3(1., .42, .12) * wave(l) * .5) * min(px * px * .5, 1.) * smoothstep(.7, 2.5, z);
  gl_Position = project(p); gl_PointSize = clamp(px * 2., 1.6, 26.);
}`;

  let gl, P = {}, V = {}, lastBeat = null, burst = 0;
  const cam = { x: -3, y: 0, z: 0, org: 0, yaw: 0, pitch: 0, roll: 0, fov: .72 };

  function disc(m, x, y, z, r) {                          /* a lamp in its iron hood */
    for (let i = 0; i < 10; i++) { const p = (k, q, d) => [x + Math.cos(k * Math.PI / 5) * q, y + Math.sin(k * Math.PI / 5) * q, z + d]; m.quad([x, y, z], p(i, r, 0), p(i + 1, r, 0), p(i + 1, r, 0), [0, 0, 0], 1); m.quad(p(i, r, 0), p(i + 1, r, 0), p(i + 1, r * 1.5, .3), p(i, r * 1.5, .3), lin([90, 86, 80])); }
  }
  function steel() {
    const m = S.mesher(), { o, beam } = m, IRON = lin([112, 108, 104]), PIPE = lin([88, 104, 96]), R = 8.1, at = (a, r, z) => [Math.cos(a) * r, Math.sin(a) * r, z];
    const across = (x, z, w) => { const h = Math.sqrt(R * R - x * x) + .5; beam([x, -h, z], [x, h, z], w, IRON); };
    const tube = (x, y, r, col, n = 9) => { for (let i = 0; i < n; i++) { const a = i * 2 * Math.PI / n, b = a + 2 * Math.PI / n, p = (q, z) => [x + Math.cos(q) * r, y + Math.sin(q) * r, z], nn = [Math.cos((a + b) / 2), Math.sin((a + b) / 2), 0]; for (const v of [p(a, 0), p(b, 0), p(b, 10), p(a, 0), p(b, 10), p(a, 10)]) o.push(...v, ...nn, ...col, 0, 0, 0, 0); } };
    for (const z of [2.5, 7.5]) for (let i = 0; i < 30; i++) beam(at(i * Math.PI / 15, R, z), at((i + 1) * Math.PI / 15, R, z), .34, IRON);
    across(0, 5, .42); across(-6.3, 5, .34); across(6.3, 5, .34); beam([-8.4, 3.4, 5], [8.4, 3.4, 5], .30, IRON); beam([-8.4, -3.4, 5], [8.4, -3.4, 5], .30, IRON);
    for (const x of [-6.02, -.32, .32, 6.02]) beam([x, 0, 0], [x, 0, 10], .30, lin([150, 142, 132]));          /* the guides, worn bright */
    for (const [x, y, r] of [[1.6, 7.4, .50], [2.9, 7.0, .34], [3.8, 6.5, .24]]) { tube(x, y, r, PIPE); for (const z of [4.7, 5.3]) beam([x - r * 1.3, y, z], [x + r * 1.3, y, z], r * 1.5, PIPE); }
    for (let i = 0; i < 4; i++) beam([-1.4 - i * .35, 7.75 - i * .07, 0], [-1.4 - i * .35, 7.75 - i * .07, 10], .13, lin([34, 32, 34]));      /* the cables */
    for (const x of [2.2, 3.1]) beam([x, -7.3, 0], [x, -7.3, 10], .13, IRON); for (let z = .5; z < 10; z += 1) beam([2.2, -7.3, z], [3.1, -7.3, z], .10, IRON);      /* the ladder */
    disc(m, -3.4, 7.0, 1, .22); disc(m, 5.6, -5.2, 6, .22);
    return new Float32Array(o);
  }
  function cage() {                                       /* the other cage, going up: its roof to us, its lamps */
    const m = S.mesher(), { o, quad, beam } = m, C = lin([92, 98, 104]), w = 2.3, h = 2.0;
    for (const x of [-w, w]) for (const y of [-h, h]) beam([x, y, 0], [x, y, 7], .26, C);
    for (const z of [0, 3.5, 7]) { for (const y of [-h, h]) beam([-w, y, z], [w, y, z], .24, C); for (const x of [-w, w]) beam([x, -h, z], [x, h, z], .24, C); }
    quad([-w, -h, .1], [w, -h, .1], [w, h, .1], [-w, h, .1], lin([70, 70, 74])); quad([-w, -h, 3.6], [w, -h, 3.6], [w, h, 3.6], [-w, h, 3.6], C, .5);
    for (const x of [-w, w]) beam([x, -h, .4], [x, h, 3.2], .12, C);
    beam([0, 0, 0], [0, 0, -3], .16, C); disc(m, -1.5, 1.3, -.3, .24); disc(m, 1.5, 1.3, -.3, .24);
    return new Float32Array(o);
  }
  function mesh(d) { const v = gl.createVertexArray(); gl.bindVertexArray(v); S.buffer(d); S.attr(0, 3, 13, 0); S.attr(1, 3, 13, 3); S.attr(2, 4, 13, 6); gl.bindVertexArray(null); return { v, n: d.length / 13 }; }
  function start() {
    gl = S.gl;
    P.wall = S.P.wall = S.program(WALL_V, WALL_F); P.steel = S.P.steel = S.program(STEEL_V, STEEL_F); P.rope = S.P.rope = S.program(ROPE_V, ROPE_F); P.drop = S.P.drop = S.program(DROP_V, S.POINT_F);
    V.wall = S.sheet(S.grid(150, 380, (x, y) => [x, y])); V.rope = S.sheet(S.grid(6, 220, (x, y) => [x, y])); V.steel = mesh(steel()); V.cage = mesh(cage());
    const L = []; for (let i = 0; i < 1500; i++) { const a = rnd(i * 5 + 1) * 6.283, r = 8 * Math.sqrt(rnd(i * 5 + 2)); L.push(Math.cos(a) * r, Math.sin(a) * r, rnd(i * 5 + 3), rnd(i * 5 + 4)); }
    V.drop = gl.createVertexArray(); gl.bindVertexArray(V.drop); S.buffer(new Float32Array(L)); S.attr(0, 4, 4, 0); gl.bindVertexArray(null);
  }
  function note(t, v, p) {
    if (t < 5) return;
    const at = S.time, c = S.HL[t].map((q) => (q + .05) * (2 + 6 * v)), R = Math.random, warm = [1.6, .7, .2], z = cam.z - cam.org;
    if (t === 5) for (let i = 0, n = 30 + 60 * v; i < n; i++) {                        /* off the steel ahead */
      const k = Math.floor(cam.z / 10) + 2 + Math.floor(R() * 4), x = [0, -6.3, 6.3][i % 3], s = 5 * Math.sqrt(R()), a = R() * 6.283;
      S.spark([x, 14 * (R() - .5) * (x ? .7 : 1), k * 10 + 5 - cam.org], [Math.cos(a) * s, Math.sin(a) * s, 10 + 16 * R()], .5 + .7 * R(), c.map((q, j) => q * .8 + warm[j] * 1.4), .04 + .08 * R() * R(), at);
    } else for (let i = 0, n = (t === 6 ? 26 : 44) * (.4 + .6 * v); i < n; i++) {      /* off the guides, by the cage's shoes */
      const x = t === 6 ? -6.02 : -.32, s = 3.2 * Math.sqrt(R()), a = R() * 6.283;
      S.spark([x + (x < -1 ? .2 : -.2), .2 * (R() - .5), z + 3.5 + R()], [Math.cos(a) * s + (x < -1 ? 1.5 : -1.5), Math.sin(a) * s, cam.v * .7 + 12 + 10 * R()], .45 + .6 * R(), c.map((q, j) => q * .7 + warm[j] * 1.6), .012 + .024 * R() * R(), at);
    }
  }
  function step(dt) {
    const M = Music, go = lastBeat === null ? 0 : Math.max(0, Math.min(8, M.beat - lastBeat)), e = S.calm * S.calm * (3 - 2 * S.calm), s = S.time, soft = S.calmMotion ? 0 : 1;
    lastBeat = M.beat;
    const by = go * SEAM * mixf(1, .22, e); cam.z += by; cam.v = dt > 0 ? by / dt : 0;
    if (M.playing && e < .5) { let d = (M.beat - M.one) % 1 - ((cam.z + 4) / SEAM) % 1; d -= Math.round(d); cam.z = Math.max(cam.z, cam.z + d * SEAM * (1 - Math.exp(-dt * 1.5))); }   /* (a seam goes by on the beat) */
    const k = S.kick * soft; burst = (burst + dt * 31) % 6.283;
    cam.x = -3.1 + .35 * Math.sin(s * .37) + .05 * k * Math.sin(burst * 7); cam.y = .55 + .3 * Math.sin(s * .29) - .16 * k;
    cam.yaw = .085 + .05 * Math.sin(s * .19) + .10 * e * Math.sin(s * .23); cam.pitch = .02 + .05 * Math.sin(s * .16) - .012 * k; cam.roll = .16 * Math.sin(s * .083) + .012 * k * Math.sin(burst * 5);
    cam.fov = .76 - .08 * e;
    if (cam.z - cam.org > ORG + 200) { cam.org += ORG; S.shift(ORG); }
    return cam;
  }
  function draw() {
    gl.useProgram(P.wall.p); gl.bindVertexArray(V.wall.v); gl.drawElements(gl.TRIANGLES, V.wall.n, gl.UNSIGNED_INT, 0);
    gl.useProgram(P.steel.p); gl.uniform4f(P.steel.u.uAt, 0, 0, 0, 0); gl.bindVertexArray(V.steel.v); gl.drawArraysInstanced(gl.TRIANGLES, 0, V.steel.n, 26);
    const meet = Math.floor(cam.z / 640) * 640 + 330, zc = meet * 2 - cam.z;            /* the other cage: as far under the middle as we are over it */
    if (zc > cam.z - 10 && zc < cam.z + 260) { gl.uniform4f(P.steel.u.uAt, 3.1, 0, zc - cam.org, 1); gl.bindVertexArray(V.cage.v); gl.drawArrays(gl.TRIANGLES, 0, V.cage.n); }
    gl.useProgram(P.rope.p); gl.bindVertexArray(V.rope.v);
    for (const x of [-3.5, -2.7, 2.7, 3.5]) { gl.uniform2f(P.rope.u.uAt, x, -1.5); gl.drawElements(gl.TRIANGLES, V.rope.n, gl.UNSIGNED_INT, 0); }
    S.lights(true);
    gl.useProgram(P.drop.p); gl.bindVertexArray(V.drop); gl.drawArrays(gl.POINTS, 0, 1500);
    S.drawSparks([0, 0, 5], -1e6);
  }
  S.scenes.push({ id: 'shaft', start, enter() { lastBeat = null; }, step, note, draw });
})();
