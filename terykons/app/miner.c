/* SPDX-License-Identifier: MPL-2.0
 * MASTER portrait. Coordinates relative to the centre of the helmet.
 * Dirt stays attached to the face as the head moves. */
static void miner_disc(int x, int y, int r, uint16_t c)
{
    int w = r;
    for (int i = 0; i <= r; i++) {
        while (w * w + i * i > r * r) w--;
        cv_rect(x - w, y + i, 2 * w + 1, 1, c);
        if (i) cv_rect(x - w, y - i, 2 * w + 1, 1, c);
    }
}

static void miner_draw(int y, uint32_t now)
{
    const int d = master_color[0], live = d && master_color[2];
    const uint16_t ink = RGB(10,12,17), coal = RGB(47,45,49), rust = RGB(143,66,34);
    const uint16_t skin = RGB(247,170,101), shade = RGB(191,104,55), gold = RGB(255,184,25);
    const uint16_t lamp = mix565(RGB(255,239,153), RGB(255,58,15), d * 2);
    const int pulse = seq.playing && now - ui.hit_at[SYNTH_S_TRACKS] < 84u;
    const int x = 120 + (d > 86 && pulse ? (int)(now / 40u % 3u) - 1 : 0);
    const int h = y + 8 + (pulse ? 2 : 0);
    cv_rect(0, y, 240, 120, ink);
    /* Pit lights and the rails of the drive scale. */
    for (int side = -1; side <= 1; side += 2) {
        for (int i = 0; i < 20; i++) {
            int w = i % 5 ? 12 : 21;
            cv_rect(120 + side * 92 - w / 2, y + 96 - i * 4, w, 2,
                    i * 5 < d ? (i < 12 ? gold : lamp) : coal);
        }
        for (int i = 0; i < d / 6; i++) {
            int age = (int)((now / 16u + (uint32_t)i * 47u) % 96u);
            cv_rect(x + side * (45 + (i * 17 + age / 6) % 28), y + 107 - age, 2, 3, i % 3 ? rust : gold);
        }
    }
    /* Jacket, ears and clean-shaven jaw. */
    for (int i = 0; i < 27; i++)
        cv_rect(x - 30 - i, h + 91 + i, 61 + 2 * i, 1, i < 3 ? rust : coal);
    for (int side = -1; side <= 1; side += 2) {
        miner_disc(x + side * 32, h + 57, 9, shade);
        miner_disc(x + side * 33, h + 58, 5, rust);
        cv_rect(x + side * 36 - 4, h + 101, 9, 12, gold);
    }
    for (int i = 0; i < 71; i++) {
        int w = i < 37 ? 34 : i < 55 ? 32 : 32 - (i - 54) * 3 / 2;
        cv_rect(x - w, h + 32 + i, 2 * w + 1, 1, ink);
        if (i < 68) cv_rect(x - w + 3, h + 32 + i, 2 * w - 5, 1, shade);
        if (i < 64) cv_rect(x - w + 6, h + 32 + i, 2 * w - 14, 1, i < 15 ? rust : skin);
    }
    for (int i = 0; i < d * d / 50; i++) {
        uint32_t r = (uint32_t)(i + 1) * 2654435761u;
        int u = (int)((r >> 10) % 55u) - 27, v = (int)((r >> 23) % 27u) + 49;
        if (u < -6 || u > 6) cv_rect(x + u, h + v, 2 + i % 4, 2 + i % 3, i % 4 ? coal : rust);
    }
    /* Eyebrows lean in, the eyes narrow and the jaw opens. */
    const int blink = now % 3700u < 95u;
    for (int side = -1; side <= 1; side += 2) {
        const int eye = x + side * 15;
        cv_rect(eye - 10, h + 52, 21, 13, ink);
        if (!blink) {
            cv_rect(eye - 8, h + 54, 17, 9, C_WHITE);
            cv_rect(eye - 4 - side * 2, h + 54, 8, 9, ink);
            cv_rect(eye - 3 - side * 2, h + 54, 2, 3, lamp);
        }
        for (int i = 0; i < 23; i++) {
            const int brow = h + 47 + (12 - i) * d / 180 + d / 30;
            cv_rect(x + side * (4 + i), brow, 2, 6, ink);
        }
        cv_line(x + side * 19, h + 67, x + side * 26, h + 64, rust);
    }
    cv_rect(x - 5, h + 61, 11, 10, shade);
    cv_rect(x - 7, h + 68, 15, 5, rust);
    cv_rect(x - 4, h + 65, 7, 5, skin);
    for (int i = -16; i <= 16; i++) {
        const int lip = h + 77 + i * i * (d - 40) / 2400;
        cv_rect(x + i, lip - 2, 1, 4 + d / 8, ink);
        if (d > 32 && i > -14 && i < 14 && i % 5)
            cv_rect(x + i, lip, 1, 2 + d / 30, C_WHITE);
        if (d > 75 && i > -10 && i < 10) cv_rect(x + i, lip + d / 8 - 3, 1, 3, rust);
    }
    /* Ribbed hard hat with a headlamp. */
    for (int i = 0; i < 33; i++) {
        int w = 36 - (32 - i) * (32 - i) / 40;
        cv_rect(x - w, h + 5 + i, 2 * w + 1, 1, rust);
        cv_rect(x - w + 3, h + 5 + i, 2 * w - 9, 1, gold);
    }
    for (int side = -1; side <= 1; side += 2) {
        cv_rect(x + side * 18 - 2, h + 10, 5, 23, shade);
        cv_rect(x + side * 18 - 2, h + 10, 2, 23, C_WHITE);
    }
    cv_rect(x - 36, h + 26, 73, 9, coal);
    cv_rect(x - 42, h + 36, 85, 8, rust);
    cv_rect(x - 41, h + 36, 83, 4, gold);
    miner_disc(x, h + 24, 16, ink);
    miner_disc(x, h + 24, 13, shade);
    miner_disc(x, h + 24, 11, coal);
    miner_disc(x, h + 24, live && pulse ? 10 : 8, live ? lamp : C_DIM);
    miner_disc(x - 2, h + 21, live ? 4 : 2, C_WHITE);
}
