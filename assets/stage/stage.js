/* SPDX-License-Identifier: MPL-2.0 */
/* The stage: what all its scenes stand on. The picture (many samples a pixel, a half-size mirrored one, the glow, the film),
 * the frame's numbers for the shaders, the sky, the terricons baked once, the headframe, the sparks; and the change from a
 * scene to the next, on the one of a bar.
 *
 * A scene (flight.js, shaft.js, dust.js, fern.js, scope.js, towns.js) adds itself with Stage.scenes.push({
 *   id, start(): its programs and meshes, enter(): it comes on, step(dt): its camera and what moves; returns the camera
 *   {x, y, z, org, yaw, pitch, roll, fov}, note(t, v, p): what a note throws, draw(mirror), mirror: true to be drawn mirrored too,
 *   paper: true for ink on something light: no glow, and the page's words in ink }).
 * WebGL 2 alone, no library. Reads Music (music.js), draws with Stage.frame(dt). */
(function () {
  'use strict';
  const St = window.Stage = { mono: false, scale: 1, calmMotion: false, info: {}, scenes: [], at: 0, next: -1, auto: false, calm: 1, kick: 0 };
  const HUE = [[255, 61, 127], [255, 106, 61], [255, 166, 43], [255, 225, 74], [75, 227, 122], [30, 196, 170], [61, 155, 255], [155, 107, 255]];
  const lin = (c) => c.map((v) => Math.pow(v / 255, 2.2));
  const RING = [4, 0, 1, 6, 5, 2, 3, 7];                  /* the tracks in their turn, wherever they stand in a row */
  const rnd = (i) => { let x = i >>> 0; x ^= x >>> 16; x = Math.imul(x, 0x7FEB352D) >>> 0; x ^= x >>> 15; x = Math.imul(x, 0x846CA68B) >>> 0; return ((x ^ x >>> 16) >>> 0) / 4294967296; };
  const mixf = (a, b, t) => a + (b - a) * t;

  /* ---------------------------------------------------------------- the shaders */
  const HEAD = `#version 300 es
precision highp float; precision highp int; precision highp sampler2DArray;
layout(std140) uniform Frame {
  mat4 uVP; vec4 uR, uU, uF, uCam;      /* the camera's axes, each as long as the picture's half; w of uCam: 1, or -1 the mirrored picture */
  vec4 uTime;                           /* seconds, beats, the kick's level, how calm (0 the beat goes, 1 a break) */
  vec4 uSize;                           /* the picture, a pixel's angle, the flashes' strength */
  vec4 uSum;                            /* the synths together, the hats, the bass, the pad */
  vec4 uOrg;                            /* the lake's two phases, the ground's place */
  vec4 uLv[8], uHue[8], uNote[32];      /* a track: level, smoothed, growth; its colour; its notes: age, velocity, pitch */
};
const vec3 LAMP = vec3(1., .645, .046), MOON = normalize(vec3(.40, .37, 1.));
uvec3 pcg(uvec3 v) { v = v * 1664525u + 1013904223u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; v ^= v >> 16u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; return v; }
vec3 h3(ivec3 p) { return vec3(pcg(uvec3(p))) * (1. / 4294967295.); }
float h1(ivec3 p) { return h3(p).x; }
uniform sampler2D uNoise;               /* noise from a picture of it, a layer over the next in its second colour */
float noise(vec3 p) {
  vec3 i = floor(p), f = p - i; f = f * f * (3. - 2. * f);
  vec2 c = textureLod(uNoise, (i.xy + vec2(37., 17.) * i.z + f.xy + .5) / 256., 0.).rg; return mix(c.x, c.y, f.z);
}
float noise(vec2 p) { vec2 i = floor(p), f = p - i; f = f * f * (3. - 2. * f); return textureLod(uNoise, (i + f + .5) / 256., 0.).r; }
float fbm(vec2 p) { return .55 * noise(p) + .28 * noise(p * 2.1 + 7.) + .17 * noise(p * 4.3 + 19.); }
vec4 project(vec3 p) { return uVP * vec4(p.x, p.y * uCam.w, p.z, 1.); }
vec3 haze(vec3 d) {                      /* the air at the horizon: the far works' glow on it, a kick flaring it */
  float az = atan(d.x, d.z);
  vec3 c = vec3(.0105, .0165, .037);
  c += vec3(1., .33, .09) * (.030 + .11 * uTime.z * uSize.w) * (.25 + .65 * noise(vec2(az * 2.4 + 3., 1.5)));
  c += uHue[3].rgb * uSum.w * .035 + uHue[0].rgb * uLv[0].y * .018;
  return c + vec3(.018, .025, .042) * exp(-pow((az - .38) * 2.2, 2.));
}
float shock(float l) {                  /* the kicks' waves through the ground, going out from the camera */
  float s = 0.; for (int i = 0; i < 4; i++) { vec4 q = uNote[16 + i]; float x = (l - 6. - q.x * 135.) / (5. + q.x * 9.); s += q.y * exp(-x * x) * exp(-q.x * 1.5); } return s * uSize.w;
}
vec3 fog(vec3 c, vec3 to) {              /* c seen through the air */
  float l = length(to), f = 1. - exp(-pow(l * (.0034 + .0016 * uSum.w), 1.35));
  return mix(c, haze(to / l), f);
}
`;
  const SKY_V = `out vec3 vD; void main() { vec2 p = vec2(gl_VertexID == 1 ? 3. : -1., gl_VertexID == 2 ? 3. : -1.); gl_Position = vec4(p, .9999, 1.);
  vD = uF.xyz + uR.xyz * p.x + uU.xyz * p.y; }`;
  const SKY_F = `in vec3 vD; out vec4 o;
float curtain(float az, float el, float k, float base) {
  float n = fbm(vec2(az * 1.5 + k * 5., uTime.x * .04 + k)), ray = noise(vec2(az * 30. + 9. * n, uTime.x * .45 + k * 9.)) * .6 + noise(vec2(az * 9. - k, uTime.x * .2)) * .4;
  float y = el - base - .20 * (n - .5) - .03 * sin(az * 5. + uTime.x * .25 + k * 2.);
  return smoothstep(-.02, .03, y) * exp(-max(y, 0.) * (5. + 9. * (1. - ray))) * (.25 + .9 * ray * ray);
}
void main() {
  vec3 d = normalize(vD); d.y *= uCam.w;
  float el = asin(clamp(d.y, -1., 1.)), az = atan(d.x, d.z), up = max(el, 0.);
  vec3 c = mix(vec3(.0016, .0028, .0095), haze(d), exp(-up * 7.5));
  c += vec3(.0045, .0085, .024) * exp(-up * 2.4);
  /* the stars: each comes out, shines, fades, elsewhere (app/home.c draw_sky): to themselves, not to the music */
  float sc = 44., px = uSize.z * sc;
  vec2 sp = vec2(az * cos(up * .7), el) * sc; ivec2 si = ivec2(floor(sp));
  vec3 st = vec3(0.);
  if (el > .02) for (int j = 0; j < 2; j++) {
    vec3 r = h3(ivec3(si, 3 + j)); float ph = uTime.x / (6. + 7. * r.x) + r.y, cyc = floor(ph); ph -= cyc;
    vec3 q = h3(ivec3(si, 40 + j + int(cyc) * 2));
    float life = smoothstep(0., .2, ph) * (1. - smoothstep(.7, .9, ph)), mag = (pow(q.z, 9.) + .05) * step(.42, fract(q.z * 57.)), w = max(.018 + .026 * mag, px * .62);
    float l2 = dot(fract(sp) - .1 - .8 * q.xy, fract(sp) - .1 - .8 * q.xy);
    st += mix(vec3(.75, .86, 1.), vec3(1., .93, .8), r.z) * life * mag * exp(-l2 / (w * w)) * (.8 + .2 * sin(uTime.x * 3. + r.x * 40.));
  }
  c += st * 1.7 * smoothstep(.02, .22, el);
  /* the curtains: S1's chords, S4's pad (a little of S3) */
  if (uLv[0].y > .004) c += uHue[0].rgb * (uLv[0].y * .23 + uLv[0].x * .06) * curtain(az, el, 0., .15);
  if (uLv[3].y > .004) c += uHue[3].rgb * (uLv[3].y * .15 + uLv[3].x * .03) * curtain(az + .5, el, 1.7, .25);
  if (uLv[2].y > .004) c += uHue[2].rgb * uLv[2].y * .05 * curtain(az - .7, el, 3.1, .20);
  /* the moon: a crescent (app/home.c draw_moon) */
  vec3 mr = normalize(cross(vec3(0., 1., 0.), MOON)), mu = cross(MOON, mr);
  vec2 m = vec2(dot(d, mr), dot(d, mu)) / .034; float d1 = length(m), d2 = length(m - vec2(.5, .33)), aa = uSize.z / .034;
  if (dot(d, MOON) > 0.) {
    float disc = smoothstep(1. + aa, 1. - aa, d1);
    c = mix(c, vec3(.003, .005, .012), disc * .5);
    c += vec3(1., .94, .74) * .50 * disc * smoothstep(.92 - aa, .92 + aa, d2) * clamp((d2 - .92) * 6. + .35, 0., 1.);
    c += vec3(.62, .64, .60) * (.016 * exp(-length(m + vec2(.5, .33)) * .75) + .010 * exp(-d1 * .15));
  }
  /* the yellow ribbon, moved by the synths (scene.c sc_ribbon) */
  float yr = .335 + .055 * sin(az * 2.3 + .6) + (.004 + .020 * uSum.x) * sin(az * 24. - uTime.x * 5.5) * cos(az * 1.5);
  float dr = abs(el - yr) / sqrt(1. + pow(.127 * cos(az * 2.3 + .6), 2.)), rw = max(.0013, uSize.z * .8);
  c += LAMP * (.62 * exp(-dr * dr / (rw * rw)) + (.018 + .10 * uSum.x) * exp(-dr * 105.));
  o = vec4(c, 1.);
}`;
  /* a heap by itself, made once: its height and slopes, its gullies; its rock. q: from the middle (0) to the foot (1) */
  const BAKE_F = `uniform float uSeed; in vec3 vD; layout(location = 0) out vec4 o0; layout(location = 1) out vec4 o1;
float fine(vec3 p) {
  ivec3 i = ivec3(floor(p)); vec3 f = fract(p); f = f * f * f * (f * (f * 6. - 15.) + 10.);
  return mix(mix(mix(h1(i), h1(i + ivec3(1, 0, 0)), f.x), mix(h1(i + ivec3(0, 1, 0)), h1(i + ivec3(1, 1, 0)), f.x), f.y),
             mix(mix(h1(i + ivec3(0, 0, 1)), h1(i + ivec3(1, 0, 1)), f.x), mix(h1(i + ivec3(0, 1, 1)), h1(i + ivec3(1, 1, 1)), f.x), f.y), f.z);
}
float me;
float heap(vec2 q, out float g) {
  float r = length(q); vec2 u = r > 1e-4 ? q / r : vec2(1., 0.);
  float d = sqrt(r * r + .0064) - .08, h = 1. - d * 1.04;
  h = .5 * (h + sqrt(h * h + .0080)) - .036;
  me = fine(vec3(u * 2.4 + uSeed * 3.1, r * 3.1)) - .5;
  vec3 p = vec3(u * 5.6 + uSeed * 7.3, r * 1.5); p.xy += vec2(-u.y, u.x) * me * 1.5 * r;
  float a = 1. - abs(2. * fine(p) - 1.), b = 1. - abs(2. * fine(vec3(p.xy * 2.4 + 5., p.z * 1.6 + 9.)) - 1.), c = 1. - abs(2. * fine(vec3(p.xy * 5.1 + 2., p.z * 2. + 4.)) - 1.);
  g = (pow(smoothstep(.52, 1., a), 1.6) * .85 + pow(smoothstep(.58, 1., b), 1.5) * .45 + pow(smoothstep(.6, 1., c), 1.5) * .18) * smoothstep(.05, .36, r) * (1. - .55 * smoothstep(.78, 1.02, r));
  return h - g * .078 + (fine(vec3(q * 8., uSeed)) - .5) * .022 * smoothstep(0., .25, r) + (fine(vec3(q * 34., uSeed + 3.)) - .5) * .013 + (fine(vec3(q * 88., uSeed + 5.)) - .5) * .0058;
}
vec3 rock(float k) {                    /* the seven rocks of scene.c */
  int i = int(mod(floor(k), 7.));
  vec3 c = i == 0 ? vec3(176, 88, 58) : i == 1 ? vec3(122, 112, 112) : i == 2 ? vec3(196, 119, 79) : i == 3 ? vec3(92, 80, 86) : i == 4 ? vec3(150, 82, 60) : i == 5 ? vec3(168, 104, 72) : vec3(74, 63, 69);
  return pow(c / 255., vec3(2.2));
}
void main() {
  vec2 q = vD.xy * 1.1; float g, gx, e = 1.1 / 512.;
  float h = heap(q, g), r = length(q), m0 = me; vec2 u = r > 1e-4 ? q / r : vec2(1., 0.);
  o0 = vec4(h, (heap(q + vec2(e, 0.), gx) - heap(q - vec2(e, 0.), gx)) / (2. * e), (heap(q + vec2(0., e), gx) - heap(q - vec2(0., e), gx)) / (2. * e), g);
  float k = fine(vec3(u * 8.5 + uSeed * 5., r * .9 + m0 * 1.2)) * 13. + uSeed * 3., f = fract(k);
  vec3 c = mix(rock(k), rock(k + 1.), smoothstep(.25, .75, f));
  c = mix(c, vec3(dot(c, vec3(.33))) * vec3(1.05, .98, .95), .34 + .3 * fine(vec3(q * 11., uSeed + 8.)));
  c *= .62 + .76 * fine(vec3(u * 24. + uSeed, r * 2.2 + m0 * 2.));
  c *= (1. + .13 * sin(h * 85. + 9. * fine(vec3(u * 4., uSeed)))) * (.70 + .6 * fine(vec3(q * 46., uSeed + 6.)));
  c = mix(c, vec3(.062, .050, .062), smoothstep(.36, .07, r) * .82);
  c *= mix(1., .42, clamp(g, 0., 1.)) * (.80 + .4 * fine(vec3(q * 120., uSeed)));
  o1 = vec4(sqrt(c), 1.);
}`;
  const HEAP_V = `layout(location = 0) in vec2 aG; layout(location = 1) in vec4 iA; layout(location = 2) in vec4 iB; uniform sampler2DArray uBake;
out vec2 vQ; out vec3 vP; flat out vec4 vA; flat out vec4 vB;
void main() {
  float a = aG.x * 6.2831853, r = aG.y * (.35 + .65 * aG.y) * 1.08; vec2 q = vec2(cos(a), sin(a)) * r;
  int t = int(iB.x); float grow = iA.z * (.86 + .15 * uLv[t].z);
  float h = textureLod(uBake, vec3(q / 2.2 + .5, iB.y), aG.x < 0. ? 1. : 0.).x;
  float cs = cos(iB.z), sn = sin(iB.z);
  vec3 p = vec3(iA.x + (q.x * cs - q.y * sn) * iA.w, h * grow - .2, iA.y + (q.x * sn + q.y * cs) * iA.w);
  vQ = q; vP = p; vA = vec4(iA.xy, grow, iA.w); vB = iB; gl_Position = project(p);
}`;
  const LIGHT = `
vec3 light(vec3 n) {                    /* the moon ahead, the sky, and as in the scene: light from the left */
  return vec3(.50, .60, .90) * .62 * max(dot(n, MOON), 0.) + vec3(.50, .50, .62) * .80 * pow(max(dot(n, normalize(vec3(-.86, .42, -.30))), 0.), 1.2)
       + vec3(.026, .036, .070) * (1.3 + n.y) + vec3(1., .36, .12) * .10 * max(n.z, 0.);
}
`;
  const HEAP_F = LIGHT + `in vec2 vQ; in vec3 vP; flat in vec4 vA; flat in vec4 vB; out vec4 o; uniform sampler2DArray uBake, uRock;
void main() {
  if (vP.y < (uCam.w < 0. ? 0. : -.3)) discard;
  vec3 uv = vec3(vQ / 2.2 + .5, vB.y); vec4 b = texture(uBake, uv); vec3 al = texture(uRock, uv).rgb; al *= al;
  int t = int(vB.x); float cs = cos(vB.z), sn = sin(vB.z), k = vA.z / vA.w, r = length(vQ);
  vec2 s = b.yz * k; s = vec2(s.x * cs - s.y * sn, s.x * sn + s.y * cs);
  vec3 to = vP - uCam.xyz, n = normalize(vec3(-s.x, 1., -s.y)), v = -normalize(to);
  float g = clamp(b.w, 0., 1.2), near = 1. - smoothstep(30., 110., length(to));
  if (near > 0.) {                     /* (close by: grit) */
    float a = noise(vP * 1.9), d = noise(vP * 5.3), f = noise(vP * 13.7) * noise(vP * 7.9); al *= 1. + near * (a * .5 + d * .8 + f * 1.3 - .97);
    n = normalize(n + near * (.55 * (vec3(noise(vP * 3.1 + 9.), .5, noise(vP * 3.1 + 27.)) - .5) + .6 * (vec3(noise(vP * 9.1 + 9.), .5, noise(vP * 9.1 + 27.)) - .5)));
  }
  vec3 c = al * light(n) * 1.25;
  /* the notes: each a ring of light running down the gullies, from its height (a drum from the top) */
  bool syn = t < 4; float e = 0., sm = 0.;
  for (int i = 0; i < 4; i++) {
    vec4 q = uNote[t * 4 + i]; float at = (syn ? mix(.62, .04, clamp(q.z, 0., 1.)) : 0.) + q.x * (syn ? .42 : 1.25), w = (syn ? .040 : .045) + q.x * .035;
    float x = (r - at) / (r > at ? w : w * 2.4), y = q.y * exp(-x * x) * exp(-q.x * (syn ? 1.6 : 2.9));
    e += y * y;
  }
  e = sqrt(e); vec3 hue = uHue[t].rgb; hue = mix(vec3(dot(hue, vec3(.3, .5, .2))), hue, 1.12); float lv = uLv[t].x, slow = uLv[t].y, ember = .5 + .5 * noise(vec3(vQ * 14., uTime.x * .35 + vB.y));
  float vein = pow(clamp(g, 0., 1.), 2.2) * 1.15;
  float x = vein * (e * (2.0 + 1.6 * ember) + slow * .34 * ember * (1. - r * .5));
  c += hue * (1.15 * (1. - exp(-x * 1.1)) + .010 * vein * ember);      /* (never so bright that its colour is lost) */
  c += hue * al * (e * .75 + slow * .10);
  c += hue * pow(1. - max(dot(n, v), 0.), 4.) * (.006 + .13 * slow) * smoothstep(1., .5, r);
  c += (hue + .06) * exp(-r * r * 260.) * lv * 1.3;
  c += vec3(1., .40, .11) * shock(length(to.xz)) * (vein * .85 + al * .9 + .008);      /* (the kick's wave goes through them) */
  float foot = smoothstep(2.6, .1, vP.y); c = mix(c, vec3(.020, .022, .030) + c * .25, foot * .8);
  o = vec4(fog(c, to), 1.);
}`;
  /* the mines: thin boxes and walls; windows, lamps */
  const MINE_V = `layout(location = 0) in vec3 aP; layout(location = 1) in vec3 aN; layout(location = 2) in vec4 aC; layout(location = 3) in vec3 aH; uniform vec4 uAt;
out vec3 vP, vN; out vec4 vC;
void main() {
  vec3 p = aP, n = aN;                  /* aH: a sheave's middle and its turning */
  if (aH.z != 0.) { float a = uTime.y * .7853982 * aH.z, c = cos(a), s = sin(a); vec2 d = p.xy - aH.xy; p.xy = aH.xy + vec2(d.x * c - d.y * s, d.x * s + d.y * c); n.xy = vec2(n.x * c - n.y * s, n.x * s + n.y * c); }
  p *= abs(uAt.w); p.x *= sign(uAt.w); n.x *= sign(uAt.w);
  vP = p + vec3(uAt.x, uAt.y, uAt.z); vN = n; vC = aC; gl_Position = project(vP);
}`;
  const MINE_F = LIGHT + `in vec3 vP, vN; in vec4 vC; out vec4 o;
void main() {
  if (vP.y < 0. && uCam.w < 0.) discard;
  vec3 to = vP - uCam.xyz, n = normalize(vN); if (dot(n, to) > 0.) n = -n;
  vec3 c = vC.rgb * (light(n) + vec3(.06, .08, .14) * pow(1. - abs(dot(n, normalize(to))), 2.));
  if (vC.a > .75) { float ph = fract(uTime.y * .5 + vC.r); c = vec3(1., .05, .02) * (.10 + 9. * exp(-ph * 3.2)); }
  else if (vC.a > .25) c = LAMP * vec3(1., .82, 1.8) * (.22 + .10 * sin(uTime.x * (1. + vC.r * 3.) + vC.g * 40.) + 2.2 * uLv[7].x * step(.35, fract(vC.b * 7. + floor(uTime.y)*.37)));
  o = vec4(fog(c, to), 1.);
}`;
  const SPARK_V = `layout(location = 0) in vec4 aP; layout(location = 1) in vec4 aV; layout(location = 2) in vec4 aC; uniform vec4 uG; out vec3 vC;
void main() {                           /* thrown at aP.w, for aV.w seconds; aC.w: its size, under 0 a lantern (no weight); uG: the fall, the floor */
  float a = uTime.x - aP.w, k = a / aV.w; bool lan = aC.w < 0.; gl_PointSize = 0.; gl_Position = vec4(2., 2., 2., 1.); vC = vec3(0.);
  if (a < 0. || k >= 1.) return;
  float dr = lan ? a : (1. - exp(-a * 1.3)) / 1.3; vec3 p = aP.xyz + aV.xyz * dr;
  if (!lan) { p += uG.xyz * a * a; if (p.y < uG.w) return; } else p.x += .5 * sin(a * 1.7 + aP.x * 3.);
  float w = dot(p - uCam.xyz, uF.xyz); if (w < 1.) return;
  float px = abs(aC.w) / (w * uSize.z), f = lan ? smoothstep(0., .06, k) * pow(1. - k, 1.4) : (1. - k) * (1. - k);
  vC = aC.rgb * f * min(px * px * .6, 1.) * exp(-w * .0030); gl_PointSize = clamp(px * 2., 1.8, 60.); gl_Position = project(p);
}`;
  const POINT_F = `in vec3 vC; out vec4 o; void main() { vec2 p = gl_PointCoord * 2. - 1.; float d = dot(p, p); o = vec4(vC * (exp(-d * 9.) * 1.6 + exp(-d * 2.6) * .28) * smoothstep(1., .7, d), 0.); }`;
  /* the picture: the glow round the lights, the film */
  const POST_V = `#version 300 es
out vec2 vU; void main() { vec2 p = vec2(gl_VertexID == 1 ? 3. : -1., gl_VertexID == 2 ? 3. : -1.); vU = p * .5 + .5; gl_Position = vec4(p, 0., 1.); }`;
  const DOWN_F = `#version 300 es
precision highp float; in vec2 vU; out vec4 o; uniform sampler2D uT; uniform vec2 uPx; uniform float uFirst;
vec3 s(float x, float y) { vec3 c = min(textureLod(uT, vU + uPx * vec2(x, y), 0.).rgb, 24.); return uFirst > 0. ? c * smoothstep(.10, .55, max(c.r, max(c.g, c.b))) / (1. + .12 * max(c.r, max(c.g, c.b))) : c; }
void main() { o = vec4((s(0., 0.) * 4. + s(-1., -1.) * 2. + s(1., -1.) * 2. + s(-1., 1.) * 2. + s(1., 1.) * 2. + s(-2., 0.) + s(2., 0.) + s(0., -2.) + s(0., 2.)) / 16., 1.); }`;
  const UP_F = `#version 300 es
precision highp float; in vec2 vU; out vec4 o; uniform sampler2D uT; uniform vec2 uPx; uniform float uK;
vec3 s(float x, float y) { return textureLod(uT, vU + uPx * vec2(x, y), 0.).rgb; }
void main() { o = vec4((s(-1., -1.) + s(1., -1.) + s(-1., 1.) + s(1., 1.) + 2. * (s(-1., 0.) + s(1., 0.) + s(0., -1.) + s(0., 1.)) + 4. * s(0., 0.)) / 16. * uK, 1.); }`;
  const FILM_F = `#version 300 es
precision highp float; in vec2 vU; out vec4 o; uniform sampler2D uT, uB; uniform vec4 uK; uniform float uG;
float n(vec2 p) { return fract(52.9829189 * fract(dot(p, vec2(.06711056, .00583715)))); }
void main() {
  vec3 c = textureLod(uT, vU, 0.).rgb + textureLod(uB, vU, 0.).rgb * uG;
  vec2 q = vU - .5; c *= 1. - .85 * dot(q, q);
  c *= uK.y; c = c * (2.51 * c + .03) / (c * (2.43 * c + .59) + .14);
  c = mix(vec3(dot(c, vec3(.2126, .7152, .0722))), c, 1.22);      /* (the film pales what is bright: its colour back) */
  c = pow(clamp(c, 0., 1.), vec3(1. / 2.2)); c = mix(c, c * c * (3. - 2. * c), .28);
  if (uK.x > .5) {                      /* AMBER MONO (app/glo.c mono_set) */
    float l = clamp((dot(c, vec3(.30, .56, .14)) - .02) * 1.2, 0., 1.); vec3 h = vec3(1., .69, .157);
    c = l < .5 ? mix(h * .05, h, l * 2.) : mix(h, h + (1. - h) * .82, l * 2. - 1.);
  }
  o = vec4(c * uK.w + (n(gl_FragCoord.xy + uK.z) - .5) * .012, 1.);   /* (uK.w: the dark between two scenes) */
}`;

  /* ---------------------------------------------------------------- the machine */
  const P = {}, V = {}, T = {}, B = {}, U = new Float32Array(240);
  let gl, ubo, W = 0, H = 0, RW = 0, RH = 0, samples = 1, t0 = 0;
  const SP_N = 6000, SP = new Float32Array(SP_N * 12); let spAt = 0, spLo = SP_N, spHi = 0;

  function program(v, f, feed) {
    const p = gl.createProgram(), sh = [[gl.VERTEX_SHADER, v], [gl.FRAGMENT_SHADER, f]].map(([k, s]) => { const x = gl.createShader(k); gl.shaderSource(x, s.startsWith('#version') ? s : HEAD + s); gl.compileShader(x); gl.attachShader(p, x); return [x, s]; });
    if (feed) gl.transformFeedbackVaryings(p, feed, gl.SEPARATE_ATTRIBS);
    gl.linkProgram(p);
    if (!gl.getProgramParameter(p, gl.LINK_STATUS)) throw new Error(sh.map(([x]) => gl.getShaderInfoLog(x)).join('\n') + gl.getProgramInfoLog(p));
    const u = {}, n = gl.getProgramParameter(p, gl.ACTIVE_UNIFORMS);
    for (let i = 0; i < n; i++) { const a = gl.getActiveUniform(p, i), k = a.name.replace(/\[0\]$/, ''), l = gl.getUniformLocation(p, a.name); if (l) u[k] = l; }
    const b = gl.getUniformBlockIndex(p, 'Frame'); if (b !== gl.INVALID_INDEX) gl.uniformBlockBinding(p, b, 0);
    return { p, u };
  }
  function buffer(data, use) { const b = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, b); gl.bufferData(gl.ARRAY_BUFFER, data, use || gl.STATIC_DRAW); return b; }
  function attr(i, n, stride, at, div) { gl.enableVertexAttribArray(i); gl.vertexAttribPointer(i, n, gl.FLOAT, false, stride * 4, at * 4); if (div) gl.vertexAttribDivisor(i, div); }
  function grid(nx, ny, f) {                              /* a sheet of nx by ny squares: its points f(x 0..1, y 0..1), its triangles */
    const p = [], ix = [];
    for (let y = 0; y <= ny; y++) for (let x = 0; x <= nx; x++) p.push(...f(x / nx, y / ny));
    for (let y = 0; y < ny; y++) for (let x = 0; x < nx; x++) { const a = y * (nx + 1) + x, b = a + nx + 1; ix.push(a, b, a + 1, a + 1, b, b + 1); }
    return [new Float32Array(p), new Uint32Array(ix)];
  }
  function sheet(g, more) {
    const v = gl.createVertexArray(); gl.bindVertexArray(v); buffer(g[0]); attr(0, 2, 2, 0);
    if (more) more();
    gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, g[1], gl.STATIC_DRAW); gl.bindVertexArray(null);
    return { v, n: g[1].length };
  }

  const STEEL = lin([104, 112, 122]);
  function mesher() {                                     /* walls and beams: place, normal, colour and kind (.5 a window, 1 a lamp), a wheel's hub */
    const o = [], sub = (a, b) => a.map((v, i) => v - b[i]);
    const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], unit = (a) => { const l = Math.hypot(...a) || 1; return a.map((v) => v / l); };
    const quad = (a, b, c, d, col, kind = 0, hub = [0, 0, 0]) => { const n = unit(cross(sub(b, a), sub(d, a))); for (const p of [a, b, c, a, c, d]) o.push(...p, ...n, ...col, kind, ...hub); };
    const beam = (a, b, w, col = STEEL, hub) => {
      const d = unit(sub(b, a)), s = unit(cross(d, Math.abs(d[1]) > .9 ? [0, 0, 1] : [0, 1, 0])), u = cross(s, d), at = (p, i, j) => p.map((v, k) => v + (s[k] * i + u[k] * j) * w / 2);
      for (const [i, j, k, l] of [[-1, -1, 1, -1], [1, -1, 1, 1], [1, 1, -1, 1], [-1, 1, -1, -1]]) quad(at(a, i, j), at(a, k, l), at(b, k, l), at(b, i, j), col, 0, hub);
    };
    const lamp = (x, y, z, w, ph) => { for (const [a, b] of [[[1, 0, 0], [0, 1, 0]], [[0, 0, 1], [0, 1, 0]], [[1, 0, 0], [0, 0, 1]]]) quad(...[[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([i, j]) => [x + (a[0] * i + b[0] * j) * w, y + (a[1] * i + b[1] * j) * w, z + (a[2] * i + b[2] * j) * w]), [ph, 0, 0], 1); };
    return { o, quad, beam, lamp };
  }
  function mine() {                                       /* the classic headframe, its winding house (docs/brand/sprites), the chimney */
    const { o, quad, beam, lamp } = mesher(), RED = lin([150, 52, 34]), BRICK = lin([140, 58, 44]), ROOF = lin([112, 120, 130]);
    const wd = (y) => 3.4 - 1.5 * y / 31;                  /* the tower's half width at a height */
    for (const x of [-1, 1]) for (const z of [-1, 1]) beam([x * wd(0), -1, z * wd(0)], [x * wd(31), 31, z * wd(31)], .5);
    for (let k = 0; k < 7; k++) {
      const y = k * 31 / 7, y2 = y + 31 / 7, a = wd(y), b = wd(y2);
      for (const s of [-1, 1]) {
        beam([-b, y2, s * b], [b, y2, s * b], .34); beam([s * b, y2, -b], [s * b, y2, b], .34);
        beam([-a, y, s * a], [b, y2, s * b], .2); beam([a, y, s * a], [-b, y2, s * b], .2);
        beam([s * a, y, -a], [s * b, y2, b], .2); beam([s * a, y, a], [s * b, y2, -b], .2);
      }
    }
    for (const z of [-1.6, 1.6]) {                         /* the back legs to the winding house's side, the platforms, the crane on top */
      beam([1.2, 33, z], [19, -1, z * 2.4], .62); beam([-3.2, 31.2, z * 1.3], [4.2, 31.2, z * 1.3], .5); beam([1, 23, z * 1.3], [8.2, 23, z * 1.3], .5);
      beam([-1.6, 31, z], [-1.6, 39, z], .3); beam([3, 31, z], [3, 39, z], .3); beam([-3, 39, z], [4.6, 39, z], .42); beam([-1.6, 35, z], [3, 39, z], .18); beam([3, 35, z], [-1.6, 39, z], .18);
    }
    beam([19, .2, -4], [19, .2, 4], .8);
    for (const [hx, hy, r, s] of [[.6, 33.4, 3.1, 1], [5.6, 25, 2.9, -1.25]]) {          /* the sheaves, turning in time */
      const hub = [hx, hy, s], at = (a, q, z) => [hx + Math.cos(a) * q, hy + Math.sin(a) * q, z];
      for (let i = 0; i < 28; i++) beam(at(i * Math.PI / 14, r, 0), at((i + 1) * Math.PI / 14, r, 0), .36, RED, hub);
      for (let i = 0; i < 8; i++) beam([hx, hy, 0], at(i * Math.PI / 4, r, 0), .2, RED, hub);
      beam([hx - Math.sign(s) * .2, hy + r, 0], [30.5, s > 0 ? 9.5 : 8, 0], .12, lin([92, 106, 142]));
    }
    const X = 30, L = 19, D = 5, hh = 8, top = 12.4;       /* the winding house: its gable to the headframe */
    quad([X, -1, -D], [X + L, -1, -D], [X + L, hh, -D], [X, hh, -D], BRICK); quad([X, -1, D], [X + L, -1, D], [X + L, hh, D], [X, hh, D], BRICK);
    for (const x of [X, X + L]) { quad([x, -1, -D], [x, -1, D], [x, hh, D], [x, hh, -D], BRICK); quad([x, hh, -D], [x, hh, D], [x, top, 0], [x, top, 0], BRICK); }
    for (const z of [-1, 1]) quad([X - .8, hh - .5, z * (D + .7)], [X + L + .8, hh - .5, z * (D + .7)], [X + L + .8, top + .2, 0], [X - .8, top + .2, 0], ROOF);
    for (let i = 0; i < 5; i++) for (const z of [-1, 1]) { const x = X + 1.9 + i * 3.4; quad([x, 2, z * (D + .06)], [x + 1.7, 2, z * (D + .06)], [x + 1.7, 6.4, z * (D + .06)], [x, 6.4, z * (D + .06)], [rnd(i * 3 + 1), rnd(i * 5 + 2), rnd(i * 7 + z + 3)], .5); }
    for (const z of [-2.6, 1]) quad([X - .06, 2, z], [X - .06, 2, z + 1.6], [X - .06, 6.4, z + 1.6], [X - .06, 6.4, z], [.3, .6, .1 * z + .5], .5);
    const cx = 56, ch = 34, ring = (y, a) => [cx + Math.cos(a) * (2.1 - y / ch * .9), y, Math.sin(a) * (2.1 - y / ch * .9)];      /* the chimney: brick, white bands at its top */
    for (let k = 0; k < 12; k++) for (let i = 0; i < 12; i++) { const y = k * ch / 12, a = i * Math.PI / 6, b = a + Math.PI / 6; quad(ring(y - (k ? 0 : 1), a), ring(y - (k ? 0 : 1), b), ring(y + ch / 12, b), ring(y + ch / 12, a), k > 6 && k % 2 ? lin([200, 200, 194]) : BRICK); }
    lamp(-2.8, 39.5, 0, .24, 0); lamp(4.4, 39.5, 0, .24, 0); lamp(cx, ch + .4, 0, .24, .5);
    return new Float32Array(o);
  }

  St.start = function (cv) {
    gl = cv.getContext('webgl2', { antialias: false, alpha: false, powerPreference: 'high-performance', preserveDrawingBuffer: false });
    if (!gl) return 'webgl';
    St.gl = gl; St.canvas = cv;
    if (!gl.getExtension('EXT_color_buffer_float') && !gl.getExtension('EXT_color_buffer_half_float')) return 'float';
    const an = gl.getExtension('EXT_texture_filter_anisotropic');
    Object.assign(P, { sky: program(SKY_V, SKY_F), heap: program(HEAP_V, HEAP_F), mine: program(MINE_V, MINE_F), spark: program(SPARK_V, POINT_F),
      down: program(POST_V, DOWN_F), up: program(POST_V, UP_F), film: program(POST_V, FILM_F), bake: program(SKY_V, BAKE_F) });
    ubo = gl.createBuffer(); gl.bindBuffer(gl.UNIFORM_BUFFER, ubo); gl.bufferData(gl.UNIFORM_BUFFER, U.byteLength, gl.DYNAMIC_DRAW); gl.bindBufferBase(gl.UNIFORM_BUFFER, 0, ubo);
    const ss = gl.getInternalformatParameter(gl.RENDERBUFFER, gl.RGBA16F, gl.SAMPLES); samples = ss && ss.length ? Math.min(St.samples || 4, ss[0]) : 1;

    const nz = new Uint8Array(256 * 256 * 2), at = (x, y) => Math.floor(rnd((y & 255) * 256 + (x & 255) + 77) * 256);
    for (let y = 0; y < 256; y++) for (let x = 0; x < 256; x++) { nz[(y * 256 + x) * 2] = at(x, y); nz[(y * 256 + x) * 2 + 1] = at(x + 37, y + 17); }
    T.noise = gl.createTexture(); gl.activeTexture(gl.TEXTURE3); gl.bindTexture(gl.TEXTURE_2D, T.noise); gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RG8, 256, 256, 0, gl.RG, gl.UNSIGNED_BYTE, nz);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR); gl.activeTexture(gl.TEXTURE0);
    for (const s of St.scenes) s.start();
    for (const k in P) if (P[k].u.uNoise) { gl.useProgram(P[k].p); gl.uniform1i(P[k].u.uNoise, 3); }

    /* eight heaps, made once: each a layer */
    const N = 1024, arr = (f) => { const t = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D_ARRAY, t); gl.texStorage3D(gl.TEXTURE_2D_ARRAY, 11, f, N, N, 8); gl.texParameteri(gl.TEXTURE_2D_ARRAY, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR);
      for (const k of [gl.TEXTURE_WRAP_S, gl.TEXTURE_WRAP_T]) gl.texParameteri(gl.TEXTURE_2D_ARRAY, k, gl.CLAMP_TO_EDGE); if (an) gl.texParameterf(gl.TEXTURE_2D_ARRAY, an.TEXTURE_MAX_ANISOTROPY_EXT, 8); return t; };
    T.bake = arr(gl.RGBA16F); T.rock = arr(gl.RGBA8);
    const fb = gl.createFramebuffer(); gl.bindFramebuffer(gl.FRAMEBUFFER, fb); gl.viewport(0, 0, N, N); gl.disable(gl.DEPTH_TEST);
    U.fill(0); U[16] = 1; U[21] = 1; U[26] = 1; push();   /* (the axes: the square itself) */
    V.none = gl.createVertexArray(); gl.bindVertexArray(V.none); gl.useProgram(P.bake.p); gl.drawBuffers([gl.COLOR_ATTACHMENT0, gl.COLOR_ATTACHMENT1]);
    for (let i = 0; i < 8; i++) {
      gl.framebufferTextureLayer(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, T.bake, 0, i); gl.framebufferTextureLayer(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT1, T.rock, 0, i);
      gl.uniform1f(P.bake.u.uSeed, i + 1); gl.drawArrays(gl.TRIANGLES, 0, 3);
    }
    gl.deleteFramebuffer(fb);
    for (const t of [T.bake, T.rock]) { gl.bindTexture(gl.TEXTURE_2D_ARRAY, t); gl.generateMipmap(gl.TEXTURE_2D_ARRAY); }

    B.near = buffer(new Float32Array(8 * 40), gl.DYNAMIC_DRAW); B.mid = buffer(new Float32Array(8 * 40), gl.DYNAMIC_DRAW); B.far = buffer(new Float32Array(8 * 40), gl.DYNAMIC_DRAW);
    const heap = (b) => () => { gl.bindBuffer(gl.ARRAY_BUFFER, b); attr(1, 4, 8, 0, 1); attr(2, 4, 8, 4, 1); };
    V.near = sheet(grid(176, 56, (x, y) => [x, y]), heap(B.near)); V.far = sheet(grid(72, 22, (x, y) => [x, y]), heap(B.far)); V.mid = sheet(grid(88, 28, (x, y) => [x, y]), heap(B.mid));
    const m = mine(); V.mine = gl.createVertexArray(); gl.bindVertexArray(V.mine); buffer(m); attr(0, 3, 13, 0); attr(1, 3, 13, 3); attr(2, 4, 13, 6); attr(3, 3, 13, 10); V.mineN = m.length / 13;
    SP.fill(0); for (let i = 0; i < SP_N; i++) SP[i * 12 + 3] = -1e6;
    B.spark = buffer(SP, gl.DYNAMIC_DRAW); V.spark = gl.createVertexArray(); gl.bindVertexArray(V.spark); gl.bindBuffer(gl.ARRAY_BUFFER, B.spark); attr(0, 4, 12, 0); attr(1, 4, 12, 4); attr(2, 4, 12, 8);
    gl.bindVertexArray(null);
    return '';
  };

  function push() { gl.bindBuffer(gl.UNIFORM_BUFFER, ubo); gl.bufferSubData(gl.UNIFORM_BUFFER, 0, U); }
  function tex(w, h) { const t = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D, t); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.RGBA16F, w, h); for (const [k, v] of [[gl.TEXTURE_MIN_FILTER, gl.LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, k, v); return t; }
  function target(w, h, ms, depth) {                      /* a picture to draw into: many samples a pixel (ms), or a texture */
    const f = gl.createFramebuffer(), r = { f, w, h, own: [] }; gl.bindFramebuffer(gl.FRAMEBUFFER, f);
    const rb = (fmt, at) => { const b = gl.createRenderbuffer(); gl.bindRenderbuffer(gl.RENDERBUFFER, b); if (ms > 1) gl.renderbufferStorageMultisample(gl.RENDERBUFFER, ms, fmt, w, h); else gl.renderbufferStorage(gl.RENDERBUFFER, fmt, w, h); gl.framebufferRenderbuffer(gl.FRAMEBUFFER, at, gl.RENDERBUFFER, b); r.own.push(b); };
    if (ms > 1) rb(gl.RGBA16F, gl.COLOR_ATTACHMENT0); else { r.t = tex(w, h); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, r.t, 0); }
    if (depth) rb(gl.DEPTH_COMPONENT24, gl.DEPTH_ATTACHMENT);
    return r;
  }
  function gone(r) { if (!r) return; gl.deleteFramebuffer(r.f); if (r.t) gl.deleteTexture(r.t); r.own.forEach((b) => gl.deleteRenderbuffer(b)); }
  function size() {
    const cv = St.canvas, w = Math.max(2, Math.round(cv.clientWidth * (window.devicePixelRatio || 1))), h = Math.max(2, Math.round(cv.clientHeight * (window.devicePixelRatio || 1)));
    const k = Math.min(1, Math.sqrt(2560 * 1440 / (w * h))) * St.scale, a = Math.max(2, Math.round(w * k)), b = Math.max(2, Math.round(h * k));
    if (a === W && b === H) return;
    W = a; H = b; cv.width = W; cv.height = H; RW = Math.max(2, W >> 1); RH = Math.max(2, H >> 1);
    [T.ms, T.full, T.refl, ...(T.glow || [])].forEach(gone);
    T.ms = target(W, H, samples, true); T.full = target(W, H, 1, false); T.refl = target(RW, RH, 1, true); T.glow = [];
    for (let i = 0, x = W, y = H; i < 6; i++) { x = Math.max(2, x >> 1); y = Math.max(2, y >> 1); T.glow.push(target(x, y, 1, false)); }
  }

  /* ---------------------------------------------------------------- what the scenes share */
  const grow = new Float32Array(8), vel = new Float32Array(8), HL = HUE.map(lin);
  function spark(p, v, life, c, s, at) {                  /* p: with the scene's origin taken off already */
    SP.set([p[0], p[1], p[2], at, v[0], v[1], v[2], life, c[0], c[1], c[2], s], spAt * 12);
    spLo = Math.min(spLo, spAt); spHi = Math.max(spHi, spAt + 1); spAt = (spAt + 1) % SP_N;
  }
  function shift(d) { for (let i = 0; i < SP_N; i++) SP[i * 12 + 2] -= d; spLo = 0; spHi = SP_N; }
  function setHeaps(near, mid, far, org) {                /* the heaps to draw: finely, less so, far off */
    [[B.near, near], [B.mid, mid], [B.far, far]].forEach(([b, l]) => {
      const d = new Float32Array(l.length * 8);
      l.forEach((q, i) => d.set([q.x, q.z - org, q.h, q.R, q.t, q.seed, q.a, 0], i * 8));
      gl.bindBuffer(gl.ARRAY_BUFFER, b); gl.bufferSubData(gl.ARRAY_BUFFER, 0, d);
    });
    V.nearN = near.length; V.midN = mid.length; V.farN = far.length;
  }
  function drawHeaps() {
    bind(0, gl.TEXTURE_2D_ARRAY, T.bake); bind(1, gl.TEXTURE_2D_ARRAY, T.rock);
    gl.useProgram(P.heap.p); gl.uniform1i(P.heap.u.uBake, 0); gl.uniform1i(P.heap.u.uRock, 1);
    for (const [v, n] of [[V.near, V.nearN], [V.mid, V.midN], [V.far, V.farN]]) { gl.bindVertexArray(v.v); gl.drawElementsInstanced(gl.TRIANGLES, v.n, gl.UNSIGNED_INT, 0, n); }
  }
  function drawSky() { gl.useProgram(P.sky.p); gl.bindVertexArray(V.none); gl.drawArrays(gl.TRIANGLES, 0, 3); }
  function lights(on) { if (on) { gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE); gl.depthMask(false); } else { gl.depthMask(true); gl.disable(gl.BLEND); } }
  function drawSparks(fall, floor) { gl.useProgram(P.spark.p); gl.uniform4f(P.spark.u.uG, fall[0], fall[1], fall[2], floor); gl.bindVertexArray(V.spark); gl.drawArrays(gl.POINTS, 0, SP_N); }
  function bind(unit, kind, t) { gl.activeTexture(gl.TEXTURE0 + unit); gl.bindTexture(kind, t); }
  function frame(w, h, mirror, cam) {
    const M = Music, t = M.now(), z = cam.z - cam.org, cy = Math.cos(cam.yaw), sy = Math.sin(cam.yaw), cp = Math.cos(cam.pitch), sp = Math.sin(cam.pitch), cr = Math.cos(cam.roll), sr = Math.sin(cam.roll);
    const asp = W / H, ty = Math.tan(cam.fov * (asp < 1 ? 1.3 : 1) - (St.calmMotion ? 0 : .006 * St.kick)), tx = ty * asp;
    const f = [sy * cp, sp, cy * cp], r0 = [cy, 0, -sy], u0 = [f[1] * r0[2] - f[2] * r0[1], f[2] * r0[0] - f[0] * r0[2], f[0] * r0[1] - f[1] * r0[0]];
    const r = r0.map((v, i) => v * cr + u0[i] * sr), u = u0.map((v, i) => v * cr - r0[i] * sr), c = [cam.x, cam.y, z], n = .6, F = 1400, a = (F + n) / (F - n), b = -2 * F * n / (F - n), dot = (p) => p[0] * c[0] + p[1] * c[1] + p[2] * c[2];
    for (let i = 0; i < 3; i++) { U[i * 4] = r[i] / tx; U[i * 4 + 1] = u[i] / ty; U[i * 4 + 2] = f[i] * a; U[i * 4 + 3] = f[i]; }
    U[12] = -dot(r) / tx; U[13] = -dot(u) / ty; U[14] = -dot(f) * a + b; U[15] = -dot(f);
    U.set([r[0] * tx, r[1] * tx, r[2] * tx, 0, u[0] * ty, u[1] * ty, u[2] * ty, 0, ...f, 0, ...c, mirror ? -1 : 1], 16);
    const tk = M.tracks, syn = Math.min(1, .45 * (tk[0].slow + tk[1].slow + tk[2].slow + tk[3].slow));
    U.set([t - t0, M.beat % 4096, St.kick, St.calm, w, h, 2 * ty / h, St.calmMotion ? .25 : 1, syn, tk[6].slow, tk[1].slow, tk[3].slow, cam.px || 0, cam.pz || 0, cam.org, 0], 32);
    for (let i = 0; i < 8; i++) {
      U.set([tk[i].lv, tk[i].slow, grow[i], 0], 48 + i * 4); U.set([...HL[i], 1], 80 + i * 4);
      for (let j = 0; j < 4; j++) { const q = tk[i].last[j]; U.set([Math.min(1e3, Math.max(0, t - q.t)), q.v, q.p, 0], 112 + (i * 4 + j) * 4); }
    }
    push();
  }
  function pass(p, to, from, set) {
    gl.bindFramebuffer(gl.FRAMEBUFFER, to ? to.f : null); gl.viewport(0, 0, to ? to.w : W, to ? to.h : H); gl.useProgram(p.p);
    bind(0, gl.TEXTURE_2D, from.t); gl.uniform1i(p.u.uT, 0); if (p.u.uPx) gl.uniform2f(p.u.uPx, 1 / from.w, 1 / from.h); if (set) set(p.u);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
  }

  /* ---------------------------------------------------------------- a scene to the next */
  let dark = 1, lastKick = -1e9, since = 0, beat0 = null;
  function change(i) {
    St.at = i; St.next = -1; since = Music.beat;
    for (let j = 0; j < SP_N; j++) SP[j * 12 + 3] = -1e6; spLo = 0; spHi = SP_N;
    St.scenes[i].enter(); if (St.onscene) St.onscene(St.scenes[i].id);
  }
  /* the scene i, on the one of the next bar (or through half a second's dark, when nothing plays) */
  St.go = function (i) { const n = St.scenes.length; i = ((i % n) + n) % n; St.next = i === St.at ? -1 : i; if (St.onscene) St.onscene(St.scenes[St.next < 0 ? St.at : i].id); };
  St.step = function (by) { St.go((St.next < 0 ? St.at : St.next) + by); };
  function turn(dt) {
    const M = Music, on = M.playing, back = on && M.lastKick > lastKick && M.lastKick - lastKick > 6.5 * 60 / M.bpm && lastKick > 0;
    lastKick = M.lastKick;
    if (since > M.beat) since = M.beat;
    if (St.auto && on && St.next < 0) {                    /* by itself: every sixteen bars, not in a break; or right on the kick that ends one */
      if (back && M.beat - since > 14) { change((St.at + 1) % St.scenes.length); dark = 1; return; }
      if (M.beat - since > 61 && M.now() - M.lastKick < 3 * 60 / M.bpm) St.next = (St.at + 1) % St.scenes.length;
    }
    const left = 4 - (((M.beat - M.one) % 4) + 4) % 4, bar = Math.floor((M.beat - M.one) / 4);
    if (St.next < 0) dark = Math.min(1, dark + dt * (on ? 60 : 2.6));
    else if (!on) { dark -= dt * 2.6; if (dark <= 0) { dark = 0; change(St.next); } }
    else if (beat0 !== null && bar !== beat0) { dark = 1; change(St.next); }
    else dark = Math.min(dark, left < .75 ? left / .75 : 1);
    beat0 = bar;
  }

  St.note = function (t, v, p) { if (gl) St.scenes[St.at].note(t, v, p); };
  St.frame = function (dt) {
    const M = Music, t = M.now(), beat = 60 / M.bpm;
    if (!t0) { t0 = t - 100; St.scenes[St.at].enter(); }   /* (the stars out already) */
    turn(dt);
    const calm = M.playing && t - M.lastKick < 6.5 * beat ? 0 : 1;      /* (a kick within the last bar and a half) */
    St.calm += (calm - St.calm) * (1 - Math.exp(-dt / (calm ? 3.2 : .55))); St.time = t - t0;
    St.kick = Math.exp(-Math.max(0, t - M.lastKick) * 5.5) * M.tracks[4].last[0].v;
    for (let i = 0; i < 8; i++) {                          /* a heap grows as its track sounds, a little past, and settles */
      vel[i] += ((M.tracks[i].lv - grow[i]) * 190 - vel[i] * 17) * Math.min(dt, .03); grow[i] += vel[i] * Math.min(dt, .03);
    }
    size();
    const s = St.scenes[St.at], cam = s.step(dt), clear = () => { gl.enable(gl.DEPTH_TEST); gl.depthMask(true); gl.depthFunc(gl.LEQUAL); gl.disable(gl.BLEND); gl.clear(gl.DEPTH_BUFFER_BIT | gl.COLOR_BUFFER_BIT); };
    St.cam = cam;
    if (spHi > spLo) { gl.bindBuffer(gl.ARRAY_BUFFER, B.spark); gl.bufferSubData(gl.ARRAY_BUFFER, spLo * 48, SP, spLo * 12, (spHi - spLo) * 12); spLo = SP_N; spHi = 0; }
    if (s.mirror) { gl.bindFramebuffer(gl.FRAMEBUFFER, T.refl.f); gl.viewport(0, 0, RW, RH); frame(RW, RH, true, cam); clear(); s.draw(true); gl.invalidateFramebuffer(gl.FRAMEBUFFER, [gl.DEPTH_ATTACHMENT]); }
    gl.bindFramebuffer(gl.FRAMEBUFFER, T.ms.f); gl.viewport(0, 0, W, H); frame(W, H, false, cam); clear(); s.draw(false); lights(false);
    gl.bindFramebuffer(gl.READ_FRAMEBUFFER, T.ms.f); gl.bindFramebuffer(gl.DRAW_FRAMEBUFFER, T.full.f); gl.blitFramebuffer(0, 0, W, H, 0, 0, W, H, gl.COLOR_BUFFER_BIT, gl.NEAREST);
    gl.invalidateFramebuffer(gl.READ_FRAMEBUFFER, [gl.COLOR_ATTACHMENT0, gl.DEPTH_ATTACHMENT]);
    gl.disable(gl.DEPTH_TEST); gl.bindVertexArray(V.none);
    const g = T.glow;
    g.forEach((to, i) => pass(P.down, to, i ? g[i - 1] : T.full, (u) => gl.uniform1f(u.uFirst, i ? 0 : 1)));
    gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE);
    for (let i = g.length - 1; i > 0; i--) pass(P.up, g[i - 1], g[i], (u) => gl.uniform1f(u.uK, .82));
    gl.disable(gl.BLEND);
    const lit = St.calmMotion ? dark : dark * dark;
    pass(P.film, null, T.full, (u) => { bind(1, gl.TEXTURE_2D, g[0].t); gl.uniform1i(u.uB, 1); gl.uniform1f(u.uG, s.paper ? 0 : .42); gl.uniform4f(u.uK, St.mono ? 1 : 0, 1.45, Math.floor(Math.random() * 60), lit); });
    St.info = { w: W, h: H, samples, scene: s.id };
  };
  Object.assign(St, { P, V, T, B, U, HUE, HL, RING, STEEL, LIGHT, POINT_F, SKY_V, lin, rnd, mixf, program, buffer, attr, grid, sheet, mesher, bind, spark, shift, grow, setHeaps, drawHeaps, drawSky, drawSparks, lights });
})();
