/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* Terykons, a synthesizer for the M-VAVE FM-1 on Mutable Instruments Plaits' engines, grown from fm1-base's
 * template. This header is the app's half of the contract with the platform (device/unity.c, host/plat_host.c). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "TERYKONS"
#define APP_SPLASH_RGB RGB(60, 210, 185)   /* (0.25.1) the name on the splash screen, in the theme's teal */
#define APP_BIG_FONT FONT_M              /* the calibration's names (OCT- + OCT+ at power-on): FONT_L has a few letters */
#define APP_SPLASH                       /* (0.36) app_splash: the logo, Terykons under its ridge */
void app_splash(void);
#define APP_PALETTE 10u                  /* (0.25.1) device/gfx.c PALETTES: AMBER MONO (0.47; TEAL 0.25.1..0.46,
                                          * amber before) */
/* (0.45) Terykons' own palettes, after fm1-base's five (GREEN, AMBER, CYAN, RED, MONO): 5..9, as saved (set.theme);
 * (0.46) 10 AMBER MONO */
#define APP_PALETTES \
    {"VIOLET", {NEUTRALS, RGB(146, 112, 255), RGB(198, 172, 255)}}, \
    {"TEAL", {NEUTRALS, RGB(30, 196, 170), RGB(120, 236, 212)}}, \
    {"ICE", {NEUTRALS, RGB(92, 156, 255), RGB(172, 208, 255)}}, \
    {"PINK", {NEUTRALS, RGB(236, 72, 150), RGB(255, 142, 198)}}, \
    {"LIME", {NEUTRALS, RGB(150, 206, 40), RGB(204, 240, 112)}}, \
    {"AMBER MONO", {NEUTRALS, RGB(255, 176, 40), RGB(255, 214, 140)}},
#define APP_MONO_PALETTE 10u             /* (0.46) THEME AMBER MONO: the whole screen in one hue (app_blit_filter) */
#define APP_BLIT_FILTER                  /* app_blit_filter: the screen's colours, last, before they go out */
#define APP_CPU_396                      /* (0.46) app_cpu_396: DEBUG's K3, the CPU at 396 MHz from the next start */
int app_cpu_396(void);
#define APP_RESTART                      /* (0.46) plat_restart: settings from a computer (files.c) */
#define APP_FILES                        /* (0.46) the companion's files (files.c): patterns, sounds, settings */
#define APP_COMPANION_EXTRAS "site=https://gravkode.github.io/gravkode-fm1/"
int app_file(uint32_t i, plat_file_info_t *f);
int app_file_read(uint32_t i, uint32_t off, uint8_t *dst, uint32_t n);
int app_file_begin(uint32_t i, uint32_t size);
int app_file_write(uint32_t i, uint32_t off, const uint8_t *src, uint32_t n);
int app_file_commit(uint32_t i, uint32_t size, uint32_t crc);
int app_file_delete(uint32_t i);
int app_file_busy(void);
#define APP_FILE_COUNT                   /* (the count fixed: app_file's name stays the one asked for) */
uint32_t app_file_count(void);
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_TOUCH                        /* velocity and pressure from the keys (lib/touch.h) */
#define FM1B_ERASE_SLICED 1              /* (1.1.1) the flash erased in windows of 1 ms, the sound and USB on between them;
                                          * 0.5 ms, between USB audio's packets, while a computer is connected to it
                                          * (base/device/usb_window.c). One window of 17 ms until then: a Mac lost its
                                          * packets and took 0.3-0.5 s to recover its stream. 2.9 KB of RAM */
#define APP_OVERLOAD                     /* app_overload: the renders fell behind, a voice falls silent */
void app_overload(void);
#define APP_SYSEX                        /* read-only dual-core debug snapshot over USB-MIDI */
int app_sysex(const uint8_t *p, uint32_t n);

/* (0.63) Bluetooth MIDI (fm1.toml ble, ble_stack = "own"; app/ble.c): the FM-1 is "Terykons XXXX" to a computer or
 * a phone; off until GLO's BT turns it on (the setting, read after the settings load); what the radio keeps is in
 * the app's own sector (ble/rec.c), not a store object: the data area has no pair of sectors left for one */
#define BLE_DEVICE_NAME "Terykons"
#define BLE_NAME_SEP " "
#define APP_BLE_STORE
#define APP_BLE_AT_BOOT (app_ble_on())
int app_ble_on(void);
#define APP_BTA_KEPT                     /* (1.10) Bluetooth audio's block (app/bt_audio.c) has the radio engine's table in it */

/* (1.6) Wi-Fi and Ableton Link (fm1.toml wifi, link, wifi_ap, usb_net): the networks kept and the mode are app/link.c's
 * record, in two sectors of its own (LINK_REC_LO), not a store object (none left) */
#define APP_WIFI_STORE
#define APP_BLIT_GAP                     /* (1.6) app_blit_gap: Link's packets between a frame's strips (app/link.c) */
uint8_t *app_wifi_store(void);
void app_wifi_store_dirty(void);

/* Object 2 holds the old 0.21 preset bank, retained for resumable migration. New expanded presets use their own
 * log E5000..ED000 (presets/store.c). Settings, panel calibration, legacy SEQ/DRUMS and the pattern bank keep
 * their addresses. No OBJ_BLE (0.10..0.62: no radio; 0.63: Bluetooth's record is ble/rec.c's sector, 0xD7000). */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_PRESETS, OBJ_SEQ, OBJ_DRUMS, OBJ_NOBJ };
#define APP_STORE_BOUNCE 1               /* (0.63) the store's RAM one 256-byte page, not a whole object's 3,840 B:
                                          * the same flash, the same results (base/device/storage.c) */
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u, 0xDA000u, 0xD8000u}

/* the contract: the platform calls these */
void app_init(void);                     /* boot: the engine, then the saved settings (or defaults) */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);   /* audio interrupt: n stereo frames, 24-bit */
void app_panic(void);                    /* silence now (before an update rewrites the flash) */
void app_ota_mute(int active);           /* an update running (1): no sound until it ends or is given up (0) */
void app_ui_init(void);                  /* the first screen, after the splash */
void app_frame(void);                    /* the UI: input and a redraw, about 60 times a second */
void app_input_only(void);               /* between frames: input only */
void app_say(const char *a, const char *b);   /* a short message on the screen and to a screen reader */

/* the host simulator's checks (host/plat_host.c "expect"): octave, wave, note (-1 none), dirty, turnsN */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
/* and its own command: save012 (the settings as 0.12 saved them, before the effect: a reboot loads that) */
#define APP_HOST_CMD
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d);
/* and its reboot: the UI's state forgotten, as the FM-1's RAM is at a restart */
#define APP_HOST_REBOOT
void app_host_reboot(void);
