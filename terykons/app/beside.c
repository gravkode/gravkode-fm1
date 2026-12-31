/* SPDX-License-Identifier: MPL-2.0 */
/* (1.10) What lies in the flash beside the image, as the factory music does (demos.c): the 6-OP FM engines' banks, the
 * factory banks, HOME's pictures and SPEECH's words (1.11 one bank of them, 1.16 all), 36 KB the image has no room for
 * since Bluetooth audio. The package carries them (fm1.toml extras, tools/pack_beside.py) and the update loader writes them
 * after the app. They are read in place, each region checked by its CRC at power-on. Without one (an update cut off at its very end) the rest plays as ever: 6-OP FM is
 * silent, the factory banks are not listed, HOME has no headframe, SPEECH says vowels for the words not there, and
 * the FM-1 says to install again.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */
#include "beside_packed.h"
#include "../ui/scene_sprites.h"             /* (its pictures' bytes: the simulator's and the browser's) */
_Static_assert(BESIDE_FM_LO >= PLAT_XDATA0_LO && BESIDE_FM_LO + BESIDE_FM_PAD + BESIDE_FM_LEN <= PLAT_XDATA0_HI, "the banks' sectors");
_Static_assert(BESIDE_SOUNDS_LO >= MUSIC_LO + ((FACTORY_PAD + FACTORY_LEN + 0xFFFu) & ~0xFFFu) &&
               BESIDE_SOUNDS_LO + BESIDE_SOUNDS_PAD + BESIDE_SOUNDS_LEN <= PLAT_XDATA1_HI, "the sounds' sectors: after the music's");
_Static_assert(BESIDE_FM_LEN > 3u * 4096u && BESIDE_SOUNDS_LEN > BESIDE_ART_AT + BESIDE_ART_LEN, "pack_beside.py's places: the words last");
static const uint16_t WORDS_AT[GRAV_WORD_BANKS] = BESIDE_WORDS_AT;   /* each bank of words, in its region */

static uint8_t beside_gone;                  /* a region is not there, or not right */
#ifdef PLAT_HOST
static const uint8_t *scene_art = SCENE_ART;
#else
static const uint8_t *scene_art;             /* HOME's pictures (ui/scene.c); 0: none */
#endif

static const uint8_t *beside_region(uint32_t at, uint32_t n, uint32_t crc)
{
    const uint8_t *const p = plat_data(at);
    if (p && bank_crc32(p, n, 0) == crc)
        return p;
    beside_gone = 1;
    return 0;
}

static void beside_init(void)                /* app_init, before any sound is loaded */
{
    beside_gone = 0;
#ifdef PLAT_HOST
    if (!music_flash)
        return;                              /* (as compiled in) */
#endif
    const uint8_t *const sounds = beside_region(BESIDE_SOUNDS_LO + BESIDE_SOUNDS_PAD, BESIDE_SOUNDS_LEN, BESIDE_SOUNDS_CRC);
    const uint8_t *const fm = beside_region(BESIDE_FM_LO + BESIDE_FM_PAD, BESIDE_FM_LEN, BESIDE_FM_CRC);
    grav_fm_at(fm);
    presets_at(sounds);
    scene_art = sounds ? sounds + BESIDE_ART_AT : 0;
    for (uint32_t b = 0; b < GRAV_WORD_BANKS; b++) {
        const uint8_t *const r = BESIDE_WORDS_FM >> b & 1u ? fm : sounds;
        grav_words_at(b, r ? r + WORDS_AT[b] : 0);
    }
}
