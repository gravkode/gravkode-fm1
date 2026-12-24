/* SPDX-License-Identifier: MPL-2.0 */
/* The towns: over the steppe at night the lights on the ground spell the names the instrument's sounds carry, the towns of
 * the Donetsk region (presets/places.h). A name is a track's, its terricon beside it; as the flight goes on, other names come.
 *   every track   its name lights up: a note runs along the letters from where the pitch is, the lights rise
 *   D1 kick       a wave of warm light over the steppe and through all the names
 *   D2            always Toretsk, as in the firmware, where the snare's sound is called TORETSK
 *   D2 D3 D4      sparks from their terricons
 *   S1 S4         the sky over the horizon
 *   S3 lead       lanterns going up from its town, as high as the note
 * Without a kick the camera climbs, and more of the names are in sight; the kick brings it down. */
(function () {
  'use strict';
  const S = window.Stage, { RING, rnd, mixf } = S;
  const TORETSK = ['ТОРЕЦЬК', 'TORETSK'], NAMES = [
    ['КОСТЯНТИНІВКА', 'KOSTIANTYNIVKA'], ['БАХМУТ', 'BAKHMUT'], ['АВДІЇВКА', 'AVDIIVKA'], ['МАР’ЇНКА', 'MARINKA'], ['МАРІУПОЛЬ', 'MARIUPOL'],
    ['ВУГЛЕДАР', 'VUHLEDAR'], ['ЧАСІВ ЯР', 'CHASIV YAR'], ['МОСПИНЕ', 'MOSPYNE'], ['СІВЕРСЬК', 'SIVERSK'], ['ХАРЦИЗЬК', 'KHARTSYZK'],
    ['ХРЕСТІВКА', 'KHRESTIVKA'], ['ГІРНИК', 'HIRNYK'], ['ЖДАНІВКА', 'ZHDANIVKA'], ['ГОРЛІВКА', 'HORLIVKA'], ['КРАМАТОРСЬК', 'KRAMATORSK'],
    ['НОВОАЗОВСЬК', 'NOVOAZOVSK'], ['ЗАЛІЗНЕ', 'ZALIZNE'], ['УКРАЇНСЬК', 'UKRAINSK'], ['ВУГЛЕГІРСЬК', 'VUHLEHIRSK'], ['ПІВНІЧНЕ', 'PIVNICHNE'],
    ['ДОНЕЦЬК', 'DONETSK'], ['АМВРОСІЇВКА', 'AMVROSIIVKA'], ['ЗУГРЕС', 'ZUHRES'], ['ЛИМАН', 'LYMAN'], ['ІЛОВАЙСЬК', 'ILOVAISK'],
    ['СВІТЛОДАРСЬК', 'SVITLODARSK'], ['МИКОЛАЇВКА', 'MYKOLAIVKA'], ['ПОКРОВСЬК', 'POKROVSK'], ['СВЯТОГІРСЬК', 'SVIATOHIRSK'],
    ['КУРАХОВЕ', 'KURAKHOVE'], ['БІЛОЗЕРСЬКЕ', 'BILOZERSKE'], ['СЕЛИДОВЕ', 'SELYDOVE'], ['КРАСНОГОРІВКА', 'KRASNOHORIVKA'],
    ['РОДИНСЬКЕ', 'RODYNSKE'], ['ДОКУЧАЄВСЬК', 'DOKUCHAIEVSK'], ['ВОЛНОВАХА', 'VOLNOVAKHA'], ['ШАХТАРСЬК', 'SHAKHTARSK'], ['СНІЖНЕ', 'SNIZHNE'],
    ['ДЕБАЛЬЦЕВЕ', 'DEBALTSEVE'], ['БІЛИЦЬКЕ', 'BILYTSKE'], ['КАЛЬМІУСЬКЕ', 'KALMIUSKE'], ['СЛОВ’ЯНСЬК', 'SLOVIANSK'], ['ЯСИНУВАТА', 'YASYNUVATA'],
    ['МИРНОГРАД', 'MYRNOHRAD'], ['ДОБРОПІЛЛЯ', 'DOBROPILLIA'], ['СОЛЕДАР', 'SOLEDAR'], ['ЧИСТЯКОВЕ', 'CHYSTIAKOVE'], ['БУНГЕ', 'BUNHE'],
    ['ЄНАКІЄВЕ', 'YENAKIIEVE'], ['НОВОГРОДІВКА', 'NOVOHRODIVKA'], ['ДРУЖКІВКА', 'DRUZHKIVKA'], ['МАКІЇВКА', 'MAKIIVKA']];
  const SLOT = 44, ORG = 960, SEEN = 9, TALL = 17;        /* a name every SLOT; the names in sight; a letter's height on the ground */
  const STEPPE = `
float land(vec2 p) { vec2 w = vec2(p.x, p.y + uOrg.z); return 1.4 + (1.6 + 6. * smoothstep(50., 130., abs(p.x))) * fbm(w * .011) + smoothstep(120., 420., abs(p.x)) * 26. * fbm(w * .006 + 9.); }
`;
  const GROUND_V = STEPPE + `layout(location = 0) in vec2 aG; out vec3 vP, vS; uniform vec4 uTowns[${SEEN}];
void main() {
  vec2 p = vec2(uCam.x + sign(aG.x) * pow(abs(aG.x), 1.6) * 620., uCam.z - 8. + aG.y * aG.y * 900.); vP = vec3(p.x, land(p) + .9 * shock(length(p - uCam.xz)), p.y); gl_Position = project(vP);
  vS = vec3(0.); for (int i = 0; i < ${SEEN}; i++) { vec4 q = uTowns[i]; int t = int(q.w); vec2 d = max(abs(p - q.xy) - vec2(q.z, 7.), 0.); vS += (uHue[t].rgb * (uLv[t].y * .8 + uLv[t].x * .4) + LAMP * .035) * exp(-length(d) * .16); }
}`;
  const GROUND_F = S.LIGHT + STEPPE + `in vec3 vP, vS; out vec4 o;
void main() {                           /* fields, their furrows, the tree belts between them */
  vec3 to = vP - uCam.xyz; float l = length(to); vec2 w = vec2(vP.x, vP.z + uOrg.z), r = vec2(w.x * .94 - w.y * .34, w.x * .34 + w.y * .94); r += (vec2(noise(w * .012), noise(w * .012 + 40.)) - .5) * 26.;
  vec2 g = r / vec2(74., 47.), i = floor(g), f = g - i; vec3 h = h3(ivec3(int(mod(i.x, 512.)), int(mod(i.y, 512.)), 3)); if (h.x < .4) { f.x = fract(f.x * 2.); h = fract(h * 7.31 + step(.5, fract(g.x)) * .37); }
  float near = 1. - smoothstep(20., 120., l), gr = noise(w * 1.7) * .6 + noise(w * 5.3) * .4, big = fbm(w * .05);
  vec3 al = h.y < .34 ? vec3(.016, .012, .012) : h.y < .68 ? vec3(.034, .026, .017) : vec3(.015, .018, .013);
  al *= .7 + .6 * big; float fu = sin((h.z < .5 ? r.x : r.y) * 5.6 + noise(w * .4) * 2.5); al *= 1. + near * (.16 * fu * noise(w * .13) * 1.6 + 1.1 * (gr - .5));
  vec2 e = min(f, 1. - f) * vec2(h.x < .4 ? 37. : 74., 47.); float tr = smoothstep(2.6, 1.2, min(e.x, e.y) + 1.8 * (noise(w * .55) - .5)) * step(.22, noise(w * .021 + 5.));
  al = mix(al, vec3(.010, .013, .010) * (.5 + gr), tr);
  vec3 n = normalize(vec3((noise(w * .05) - .5) * .5 + near * (noise(w * 2.3) - .5) * .5 + tr * (noise(w * .9) - .5), 1., (noise(w * .05 + 20.) - .5) * .5 + near * (noise(w * 2.3 + 40.) - .5) * .5 + tr * (noise(w * .9 + 9.) - .5)));
  float sh = shock(length(to.xz)); vec3 c = al * light(n) * 1.7 + vS * (al * 4.4 + .004) + vec3(1., .42, .13) * sh * (al * 3.2 + .006);
  o = vec4(fog(c, to), 1.);
}`;
  const LIGHTS_V = STEPPE + `layout(location = 0) in vec4 aL; uniform vec4 uAt; uniform float uSeed; out vec3 vC;
void main() {                           /* aL: across, along, its number, 1 a letter's or 0 the streets round it */
  vec2 g = uAt.xy + aL.xy; int t = int(uAt.z); float e = 0., x01 = aL.x / uAt.w;
  for (int i = 0; i < 4; i++) {
    vec4 q = uNote[t * 4 + i]; float x = t < 4 ? (abs(x01 - mix(-.85, .85, q.z)) - q.x * 1.5) / (.13 + q.x * .45) : (abs(x01) - q.x * 5.) / 1.6; float y = q.y * exp(-x * x) * exp(-q.x * (t < 4 ? 1.5 : 3.6)); e += y * y;
  }
  e = sqrt(e); float sh = shock(length(g - uCam.xz)), fl = .82 + .18 * sin(uTime.x * (1. + aL.z * 3.) + aL.z * 80.), on = aL.w > .5 ? 1. : step(.22, fract(aL.z * 13. + floor(uTime.x * .09 + aL.z * 7.) * .618));
  vec3 p = vec3(g.x, land(g) + .8 + aL.w * (e * 2.6 * (.92 + .16 * fract(aL.z * 37.)) + sh * 1.4) * uSize.w, g.y), hue = uHue[t].rgb;
  vec3 warm = mix(LAMP, vec3(.95, .80, .56), step(.8, fract(aL.z * 5.)));
  float up = 1. - exp(-(e * 1.5 + uLv[t].y * .5)); vC = aL.w > .5 ? warm * .26 * fl * (1. - up) + (hue + .004) * 1.7 * up + vec3(1., .46, .15) * sh * 1.3 : warm * on * fl * (.10 + .16 * uLv[t].y) + hue * uLv[t].y * .12;
  float w = dot(p - uCam.xyz, uF.xyz), px = (aL.w > .5 ? .33 : .22) / (max(w, 1.) * uSize.z); vC *= min(px * px * .55, 1.) * exp(-w * .0042) * smoothstep(4., 14., w) * 2.4;
  gl_Position = project(p); gl_PointSize = clamp(px * 2., 1.7, 26.);
}`;

  let gl, P = {}, V = {}, towns = [], lastBeat = null, list = [];
  const rects = new Float32Array(SEEN * 4), cam = { x: 0, y: 26, z: 0, org: 0, yaw: 0, pitch: 0, roll: 0, fov: .47 };

  /* the names in lamps: each drawn once, small, and a lamp put where there is ink; streets round it */
  function build() {
    const c = document.createElement('canvas'), g = c.getContext('2d', { willReadFrequently: true }), out = [], all = [TORETSK, ...NAMES], px = 64, cap = .70 * px, k = TALL / cap;
    list = all.map((pair, n) => {
      const text = pair[S.names || 0], first = out.length / 4; c.width = 1400; c.height = 110; g.font = '700 ' + px + "px 'Barlow Semi Condensed', 'Arial Narrow', sans-serif"; g.textBaseline = 'alphabetic'; g.letterSpacing = '5px';
      const wide = g.measureText(text).width, kx = Math.min(.205, 88 / wide), sx = .60 / kx, sy = .98 / k; g.fillText(text, 8, 90);
      const d = g.getImageData(0, 0, 1400, 110).data, half = wide * kx / 2; let j = n * 4001;
      for (let y = 30; y < 100; y += sy) for (let x = 0, odd = Math.round((y - 30) / sy) & 1; x < wide + 16; x += sx) {
        const a = x + (odd ? sx / 2 : 0) + (rnd(++j) - .5) * sx * .32, b = y + (rnd(++j) - .5) * sy * .32; if (d[(Math.round(b) * 1400 + Math.round(a)) * 4 + 3] > 110) out.push((a - 8) * kx - half, (90 - cap / 2 - b) * k, rnd(++j), 1);
      }
      for (let i = 0; i < 90; i++) {                       /* (streets: rows of lamps askew to the name) */
        const q = rnd(++j) * 6.283, r = 9 + 9 * rnd(++j), ox = Math.cos(q) * (half + r), oy = Math.sin(q) * (TALL * .55 + r), a = .5 + (rnd(++j) > .5 ? 1.57 : 0), m = 3 + Math.floor(6 * rnd(++j));
        for (let s = 0; s < m; s++) { const x = ox + Math.cos(a) * s * 2.3, y = oy + Math.sin(a) * s * 2.3; if (Math.abs(x) > half + 1.5 || Math.abs(y) > TALL * .5 + 2.5) out.push(x, y, rnd(++j), 0); }
      }
      return { first, n: out.length / 4 - first, half };
    });
    if (V.lights) { gl.deleteVertexArray(V.lights); gl.deleteBuffer(V.lightsB); }
    V.lights = gl.createVertexArray(); gl.bindVertexArray(V.lights); V.lightsB = S.buffer(new Float32Array(out)); S.attr(0, 4, 4, 0); gl.bindVertexArray(null); V.lightsN = out.length / 4;
  }
  function start() {
    gl = S.gl; P.ground = S.P.steppe = S.program(GROUND_V, GROUND_F); P.lights = S.P.lights = S.program(LIGHTS_V, S.POINT_F);
    V.ground = S.sheet(S.grid(150, 260, (x, y) => [x * 2 - 1, y])); build();
    if (document.fonts) document.fonts.load("700 64px 'Barlow Semi Condensed'", TORETSK[S.names || 0]).then(build, () => {});     /* (the lamps again, once the letters are here) */
  }
  function layout() {
    const near = [], far = [], k0 = Math.floor((cam.z - 12) / SLOT); towns = [];
    for (let k = k0; k < k0 + SEEN; k++) {
      const i = ((k % 8) + 8) % 8, t = RING[i], n = Math.floor(k / 8) * 7 + (i > 4 ? i - 1 : i), who = t === 5 ? 0 : 1 + ((n % NAMES.length) + NAMES.length) % NAMES.length, z = k * SLOT + 20;      /* (RING[4] is D2) */
      const half = list[who].half, side = i & 1 ? 1 : -1, x = side * (10 + 13 * rnd(k * 17 + 3)) * (half > 34 ? .3 : 1), h = 15 + 7 * rnd(k * 17 + 4), R = h * 1.28;
      towns.push({ x, z, t, half, who, k }); near.push({ x: x + side * (half + R * .86 + 4), z: z + 7 * (rnd(k * 17 + 5) - .5) + 4, h, R, t, seed: Math.floor(rnd(k * 17 + 6) * 8), a: rnd(k * 17 + 7) * 6.283 });
    }
    const f0 = Math.floor((cam.z - 40) / 90);
    for (let k = f0; k < f0 + 12; k++) for (const side of [-1, 1]) { const s = k * 31 + (side > 0 ? 7 : 0), h = 22 + 30 * rnd(s + 1); far.push({ x: side * (125 + 210 * rnd(s + 3)), z: k * 90 + 60 * rnd(s + 2), h, R: h * 1.3, t: Math.floor(rnd(s + 4) * 8), seed: Math.floor(rnd(s + 5) * 8), a: rnd(s + 6) * 6.283 }); }
    S.setHeaps(near.slice(0, 5), near.slice(5), far, cam.org); towns.forEach((q, i) => { q.heap = near[i]; rects.set([q.x, q.z - cam.org, q.half, q.t], i * 4); });
  }
  function note(t, v, p) {
    const at = S.time, c = S.HL[t], R = Math.random, on = towns.filter((q) => q.t === t && q.z > cam.z + 14); if (t < 5 && t !== 2) return;
    for (const q of on.slice(0, 2)) {
      if (t === 2) { for (let i = 0; i < 4; i++) S.spark([q.x + (p * 1.7 - .85 + .16 * (R() - .5)) * q.half, 6 + 3 * R(), q.z - cam.org + TALL * (R() - .5)], [.5 * (R() - .5), 2.2 + 4 * p + R(), .4 * (R() - .5)], 2.6 + 1.4 * R(), c.map((x) => (x + .05) * (1.4 + 2 * v)), -.50, at + i * .03); continue; }
      const n = Math.round((t === 5 ? 60 : t === 6 ? 16 : 26) * (.35 + .65 * v)), h = q.heap, top = h.h * (.86 + .15 * S.grow[t]) * .985, up = t === 5 ? 15 : 9;
      for (let i = 0; i < n; i++) { const a = R() * 6.283, s = (t === 5 ? 8 : 5) * Math.sqrt(R()); S.spark([h.x + Math.cos(a) * .7, top, h.z - cam.org + Math.sin(a) * .7], [Math.cos(a) * s, up * (.4 + .8 * R()), Math.sin(a) * s], .7 + 1.1 * R(), c.map((x) => (x + .05) * (3 + 8 * v)), .16 + .2 * R(), at); }
    }
  }
  function step() {
    const M = Music, go = lastBeat === null ? 0 : Math.max(0, Math.min(8, M.beat - lastBeat)), e = S.calm * S.calm * (3 - 2 * S.calm), s = S.time, k = S.kick * (S.calmMotion ? 0 : 1); lastBeat = M.beat;
    cam.z += go / 4 * SLOT * .5;
    cam.x = 5 * Math.sin(s * .07); cam.y = mixf(28, 62, e) + .8 * Math.sin(s * .23) - .4 * k; cam.yaw = .05 * Math.sin(s * .09); cam.pitch = mixf(-.315, -.47, e) + .012 * Math.sin(s * .15) - .004 * k; cam.roll = .025 * Math.sin(s * .11); cam.fov = .47 + .05 * e;
    if (cam.z - cam.org > ORG + 200) { cam.org += ORG; S.shift(ORG); }
    layout(); return cam;
  }
  function draw() {
    S.drawHeaps(); gl.useProgram(P.ground.p); gl.uniform4fv(P.ground.u.uTowns, rects); gl.bindVertexArray(V.ground.v); gl.drawElements(gl.TRIANGLES, V.ground.n, gl.UNSIGNED_INT, 0);
    S.drawSky(); S.lights(true); gl.useProgram(P.lights.p); gl.bindVertexArray(V.lights);
    for (const q of towns) { gl.uniform4f(P.lights.u.uAt, q.x, q.z - cam.org, q.t, q.half); gl.drawArrays(gl.POINTS, list[q.who].first, list[q.who].n); }
    S.drawSparks([0, -4.2, 0], 1);
  }
  S.scenes.push({ id: 'towns', start, enter() { lastBeat = null; }, step, note, draw });
})();
