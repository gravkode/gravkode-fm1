/* SPDX-License-Identifier: MPL-2.0 */
/* the hero: HOME's scene as the firmware draws it (ui/scene.c, app/home.c draw_sky: their numbers): the night sky, its
 * stars, the moon, the ribbon of light; the mine (its sprites, ui/scene_sprites.h, put here by gen_site_sprites.py,
 * doubled by Scale2x), its sheaves turning; the eight tracks' terricons, rock, the drums' behind in the haze, each
 * growing as its track sounds, to a pattern of its own at 112 BPM. Finer than the FM-1 (each of its pixels two of the
 * canvas's, their edges smooth; the canvas's each 1 to 3 of the page's), the terricons rising and settling smoothly;
 * and the page's own touches: the winding house's windows lit and going out softly, their light on the wall and the
 * ground; smoke from the chimney, red lamps on it and on the headframe in time; skips going up the gallery, the ropes
 * running with the sheaves, steam over the house; far heaps on a wide screen; snow in winter. AMBER: all of it through AMBER MONO, as
 * the FM-1 can show it (app/glo.c mono_set, app_blit_filter) */
(function () {
  var AMBER = true;
  /* (the page's) WINTER: snow falling, on the heaps' tops, the roofs and the ground; a garland on the winding house. From
   * the 10th of December to the 15th of January, or as the address asks (?snow=1, ?snow=0) */
  var WINTER = (function () {
    var q = /[?&]snow=([01])/.exec(location.search), d = new Date();
    return q ? q[1] === '1' : (d.getMonth() === 11 && d.getDate() >= 10) || (d.getMonth() === 0 && d.getDate() <= 15);
  })();
  var cv = document.getElementById('ridge');
  if (!cv) return;
  var cx = cv.getContext('2d');
  var still = window.matchMedia('(prefers-reduced-motion: reduce)').matches;
  /*SPRITES*/ var SPRITES = {HEADFRAME:{w: 62,h:104,pal:[[0,0,0],[99,105,107],[74,77,82],[66,69,74],[57,65,66],[74,56,49],[49,52,57],[41,48,49],[41,44,49],[41,40,41],[33,36,41],[82,36,24],[24,32,41],[24,28,33],[16,24,24],[8,16,16]],px:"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"}, HEADFRAME_SMALL:{w: 27,h:46,pal:[[0,0,0],[90,97,99],[66,69,74],[57,65,66],[49,56,57],[57,52,57],[41,52,57],[41,48,49],[82,40,33],[49,40,41],[33,44,49],[33,44,49],[33,40,41],[33,36,41],[24,36,41],[24,32,33]],px:"AAABEREREQAAAAAAAAAAAAEgAAIQAAAAAAAAAAAAAQIAIgAAAAAAAAAAAAABBQIAAAAAAAAAAAAAAAGIiAAAAAAAAAAAAAAAA4iIiAAAAAAAAAAAAACCiIhYEAAAAAAAAAAAAFOViFkgAAAAAAAAAAB3qalrlZAAAAAAAAAAAGCZWVWJAAAAAAAAAAAAawc5cYYAAAAAAAAAAAB+ACiRMAAAAAAAAAAAAGpGERIQAAAAAAAAAAAAZwcmBBAAAAAAAAAAAABvOyBAEYgAAAAAAAAAAG9kMDiBiIAAAAAAAAAASgImCIE4iAAAAAAAAADKB2eZiSmYAAAAAAAAALdKpqllWUkAAAAAAAAAsN/m+G6UiQAAAAAAAADMbPoPaPOXAAAAAAAAALwMxg1o9kAAAAAAAAAAt3pmfn3dIAAAAAAAAAC6DuYKQABDAAAAAAAAAKfc5rxwAAIAAAAAAAAAQH33t9MAA0AAAAAAAAB7vfZ64wAAIAAAAAAAB7DOpgDiAABEAAAAAAAHs0pkNPMAAAIAAAAAAAb278t9xAAABEAAAAAACgeu58cEAAAAIAAAAAAKCm331gYAAABGAAAAAArA7fRwdAAAAAIAAAAACrAPprDUAAAAA7AAAAANYzpDNMwAAAAAIAAAAAzg/fagyiAAAAAnAAAACg7f1LygIAAAAGIAAAAEDM721gAgAAAAAsAAAAbK3uYHoDAAAAALMAAArAAO5KAHQAAAAAAtAACnd3qmd95gAAAAAKQAAK0A3uZgC0AAAAAAAwAAcA6+9ARwQAAAAAAHQABw2wzKBLBAAAAAAAAwAH2wCqe6DGAAAAAAAEQApwALp6AA0gAAAAAA4yA="}, WINDING_HOUSE:{w: 70,h:34,pal:[[0,0,0],[107,113,123],[90,101,115],[140,73,57],[82,85,90],[132,60,49],[115,52,41],[99,52,41],[66,52,49],[90,40,33],[82,28,24],[66,32,33],[66,24,24],[33,32,33],[33,20,24],[24,12,16]],px:"AAAAAAAADUJCIiQiIkIiIhIkIiIiIiIiIiIiIiIhIAAAAAAAAAAAAADc1BEiJEREISIREhEiIiIRESQkSERIRCIhAAAAAAAAAAAADczNQREiJEIiERERERIiIhEREiJERCRCQiEQAAAAAAAAAADbzsrUESIiQiEiJEERISIiIhESEiJEQkRCIiEAAAAAAAAADczLzs0hEREkERISEhERERERERESEREhFEJCERAAAAAAAADbvqqs69ghEiRCEhIhIRIhESEhISEiIkIiIiEhEQAAAAAADczKqqrOroIRJERBIiEiESEhESEREREiIiIiIiIREAAAAADczLrOys7q6CIkREREQiISIiISERJCIiIiEiIiIiIhAAAADczrqr/8ru6+ghIkiIhIRBIiIREREREREhIRIiEiEREQAADczKqqvfqs2+rIRER4iIiIREREREREREREREREREREREQAAMrMqqzf+qrKyqlmZnmLiJdmZmZmZmZmZmZmeZmZ2JlmZgAAqsqquK/qqqrqqZmZmrvbmZmZmZmZmZmZmZmZvd3dupmXAADMzKuL7uyqusqmZmVmeIdlZmZlZlZmZmZWZWZnh4dmZWAAAJrKuav+6qqqypM3eZmZhZmZl3NZmauZd1eZmqVZuZmVMAAAu8y6zO7Kq6rqkzZmZnxzlnZppTu73Yq4V2Z3pldnZrZQAACri67KzsuqusqVM1VVW1NVNValN2d4Z3hVU1WmM1VVllAAAMjMerrMuqqaypMzUzNbU1MzNpM3M2VXdzVTM6Y1MzOWMAAAi+fv/sys//rrlVP//mtTf+/mlTe//8mXVv7+pjb/+pZQAAisi//7rKz++sqTM4jeajNdjcaTNn2NxpdV2N6WM9jallAAgLjK/+usrP366pUziN9aU11N5pM2TYjJdTWE3qYziNqWUAgAi8z//rus//zrpTPY32tTfY3nlTaN3cmVNtjepjXd2pZQAE27yv3bqqz96uqTM4SOWlNYTcajNkhIx3MzhN6mM4iKlTAI0LrM//y8rP/765VT2N5rU32N5pU2jd3HlTbY3qY13dqWMN0Aq8z//Kqs//rqlTPd31pTbd7GlTWN3ceTNdjepjXd2pZQAACqyv7bqqz92+qTM9jealNtjeaTNY2Ix5U12N6mM9iKljAAAMvM//zMrP/67JdV3d9qU37d6ZU1jd3JlTbd3qY23dqWYAAAqsr/+6qs/vvql2Pd3lozbd3HozON3ceTNdjepjXd2pZwAACsyv7bqrz9++yXc9jealN9jemVNY2Nx5U12N6mNd3al3AAAMrMqry6q7vM65dzczVaU2UzV5M1ZTM5lTVjNZY2Y1OWcAAAy+7u6qqszMrqmHOZmVpTaamZkzV7vZeVNZqZpjXdt5dwAADMzszMzMqsrPy4dlVma1NWZnmlNnmIaZZVZVWnZph1u4AAAOzuyszLqqqu/Lh3Vnd7VWVWe5Vnd3d5p1ZWZrd3Zla7gAAA7u7s7u6rzO7+2Ih5d3x3lmeLp3d5d5u3d3d3yXd2Z+uAAADezu7d3c3e3e3YiLiIi4eIeIu3eHd3e7d4iIi7eHiIy4A="}}; /*END SPRITES*/
  var BPM = 112, BEAT = 60000 / BPM, STEP = BEAT / 4, Q = 2, PI = Math.PI;
  var PAT = [                                       /* sixteen steps a track: its velocity (0: none) */
    [.9, 0, 0, 0, 0, 0, .8, 0, .9, 0, 0, 0, 0, 0, .7, 0],          /* S1 chords */
    [.8, 0, 0, .6, 0, 0, .7, 0, 0, 0, .8, 0, .6, 0, 0, .5],        /* S2 bass */
    [0, 0, .7, 0, 0, 0, 0, .8, 0, 0, 0, .6, 0, 0, .7, 0],          /* S3 lead */
    [.6, 0, 0, 0, 0, 0, 0, 0, .55, 0, 0, 0, 0, 0, 0, 0],           /* S4 pad */
    [1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, .7],             /* D1 kick */
    [0, 0, 0, 0, .9, 0, 0, 0, 0, 0, 0, 0, .9, 0, 0, 0],            /* D2 snare */
    [0, 0, .6, 0, 0, 0, .6, 0, 0, 0, .6, 0, 0, 0, .6, .45],        /* D3 hat */
    [0, 0, 0, 0, 0, 0, 0, .5, 0, 0, 0, 0, 0, 0, 0, .55]];          /* D4 */
  var REL = [500, 260, 200, 500, 140, 160, 90, 130], DRUM = [0, 0, 0, 0, 1, 1, 1, 0];   /* (app/home.c TRACK_LOOK) */
  var HUE = [[255, 61, 127], [255, 106, 61], [255, 166, 43], [255, 225, 74], [75, 227, 122], [30, 196, 170],
             [61, 155, 255], [155, 107, 255]];
  var ROCK = [[176, 88, 58], [196, 119, 79], [150, 82, 60], [122, 112, 112], [92, 80, 86], [168, 104, 72], [74, 63, 69]];
  var FX = [22, 84, 148, 212], BX = [44, 104, 164, 224], VAR = [2, -3, 5, 0, 3, -2, 4, 0];
  var GROUND = 124, BACK = 150, FRONT = 172, MOON = [150, 175, 220], LAMP = [255, 210, 63], RED = [255, 64, 40];
  var STEEL = [70, 82, 112], ROPE = [92, 106, 142], SMOKE = [74, 84, 116], STEAM = [84, 96, 128];
  var WIN = [[26, 29], [35, 38], [44, 48], [54, 58], [62, 65]];   /* the winding house's windows, its rows 17..27 */
  var SNOW = [176, 190, 222], SNOW_HI = [214, 224, 246];          /* (snow by moonlight) */
  var LUT = new Uint8Array(768);                    /* AMBER MONO: a brightness's colour */
  (function () {
    var HU = [255, 176, 40];
    for (var i = 0; i < 256; i++) {
      var l = Math.min(1, Math.max(0, (i / 255 - .03) * 1.15));
      l = l * .35 + l * l * (3 - 2 * l) * .65;
      for (var k = 0; k < 3; k++) {
        var dark = HU[k] * .07 + 2, light = HU[k] + (255 - HU[k]) * .82;
        LUT[i * 3 + k] = l < .5 ? dark + (HU[k] - dark) * l * 2 : HU[k] + (light - HU[k]) * (l - .5) * 2;
      }
    }
  })();
  function hash(x) {
    x >>>= 0; x ^= x >>> 16; x = Math.imul(x, 0x7FEB352D) >>> 0; x ^= x >>> 15; x = Math.imul(x, 0x846CA68B) >>> 0;
    return (x ^ (x >>> 16)) >>> 0;
  }
  function rnd(i) { return (hash(i) & 0xFFFF) / 65535; }
  function clamp(v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
  function mix(a, b, t) { return [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t]; }
  function mul(a, k) { return [a[0] * k, a[1] * k, a[2] * k]; }
  function night(p) { return mix(mul(p, .75), [40, 60, 120], .2); }

  var SP = {};                                      /* the sprites, doubled (Scale2x); their night's colours */
  Object.keys(SPRITES).forEach(function (k) {
    var o = SPRITES[k], b = atob(o.px), w = o.w, h = o.h, half = (w + 1) >> 1, W = w * 2, H = h * 2;
    var m = new Uint8Array(W * H), nt = [], rim = [], top = -1, x0 = w, x1 = -1;
    function at(x, y) {
      if (x < 0 || y < 0 || x >= w || y >= h) return 0;
      var v = b.charCodeAt(y * half + (x >> 1));
      return x & 1 ? v & 15 : v >> 4;
    }
    for (var y = 0; y < h; y++)
      for (var x = 0; x < w; x++) {
        var P = at(x, y), A = at(x, y - 1), B = at(x + 1, y), C = at(x - 1, y), E = at(x, y + 1), i = 2 * y * W + 2 * x;
        m[i] = C === A && C !== E && A !== B ? A : P;
        m[i + 1] = A === B && A !== C && B !== E ? B : P;
        m[i + W] = E === C && E !== B && C !== A ? C : P;
        m[i + W + 1] = B === E && B !== A && E !== C ? E : P;
        if (P && top < 0) top = y;
        if (P && y === top) { x0 = Math.min(x0, x); x1 = Math.max(x1, x); }
      }
    for (var c = 1; c < 16; c++) { nt[c] = night(o.pal[c]); rim[c] = mix(nt[c], MOON, .28); }
    var vent = 0;                                   /* (the roof's top at three quarters of its width) */
    while (vent < h && !at(Math.round(w * .78), vent)) vent++;
    var tops = [];                                  /* (its outline's top, a column's first pixel) */
    for (x = 0; x < w; x++) { for (y = 0; y < h && !at(x, y); y++); tops.push(y); }
    SP[k] = { w: w, h: h, W: W, H: H, m: m, pal: o.pal, nt: nt, rim: rim, top: top, mid: (x0 + x1 + 1) / 2, vent: vent,
              tops: tops };
  });

  /* the canvas: a scene's unit (the FM-1's pixel) Q of its pixels; (x, y) of the scene at (x Q + OX, y Q + OY) */
  var bw = 0, bh = 0, OX = 0, OY = 0, img = null, D = null, BG = null;
  function put(X, Y, r, g, b, a) {                  /* (r, g, b) over the canvas's pixel, a 0..1 */
    if (a <= 0 || X < 0 || Y < 0 || X >= bw || Y >= bh) return;
    var i = (Y * bw + X) << 2;
    if (a >= 1) { D[i] = r; D[i + 1] = g; D[i + 2] = b; }
    else { D[i] += (r - D[i]) * a; D[i + 1] += (g - D[i + 1]) * a; D[i + 2] += (b - D[i + 2]) * a; }
  }
  function seg(x0, y0, x1, y1, w, c, a) {           /* a line w wide (the scene's units), its edges smooth */
    x0 = x0 * Q + OX; y0 = y0 * Q + OY; x1 = x1 * Q + OX; y1 = y1 * Q + OY; w *= Q / 2;
    var dx = x1 - x0, dy = y1 - y0, L2 = dx * dx + dy * dy || 1;
    var xa = Math.floor(Math.min(x0, x1) - w - 1), xb = Math.ceil(Math.max(x0, x1) + w + 1);
    var ya = Math.floor(Math.min(y0, y1) - w - 1), yb = Math.ceil(Math.max(y0, y1) + w + 1);
    for (var Y = ya; Y <= yb; Y++)
      for (var X = xa; X <= xb; X++) {
        var px = X + .5 - x0, py = Y + .5 - y0, t = (px * dx + py * dy) / L2;
        t = t < 0 ? 0 : t > 1 ? 1 : t;
        var ex = px - t * dx, ey = py - t * dy, cov = w + .5 - Math.sqrt(ex * ex + ey * ey);
        if (cov > 0) put(X, Y, c[0], c[1], c[2], (cov > 1 ? 1 : cov) * a);
      }
  }
  function round(x, y, r, c, a, kind) {             /* a disc (kind 0), a soft light (1), a puff of smoke (2) */
    var X0 = x * Q + OX, Y0 = y * Q + OY, R = r * Q;
    for (var Y = Math.floor(Y0 - R - 1); Y <= Math.ceil(Y0 + R + 1); Y++)
      for (var X = Math.floor(X0 - R - 1); X <= Math.ceil(X0 + R + 1); X++) {
        var dx = X + .5 - X0, dy = Y + .5 - Y0, d2 = dx * dx + dy * dy;
        var k = kind === 0 ? Math.min(1, R + .5 - Math.sqrt(d2)) : 1 - d2 / (R * R);
        if (k > 0) put(X, Y, c[0], c[1], c[2], a * (kind === 1 ? k * k : kind === 2 ? Math.min(1, k * 2.2) : k));
      }
  }
  function sprite(sp, x0, y0, winc) {               /* (scene.c sc_sprite, by night); winc: the house's windows' colours */
    var X0 = x0 * Q + OX, Y0 = y0 * Q + OY, W = sp.W, m = sp.m;
    function flat(j) { return m[j] && !m[j - W] && m[j - 1] && m[j + 1]; }   /* (a pixel of a top, open above) */
    for (var Y = 0; Y < sp.H; Y++) {
      if (Y0 + Y < 0 || Y0 + Y >= bh) continue;
      for (var X = 0; X < W; X++) {
        var j = Y * W + X, i = m[j];
        if (!i) continue;
        var c = X + 1 >= W || !m[j + 1] || !Y || !m[j - W] ? sp.rim[i] : sp.nt[i];
        if (WINTER && Y > 1 && X > 0 && X + 1 < W && (flat(j) || flat(j - W)))   /* (snow on its tops, two deep) */
          c = (X * 7 + Y * 3) % 5 ? SNOW : SNOW_HI;
        if (winc && Y >= 34 && Y < 56) {
          var p = sp.pal[i], ox = X >> 1;
          if (p[0] + p[1] + p[2] < 230)
            for (var w = 0; w < 5; w++) if (ox >= WIN[w][0] && ox <= WIN[w][1]) { c = winc[w]; break; }
        }
        put(X0 + X, Y0 + Y, c[0], c[1], c[2], 1);
      }
    }
  }
  function wheel(wx, wy, r, a, c) {                 /* a sheave: its rim, eight spokes, its hub */
    var X0 = wx * Q + OX, Y0 = wy * Q + OY, R = r * Q, w = .7 * Q;
    for (var Y = Math.floor(Y0 - R - w - 1); Y <= Math.ceil(Y0 + R + w + 1); Y++)
      for (var X = Math.floor(X0 - R - w - 1); X <= Math.ceil(X0 + R + w + 1); X++) {
        var dx = X + .5 - X0, dy = Y + .5 - Y0, cov = w + .5 - Math.abs(Math.sqrt(dx * dx + dy * dy) - R);
        if (cov > 0) put(X, Y, c[0], c[1], c[2], cov > 1 ? 1 : cov);
      }
    for (var k = 0; k < 8; k++) {
      var an = a + k * PI / 4;
      seg(wx, wy, wx + Math.cos(an) * (r - 1), wy + Math.sin(an) * (r - 1), .75, c, 1);
    }
    round(wx, wy, 1.3, c, 1, 0);
  }
  function blink(x, y, ph) {                        /* a red lamp, lit at each turn of ph, fading */
    ph -= Math.floor(ph);
    var e = Math.exp(-ph * 3.2);
    round(x, y, 7, RED, .42 * e, 1);
    round(x, y, .9, mix([90, 30, 34], RED, .3 + .7 * e), 1, 0);
  }

  function stars(time, hat) {                       /* (app/home.c draw_sky's: each comes out, shines, fades, elsewhere) */
    var x0 = -OX / Q, wu = bw / Q, y0 = -OY / Q, hu = GROUND - 6 - y0;
    var n = Math.round(56 * wu * hu / (240 * 110));
    for (var i = 0; i < n; i++) {
      var period = 5 + 5 * rnd(i * 3 + 1), ph = time / period + rnd(i * 3 + 2), cyc = Math.floor(ph);
      ph -= cyc;
      var life = ph < .2 ? ph * 5 : ph < .7 ? 1 : ph < .9 ? (.9 - ph) * 5 : 0;
      if (life <= 0) continue;
      var h = hash(i * 977 + cyc * 131), x = x0 + h % Math.ceil(wu), y = y0 + 2 + (h >>> 8) % Math.max(1, Math.floor(hu));
      if (y >= GROUND - 4) continue;
      var bright = i % 5 === 0, tw = Math.min(1, ((.7 + .3 * Math.sin(time * 3 + i * 1.7)) + (bright ? hat * .8 : 0)) * life);
      var st = i % 7 === 3 ? [200, 220, 255] : i % 7 === 5 ? [255, 235, 200] : [255, 255, 240];
      var X = Math.floor(x * Q + OX + .5), Y = Math.floor(y * Q + OY + .5), r = st[0], g = st[1], b = st[2];
      put(X, Y, r, g, b, tw);
      put(X - 1, Y, r, g, b, .45 * tw); put(X + 1, Y, r, g, b, .45 * tw);
      put(X, Y - 1, r, g, b, .45 * tw); put(X, Y + 1, r, g, b, .45 * tw);
      put(X - 1, Y - 1, r, g, b, .15 * tw); put(X + 1, Y - 1, r, g, b, .15 * tw);
      put(X - 1, Y + 1, r, g, b, .15 * tw); put(X + 1, Y + 1, r, g, b, .15 * tw);
      if (bright)                                   /* (a cross of light) */
        for (var k = 2; k <= 3; k++) {
          var a = tw * (k === 2 ? .4 : .18);
          put(X - k, Y, r, g, b, a); put(X + k, Y, r, g, b, a); put(X, Y - k, r, g, b, a); put(X, Y + k, r, g, b, a);
        }
    }
  }
  function shooting(time) {                         /* now and then a shooting star, down to the left */
    var n = Math.floor(time / 11), f0 = (time - n * 11) / .7;
    if (f0 >= 1) return;
    var h = hash(Math.imul(n, 7919) + 17), x0 = 60 + h % 150, y0 = 4 + (h >>> 8) % 24;
    for (var k = 0; k < 11; k++) {
      var f = f0 - k * .03, g = f - .03;
      if (g < 0) break;
      seg(x0 - f * 70, y0 + f * 30, x0 - g * 70, y0 + g * 30, .7, [255, 255, 255], (230 - k * 20) / 256);
    }
  }
  function moon(mx, my, time) {                     /* (app/home.c draw_moon) */
    var r = 12, rc = 11, g = 14 + 3 * Math.sin(time * .6), a = .22 + .08 * Math.sin(time * .9) + .05 * Math.sin(time * 2.3);
    var ring = time * 5; ring -= Math.floor(ring / 19) * 19;
    var lit = mix([225, 222, 190], [255, 251, 230], (128 + 127 * Math.sin(time * 1.3)) / 256), e = r + g + 2;
    var Ya = Math.floor((my - e) * Q + OY), Yb = Math.min(Math.ceil((my + e) * Q + OY), (GROUND + 1) * Q + OY - 1);
    var Xa = Math.floor((mx - e) * Q + OX), Xb = Math.ceil((mx + e) * Q + OX);
    for (var Y = Ya; Y <= Yb; Y++)
      for (var X = Xa; X <= Xb; X++) {
        var fx = (X + .5 - OX) / Q - mx, fy = (Y + .5 - OY) / Q - my, qx0 = fx - 6, qy0 = fy + 4;
        var d1 = Math.sqrt(fx * fx + fy * fy), d2 = Math.sqrt(qx0 * qx0 + qy0 * qy0);
        if (d1 - r > g) continue;
        var inside = clamp((r - d1) * Q + .5);
        if (inside < 1 && d1 > 0) {                 /* its glow: as lit as its edge nearest (none by its dark part) */
          var dd = Math.max(d1, r), qx = fx / d1 * r - 6, qy = fy / d1 * r + 4;
          var edge = clamp((Math.sqrt(qx * qx + qy * qy) - rc) * .25 + .3), k = 1 - (dd - r) / g, w = dd - r - ring;
          var gl = (a * k * k + .12 * Math.exp(-w * w / 3) * (1 - ring / 19)) * edge;
          put(X, Y, 230, 230, 205, Math.min(1, gl) * (1 - inside));
        }
        if (inside > 0)                             /* the crescent, softer towards its dark side */
          put(X, Y, lit[0], lit[1], lit[2], inside * clamp((d2 - rc) * Q + .5) * clamp((d2 - rc) * .7 + .35));
      }
  }
  function ribbon(now, lv) {                        /* (scene.c sc_ribbon) */
    var time = now % 600000, am = 3 + 6 * lv, pY = null, cw = .6 * Q, hw = 2.2 * Q;
    for (var X = 0; X < bw; X++) {
      var x = (X + .5 - OX) / Q;
      var Yc = (48 - 18 * Math.sin(x / 240 * PI * 1.3 + .4) + am * Math.sin(x / 15 - time / 180) * Math.sin(x / 240 * PI)) * Q + OY;
      var ya = pY === null ? Yc : Math.min(pY, Yc), yb = pY === null ? Yc : Math.max(pY, Yc);
      pY = Yc;
      for (var Y = Math.floor(ya - hw); Y <= Math.ceil(yb + hw); Y++) {
        var yc = Y + .5, d = yc < ya ? ya - yc : yc > yb ? yc - yb : 0;
        var core = clamp(cw + .5 - d) * .95, halo = d < hw ? .25 * (1 - d / hw) * (1 - d / hw) : 0;
        put(X, Y, LAMP[0], LAMP[1], LAMP[2], core > halo ? core : halo);
      }
    }
  }
  function far(now) {                               /* (the page's) far heaps on the horizon, left of the scene */
    var x = -14, i = 0;
    while (x > -OX / Q - 30) {
      var h = 8 + 9 * rnd(i * 5 + 1), hw = h * 1.3 + 3;
      terricon(x, GROUND, hw, h, HUE[(i * 3) % 8], 40 + i, 0, .6);
      if (rnd(i * 5 + 3) > .3) {                    /* a light at its foot, flickering, now and then out */
        var lx = x + hw + 2 + 3 * rnd(i * 5 + 4), on = (hash(i * 13 + Math.floor(now / 5000)) & 1023) > 200 ? 1 : 0;
        var a = on * (.75 + .25 * Math.sin(now / 900 * (1 + rnd(i)) + i));
        round(lx, GROUND - .6, 3, LAMP, .3 * a, 1);
        round(lx, GROUND - .6, .55, LAMP, a, 0);
      }
      x -= hw + 8 + 16 * rnd(i * 5 + 2);
      i++;
    }
  }
  function chimney(now, beats) {                    /* (scene.c sc_works': brick, white bands at its top) */
    var chx = 34, cht = 38;
    for (var Y = Math.max(0, Math.floor(cht * Q + OY)); Y < Math.min(bh, GROUND * Q + OY); Y++) {
      var y = (Y + .5 - OY) / Q, t = (y - cht) / (GROUND - cht), hw = 3 + 2.2 * t;
      var band = Math.floor((y - cht) / 9) % 2 === 0 && y < cht + 30, mortar = !band && (Y - OY) % (2 * Q) === 0;
      var xa = (chx - hw) * Q + OX, xb = (chx + hw) * Q + OX;
      for (var X = Math.floor(xa); X < Math.ceil(xb); X++) {
        var cov = Math.min(X + 1, xb) - Math.max(X, xa);
        if (cov <= 0) continue;
        var x = (X + .5 - OX) / Q;
        var col = night(band ? [214, 214, 206] : mix([150, 72, 52], [96, 50, 40], (x - chx + hw) / (2 * hw)));
        if (x > chx + hw - 1) col = mix(col, MOON, .28);
        if (mortar) col = mul(col, .82);
        put(X, Y, col[0], col[1], col[2], cov > 1 ? 1 : cov);
      }
    }
    for (var i = 0; i < 8; i++) {                   /* its smoke, by night too (the page's) */
      var age = now / 5200 + i / 8;
      age -= Math.floor(age);
      round(chx + 2 + age * 30 + Math.sin(age * 5 + i) * 1.6, cht - 3 - age * 24, 2 + age * 6.5, SMOKE,
            .5 * (1 - age) * Math.min(1, age * 5), 2);
    }
    blink(chx, cht - 1.2, beats / 2 + .5);
  }
  function gallery(beats) {                         /* the conveyor gallery, up to the big headframe's left leg */
    var x0 = 92, y0 = 136, x1 = 129, y1 = 84;
    seg(x0, y0, x1, y1, 1, STEEL, 1);
    seg(x0, y0 - 7, x1, y1 - 7, 1, STEEL, 1);
    if (WINTER) seg(x0, y0 - 7.8, x1, y1 - 7.8, .7, SNOW, .9);
    for (var i = 0; i <= 6; i++) {
      var t = i / 6, x = x0 + (x1 - x0) * t, y = y0 + (y1 - y0) * t;
      seg(x, y, x, y - 7, .9, STEEL, 1);
      if (i % 2 === 0 && i < 6) seg(x, y, x, 142, 1, STEEL, 1);
    }
    for (var k = 0; k < 4; k++) {                   /* (the page's) the skips going up it, a beat apart */
      var u = beats / 4 + k / 4;
      u -= Math.floor(u);
      var a = Math.min(1, u * 8, (1 - u) * 8), sx = x0 + (x1 - x0) * u, sy = y0 + (y1 - y0) * u - 3.5;
      round(sx, sy, 4, LAMP, .22 * a, 1);
      round(sx, sy, 1.15, [255, 196, 110], .9 * a, 0);
    }
  }
  function house(now, beats, turn) {                /* the headframe's ropes, the winding house, its windows' light */
    var Hs = SP.WINDING_HOUSE, wx = 240 - Hs.w, wy = GROUND - Hs.h, winc = [], lit = [];
    [[150, 42, wx + 8, wy + 11, 1], [160, 66, wx + 9, wy + 12, -1.25]].forEach(function (r) {
      seg(r[0], r[1], r[2], r[3], .75, ROPE, 1);
      var dx = r[2] - r[0], dy = r[3] - r[1], L = Math.sqrt(dx * dx + dy * dy), run = turn * 7 * r[4];
      for (var d = (run % 14 + 14) % 14; d < L; d += 14) {   /* (the page's) the rope running with its sheave */
        var t0 = d / L, t1 = Math.min(1, (d + 2.5) / L);
        seg(r[0] + dx * t0, r[1] + dy * t0, r[0] + dx * t1, r[1] + dy * t1, .75, [176, 192, 226], .5);
      }
    });
    var k = Math.floor(now / 4000), f = clamp((now - k * 4000) / 450);
    f = f * f * (3 - 2 * f);
    for (var w = 0; w < 5; w++) {                   /* each window on or off as the FM-1's, going over softly */
      var on = (hash(w * 7 + k) & 1023) > 300 ? 1 : 0, was = (hash(w * 7 + k - 1) & 1023) > 300 ? 1 : 0;
      var l = (was + (on - was) * f) * (.9 + .1 * Math.sin(now / 1000 * (4.3 + w * .7) + w * 1.9));
      lit.push(l);
      winc.push(mix([40, 56, 90], LAMP, l));
    }
    sprite(Hs, wx, wy, winc);
    if (WINTER) garland(wx, wy, beats);
    for (w = 0; w < 5; w++)
      if (lit[w] > .03) round(wx + (WIN[w][0] + WIN[w][1] + 1) / 2, wy + 22.5, 7, LAMP, .16 * lit[w], 1);
    var vx = wx + Math.round(Hs.w * .78), vy = wy + Hs.vent;
    for (var j = 0; j < 3; j++) {                   /* (the page's) steam over its roof, every other beat */
      var age = (beats - (Math.floor(beats / 2) * 2 - 2 * j)) / 6;
      if (age >= 0 && age < 1)
        round(vx - age * 9, vy - 1.5 - age * 15, 1.2 + age * 4, STEAM, .4 * (1 - age) * Math.min(1, age * 7), 2);
    }
    return function () {                            /* (their light on the ground, over the plain) */
      for (var w = 0; w < 5; w++)
        if (lit[w] > .03) {
          var X0 = (wx + (WIN[w][0] + WIN[w][1] + 1) / 2) * Q + OX, Y0 = (GROUND + 2.5) * Q + OY, RX = 6 * Q, RY = 2.2 * Q;
          for (var Y = Math.floor(Y0 - RY); Y <= Y0 + RY; Y++)
            for (var X = Math.floor(X0 - RX); X <= X0 + RX; X++) {
              var u = (X + .5 - X0) / RX, v = (Y + .5 - Y0) / RY, q = 1 - u * u - v * v;
              if (q > 0) put(X, Y, LAMP[0], LAMP[1], LAMP[2], .13 * lit[w] * q * q);
            }
        }
    };
  }
  function garland(wx, wy, beats) {                 /* (the page's) a garland along the winding house's roof, chasing in
                                                     * time */
    var Hs = SP.WINDING_HOUSE, C = [[255, 70, 70], [255, 200, 60], [90, 230, 120], [90, 160, 255]], ch = Math.floor(beats * 2);
    for (var x = 3, k = 0; x < Hs.w - 1; x += 4, k++) {
      var y = Hs.tops[x], on = (k + ch) % 4 === 0 ? 1 : .35, c = C[k % 4];
      if (y >= Hs.h) continue;
      round(wx + x + .5, wy + y + .3, 2.6, c, .3 * on, 1);
      round(wx + x + .5, wy + y + .3, .6, mix([60, 60, 70], c, .4 + .6 * on), 1, 0);
    }
  }
  function snowfall(now, near, hat) {               /* (the page's) snow falling: the far flakes (behind the front
                                                     * terricons), the near ones (before them), drifting */
    var T = now * .001, wu = bw / Q + 40, hu = bh / Q + 20, n = Math.round(wu * hu / (near ? 420 : 220));
    for (var i = 0; i < n; i++) {
      var id = i * 2 + near, z = near ? .6 + .4 * rnd(id * 7 + 3) : .2 + .35 * rnd(id * 7 + 3);
      var y = (rnd(id * 7 + 2) * hu + T * (5 + 13 * z)) % hu - 10, x = (rnd(id * 7 + 1) * wu - T * 3 * z) % wu;
      if (x < 0) x += wu;
      x += Math.sin(T * (.5 + .6 * rnd(id * 7 + 4)) + id) * (1.5 + 3 * z) - 20 - OX / Q;
      y -= OY / Q;
      if (near) round(x, y, .35 + .6 * z, [235, 240, 255], Math.min(1, .75 + .3 * hat * rnd(id)), 0);
      else put(Math.floor(x * Q + OX), Math.floor(y * Q + OY), 225, 232, 248, .35 + .6 * z);
    }
  }
  function glints(now) {                            /* (the page's) the snow on the ground glinting */
    var wu = bw / Q, n = Math.round(wu * .5), deep = bh / Q - OY / Q - GROUND - 2;
    for (var i = 0; i < n; i++) {
      var tw = Math.sin(now / 1000 * (1.2 + 2 * rnd(i * 5 + 13)) + i * 2.3);
      if (tw > .6)
        put(Math.floor((rnd(i * 5 + 11) * wu - OX / Q) * Q + OX), Math.floor((GROUND + 2 + rnd(i * 5 + 12) * deep) * Q + OY),
            235, 240, 255, (tw - .6) * 2.2);
    }
  }
  function horizon(kick) {                          /* the horizon, flaring at each kick (its glow: the page's) */
    var a = (.35 + .55 * kick) * .9, Y0 = GROUND * Q + OY;
    for (var k = -3 * Q; k < 3 * Q; k++) {
      var Y = Y0 + k;
      if (Y < 0 || Y >= bh) continue;
      var al = k >= 0 && k < Q ? a : k < 0 ? a * .3 * Math.pow(1 + k / (3 * Q), 2) : a * .25 * Math.pow(1 - (k - Q) / (2 * Q), 2);
      for (var X = 0; X < bw; X++) put(X, Y, 255, 46, 147, al);
    }
  }
  function terricon(tx, base, hw, h, col, seed, glow, fog) {   /* (scene.c sc_terricon, by night; finer, smooth) */
    var CX = tx * Q + OX, CXi = Math.floor(CX), N = hw * .55 > 8 ? Math.floor(hw * .55 + .5) : 8;
    var cr = col[0], cg = col[1], cb = col[2], rimA = Math.min(1, .6 + .4 * glow), caps = null;
    if (WINTER) {                                   /* (the snow cap's line across it, ahead: 64 steps) */
      caps = new Float32Array(65);
      for (var c0 = 0; c0 <= 64; c0++) {
        var cu = c0 / 32 - 1;
        caps[c0] = .78 + .05 * Math.sin(cu * 7 + seed * 1.3) + .025 * Math.sin(cu * 23 + seed);
      }
    }
    var Ya = Math.max(0, Math.floor((base - h - .5) * Q + OY)), Yb = Math.min(bh - 1, (base + 1) * Q + OY - 1);
    for (var Y = Ya; Y <= Yb; Y++) {
      var ys = (Y + .5 - OY) / Q - .5, t = (base - ys) / h;
      if (t > 1) continue;
      if (t < 0) t = 0;
      var lin = hw * (.88 * (1 - t) + .12), tc = (t - .9) / .1;
      var ww = t > .9 ? lin * Math.sqrt(Math.max(0, 1 - tc * tc)) : lin, WW = ww * Q;
      if (WW < .3) continue;
      var fade = clamp((.82 - t) / .25), dark = t > .7 ? (t - .7) / .3 * .85 : 0;
      var gl = glow > 0 ? Math.min(1, glow * (.35 + .45 * t) * fade + glow * .2) : 0;
      var lastK = -1e9, lastKK = -1e9, wob = 0, rr = 0, rg = 0, rb = 0, sk = 1, sn = 2;
      var Xa = Math.max(0, Math.floor(CX - WW)), Xb = Math.min(bw - 1, Math.ceil(CX + WW));
      for (var X = Xa; X <= Xb; X++) {
        var dx = X + .5 - CX, adx = dx < 0 ? -dx : dx, cov = WW + .5 - adx;
        if (cov <= 0) continue;
        if (cov > 1) cov = 1;
        var u = dx / WW;
        if (u < -1) u = -1; else if (u > 1) u = 1;
        var k = Math.floor((u + 1) * N * .5);
        if (k !== lastK) { wob = .9 * Math.sin(t * 11 + k * 1.7 + seed) * (1 - t) / N * 2; lastK = k; }
        var sv = (u + wob + 1) * N * .5, kk = Math.floor(sv), f = sv - kk;
        if (kk !== lastKK) {                        /* (a stripe's rock: two of the seven, mixed; its strata) */
          var hs = hash(Math.imul(kk + 64, 977) + Math.imul(seed, 7919)), ra = ROCK[hs % 7], rc = ROCK[(hs >>> 8) % 7];
          var m = .4 * ((hs >>> 16) & 255) / 255;
          rr = ra[0] + (rc[0] - ra[0]) * m; rg = ra[1] + (rc[1] - ra[1]) * m; rb = ra[2] + (rc[2] - ra[2]) * m;
          sk = 1 + .05 * Math.sin((base - ys) * 1.3 + kk * 2.1);
          sn = (hs >>> 24) & 1 ? .64 - .24 * ((hs >>> 25) & 127) / 127 : 2;   /* (in winter: how far down its ridge
                                                     * the snow, every other ridge) */
          lastKK = kk;
        }
        var shade = .78 - .38 * u;
        if (f < .3) shade *= 1 - .42 * fade;
        else if (f < .45 && u < .4) shade *= 1 + .22 * fade;
        var nz = (hash(((X - CXi) & 4095) * 7919 + Y * 131 + seed) & 255) / 255 - .5;   /* (grain) */
        shade *= sk * (1 + nz * .12) * .72;
        var pr = (rr + (70 - rr) * dark) * shade, pg = (rg + (62 - rg) * dark) * shade, pb = (rb + (70 - rb) * dark) * shade;
        pr += (40 - pr) * .14; pg += (60 - pg) * .14; pb += (120 - pb) * .14;
        if (caps && t > .25) {                      /* (the page's) snow: a cap, streaks down the ridges */
          var sw = t > caps[((u + 1) * 32) | 0] ? 1 : t > sn && f > .56 && f < .82 ? .55 * Math.min(1, (t - sn) * 8) : 0;
          if (sw) {
            var sl = (1.04 - .32 * u) * (1 + nz * .1);
            pr += (SNOW[0] * sl - pr) * sw; pg += (SNOW[1] * sl - pg) * sw; pb += (SNOW[2] * sl - pb) * sw;
          }
        }
        if (gl > 0 && f < .3) { pr += (cr - pr) * gl; pg += (cg - pg) * gl; pb += (cb - pb) * gl; }
        var e = (adx / Q - ww + 1.2) * Q + .5;      /* its rim in its track's colour */
        if (e > 0) { e = (e > 1 ? 1 : e) * rimA; pr += (cr - pr) * e; pg += (cg - pg) * e; pb += (cb - pb) * e; }
        if (fog > 0) { pr += (24 - pr) * fog; pg += (36 - pg) * fog; pb += (82 - pb) * fog; }
        put(X, Y, pr, pg, pb, cov);
      }
    }
  }

  var lev = [0, 0, 0, 0, 0, 0, 0, 0], hitAt = [], hS = [], gS = [], kickAt = -1e9, hatAt = -1e9, step = 0, levAt = 0, t0 = 0;
  for (var i0 = 0; i0 < 8; i0++) { hitAt.push(-1e9); hS.push((i0 < 4 ? 50 : 28) + VAR[i0]); gS.push(0); }
  function emit(at) {                               /* a step: its notes */
    var st = step % 16;
    for (var t = 0; t < 8; t++) {
      var v = PAT[t][st];
      if (v > 0) { lev[t] = Math.max(lev[t], v); hitAt[t] = at; if (t === 4) kickAt = at; if (t === 6) hatAt = at; }
    }
    step++;
  }
  function settle(now) {                            /* the levels falling; each terricon's height and glow after its
                                                     * own, smoothly: up in some 60 ms, down in 120 (the page's) */
    var dt = Math.min(250, Math.max(0, now - levAt));
    levAt = now;
    for (var t = 0; t < 8; t++) {
      lev[t] *= Math.exp(-dt / REL[t]);
      if (lev[t] < .004) lev[t] = 0;
      var a = lev[t], since = now - hitAt[t];
      if (DRUM[t] && since < 400) a += .6 * Math.exp(-since / 90);   /* (scene.c sc_amp: a drum's hit swelling it) */
      a = Math.min(a, 1);
      var to = (t < 4 ? 50 + 22 * Math.min(1, a * 1.3) : 28 + 16 * Math.min(1, a * 1.3)) + VAR[t];
      hS[t] += (to - hS[t]) * (1 - Math.exp(-dt / (to > hS[t] ? 60 : 120)));
      gS[t] += (a - gS[t]) * (1 - Math.exp(-dt / (a > gS[t] ? 25 : 90)));
    }
  }
  function size() {
    var W = cv.parentNode.clientWidth, H = cv.parentNode.clientHeight;
    var s = Math.max(2, Math.min(Math.round(W / 300), Math.floor(H / 184))), fp = s / Q;   /* (the page's pixels: a
                                                     * scene's unit, a canvas's) */
    bw = Math.ceil(W / fp); bh = Math.ceil(H / fp);
    OX = bw >= 240 * Q ? bw - 240 * Q : Math.round((bw - 240 * Q) / 2);
    OY = (bh > bw ? Math.max(158 * Q, Math.round(bh * .44)) : Math.round(bh * .95)) - FRONT * Q;   /* (the front's feet
                                                     * low in it, a strip of the plain under them) */
    cv.width = bw; cv.height = bh;
    cv.style.width = bw * fp + 'px'; cv.style.height = bh * fp + 'px';
    img = cx.createImageData(bw, bh); D = img.data; BG = new Uint8ClampedArray(D.length);
    for (var Y = 0; Y < bh; Y++) {                  /* the sky, its navy at the horizon; the plain, hazy there */
      var y = (Y + .5 - OY) / Q, c;
      if (y < GROUND + 1) c = mix([6, 11, 30], [20, 34, 82], clamp(1 - (GROUND + 1 - y) / 124));
      else if (y < FRONT) c = WINTER ? mix([42, 54, 92], [28, 38, 70], clamp((y - GROUND - 1) / 40))   /* (snowy) */
                                    : mix([13, 21, 50], [6, 11, 30], clamp((y - GROUND - 1) / 16));
      else c = WINTER ? mix([28, 38, 70], [12, 16, 34], clamp((y - FRONT) / 30)) : mix([6, 11, 30], [3, 5, 14], clamp((y - FRONT) / 30));
      for (var i = Y * bw * 4, e = i + bw * 4; i < e; i += 4) { BG[i] = c[0]; BG[i + 1] = c[1]; BG[i + 2] = c[2]; BG[i + 3] = 255; }
    }
  }
  function draw(now) {
    settle(now);
    var time = (now % 600000) * .001, beats = (now - t0) / BEAT, turn = beats * PI / 4;   /* (an eighth of a turn a beat) */
    var kick = now - kickAt < 600 ? Math.exp(-(now - kickAt) / 120) : 0, hat = now - hatAt < 600 ? Math.exp(-(now - hatAt) / 90) : 0;
    D.set(BG);
    stars(time, hat);
    shooting(time);
    moon(196, 26, time);
    ribbon(now, (lev[0] + lev[1] + lev[2] + lev[3]) * .25);
    if (OX > 0) far(now);
    chimney(now, beats);
    sprite(SP.HEADFRAME_SMALL, 64, GROUND + 10 - SP.HEADFRAME_SMALL.h, null);
    gallery(beats);
    sprite(SP.HEADFRAME, 124, 32, null);
    wheel(144, 47, 7, turn, night([196, 52, 40]));
    wheel(151, 71, 7, -turn * 1.25, night([196, 52, 40]));
    blink(124 + SP.HEADFRAME.mid, 32 + SP.HEADFRAME.top - 1.4, beats / 4);
    var spill = house(now, beats, turn);
    var a = Math.max(0, (GROUND + 1) * Q + OY) * bw * 4, b = Math.min(bh, FRONT * Q + OY) * bw * 4;
    if (b > a) D.set(BG.subarray(a, b), a);         /* the plain over the works' feet */
    spill();
    if (WINTER) glints(now);
    horizon(kick);
    if (WINTER) snowfall(now, 0, hat);
    var rows = [[4, 5, 6, 7], [0, 1, 2, 3]];        /* the drums' behind, the synths' in front; each row its tallest first */
    for (var r = 0; r < 2; r++) {
      rows[r].sort(function (p, q) { return hS[q] - hS[p]; });
      for (var j = 0; j < 4; j++) {
        var t = rows[r][j];
        if (r) terricon(FX[t], FRONT, hS[t] * 1.1 + 6, hS[t], HUE[t], 11 + t, gS[t], 0);
        else terricon(BX[t - 4], BACK, hS[t] * 1.15 + 6, hS[t], HUE[t], 11 + t, gS[t], .32);
      }
    }
    if (WINTER) snowfall(now, 1, hat);
    if (AMBER)
      for (var i = 0, e = D.length; i < e; i += 4) {
        var l = ((D[i] * 77 + D[i + 1] * 150 + D[i + 2] * 29) >> 8) * 3;
        D[i] = LUT[l]; D[i + 1] = LUT[l + 1]; D[i + 2] = LUT[l + 2];
      }
    cx.putImageData(img, 0, 0);
  }
  var running = false, raf = 0, last = 0, cost = 0, skip = 0;
  function frame(now) {
    if (!running) return;
    while (now - last >= STEP) { last += STEP; emit(last); }
    if (skip) skip--;
    else {
      var a = performance.now();
      draw(now);
      cost = cost * .9 + (performance.now() - a) * .1;
      skip = cost > 14 ? 1 : 0;                     /* (a slow machine: every other frame) */
    }
    raf = requestAnimationFrame(frame);
  }
  function start() {
    if (running || still) return;
    running = true; last = levAt = performance.now(); raf = requestAnimationFrame(frame);
  }
  function stop() { running = false; cancelAnimationFrame(raf); }
  size();
  t0 = levAt = performance.now();
  emit(t0 - 40);                                    /* (the first step just played: the picture alive at once) */
  for (var k0 = 0; k0 < 8; k0++) settle(t0 + k0 * 30);
  draw(t0 + 240);
  cv.classList.add('drawn');                        /* (hidden until it has its size: nothing on the page jumps) */
  window.addEventListener('resize', function () { size(); draw(performance.now()); });
  /* the bar that asks about Google Analytics (consent.js): over the strip of features, not on it, while the strip stands at
   * the window's foot (part-home.css, .tk-low) */
  var strip = document.querySelector('.feats'), root = document.documentElement;
  function low() {
    var r = strip.getBoundingClientRect(), up = window.innerHeight - r.top;
    root.classList.toggle('tk-low', up > 0 && r.bottom > window.innerHeight - 60);
    root.style.setProperty('--low', Math.max(0, Math.round(up)) + 'px');
  }
  if (strip) {
    low();
    window.addEventListener('resize', low);
    window.addEventListener('scroll', low, { passive: true });
  }
  if (still) return;                                /* (reduced motion: that one picture) */
  var seen = false;                                 /* (drawn only while it can be seen: in the window, the tab in front) */
  function look() { seen && !document.hidden ? start() : stop(); }
  new IntersectionObserver(function (es) { seen = es[es.length - 1].isIntersecting; look(); }).observe(cv);
  document.addEventListener('visibilitychange', look);
})();
