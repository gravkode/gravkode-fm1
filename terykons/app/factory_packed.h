/* Made by terykons/music/pack.py from the songs in terykons/music/factory.json: do not edit, compose. */
#define DEMOS 6u                             /* the styles: a demo each, and a song it is a pattern of */
#define FACTORY_N 45u                        /* the demos, then each song's other patterns */
static const char *const DEMO_NAME[DEMOS] = {"TECHNO", "AMBIENT", "ELECTRO", "HARD TECHNO", "ACID TECHNO", "DUB TECHNO"};
static const char *const DEMO_SHOWS[DEMOS] = {"NIGHT SHIFT", "FIRST LIGHT", "RELAY", "REDLINE", "BLACK GOLD", "SMOULDER"};
typedef struct {
    uint16_t at;                         /* its bits in FACTORY_BITS */
    int8_t after;                        /* the one it is told from (in the flash by then), -1 none */
    uint32_t sum, crc;                   /* demo_sum_of it; all its bytes' CRC-32 */
} factory_t;
static const factory_t FACTORY[FACTORY_N] = {
    {0u, -1, 0x3DDD6B06u, 0x4E76CA31u},   /* TECHNO, NIGHT SHIFT: the demo, its song's pattern 3: 995 bytes */
    {995u, -1, 0x7C1883A3u, 0x82B0953Bu},   /* AMBIENT, FIRST LIGHT: the demo, its song's pattern 2: 1470 bytes */
    {2465u, -1, 0x58330B96u, 0xB41A07E9u},   /* ELECTRO, RELAY: the demo, its song's pattern 7: 1251 bytes */
    {3716u, -1, 0xFB65CD3Du, 0x976FCA2Au},   /* HARD TECHNO, REDLINE: the demo, its song's pattern 7: 999 bytes */
    {4715u, -1, 0x1D0A6817u, 0xE46A8AB2u},   /* ACID TECHNO, BLACK GOLD: the demo, its song's pattern 6: 1253 bytes */
    {5968u, -1, 0xFEED913Fu, 0x9944CBB7u},   /* DUB TECHNO, SMOULDER: the demo, its song's pattern 2: 933 bytes */
    {6901u, 0, 0x104FF3B8u, 0x23B00D85u},   /* TECHNO: its song's pattern 1: 165 bytes */
    {7066u, 0, 0xB93E335Au, 0x7D1E6CA5u},   /* TECHNO: its song's pattern 2: 152 bytes */
    {7218u, 7, 0xA2CEE950u, 0xB72F8650u},   /* TECHNO: its song's pattern 4: 229 bytes */
    {7447u, 7, 0x89E7E876u, 0x6B086BD6u},   /* TECHNO: its song's pattern 5: 745 bytes */
    {8192u, 0, 0x56E10A43u, 0xF1BF41D1u},   /* TECHNO: its song's pattern 6: 338 bytes */
    {8530u, 10, 0xE4CE895Cu, 0xADEA0F4Bu},   /* TECHNO: its song's pattern 7: 159 bytes */
    {8689u, 10, 0xD0299EA8u, 0x4CA4D23Du},   /* TECHNO: its song's pattern 8: 182 bytes */
    {8871u, 1, 0xE0178BF8u, 0xF650BFE7u},   /* AMBIENT: its song's pattern 1: 405 bytes */
    {9276u, 1, 0x0B3D4A84u, 0x4F8DB040u},   /* AMBIENT: its song's pattern 3: 323 bytes */
    {9599u, 1, 0x258AAC8Fu, 0x564BE571u},   /* AMBIENT: its song's pattern 4: 793 bytes */
    {10392u, 15, 0xC60E3EADu, 0x26091C44u},   /* AMBIENT: its song's pattern 5: 803 bytes */
    {11195u, 15, 0xE8C31060u, 0x837D8C6Au},   /* AMBIENT: its song's pattern 6: 481 bytes */
    {11676u, 2, 0xB9D87E0Cu, 0x7D4DE15Du},   /* ELECTRO: its song's pattern 1: 536 bytes */
    {12212u, 2, 0x46331F9Du, 0x8BAB4969u},   /* ELECTRO: its song's pattern 2: 415 bytes */
    {12627u, 19, 0x54917E4Cu, 0xDCF7927Eu},   /* ELECTRO: its song's pattern 3: 183 bytes */
    {12810u, 20, 0xE1B41A1Bu, 0x2B66032Fu},   /* ELECTRO: its song's pattern 4: 460 bytes */
    {13270u, 19, 0x05D8FC8Fu, 0x0FE59BB4u},   /* ELECTRO: its song's pattern 5: 694 bytes */
    {13964u, 19, 0xDF317ABFu, 0xE13CE431u},   /* ELECTRO: its song's pattern 6: 695 bytes */
    {14659u, 20, 0x5EB58410u, 0x377FBF84u},   /* ELECTRO: its song's pattern 8: 347 bytes */
    {15006u, 3, 0xC8B86FC8u, 0xF6097154u},   /* HARD TECHNO: its song's pattern 1: 201 bytes */
    {15207u, 25, 0x9E5121FEu, 0x3A9DC696u},   /* HARD TECHNO: its song's pattern 2: 230 bytes */
    {15437u, 26, 0x5ABA0C26u, 0xB1C25E12u},   /* HARD TECHNO: its song's pattern 3: 153 bytes */
    {15590u, 26, 0x23E76ACAu, 0xFA533691u},   /* HARD TECHNO: its song's pattern 4: 149 bytes */
    {15739u, 28, 0xE1F8A44Au, 0x806B06D9u},   /* HARD TECHNO: its song's pattern 5: 420 bytes */
    {16159u, 29, 0x5E0A2656u, 0x25D36E0Eu},   /* HARD TECHNO: its song's pattern 6: 813 bytes */
    {16972u, 3, 0xA5215936u, 0x6370A998u},   /* HARD TECHNO: its song's pattern 8: 114 bytes */
    {17086u, 4, 0x14CC0F27u, 0x6396AAA3u},   /* ACID TECHNO: its song's pattern 1: 364 bytes */
    {17450u, 32, 0xE62C9C1Bu, 0x271DC15Eu},   /* ACID TECHNO: its song's pattern 2: 492 bytes */
    {17942u, 33, 0xB4DB85CBu, 0x92B3C716u},   /* ACID TECHNO: its song's pattern 3: 477 bytes */
    {18419u, 34, 0x478B74A0u, 0x1529C377u},   /* ACID TECHNO: its song's pattern 4: 495 bytes */
    {18914u, 35, 0x6FC61AE9u, 0xA23B18DFu},   /* ACID TECHNO: its song's pattern 5: 916 bytes */
    {19830u, 32, 0xBF145D56u, 0x88FDC6A3u},   /* ACID TECHNO: its song's pattern 7: 102 bytes */
    {19932u, 4, 0x90D0F980u, 0x0C6C6B1Fu},   /* ACID TECHNO: its song's pattern 8: 335 bytes */
    {20267u, 5, 0x799D1955u, 0x11A85083u},   /* DUB TECHNO: its song's pattern 1: 82 bytes */
    {20349u, 5, 0x4032260Du, 0xB72E5F91u},   /* DUB TECHNO: its song's pattern 3: 178 bytes */
    {20527u, 5, 0x6FAD2A53u, 0xAE9AD45Eu},   /* DUB TECHNO: its song's pattern 4: 217 bytes */
    {20744u, 40, 0xB0B9BEFAu, 0x1825D188u},   /* DUB TECHNO: its song's pattern 5: 367 bytes */
    {21111u, 5, 0x6FAA6F92u, 0x82352295u},   /* DUB TECHNO: its song's pattern 6: 298 bytes */
    {21409u, 43, 0x516C7022u, 0xAD8A0875u},   /* DUB TECHNO: its song's pattern 7: 248 bytes */
};
#define FACTORY_LEN 21657u                    /* their bits, all of them, and the CRC-32 of those */
#define FACTORY_CRC 0x3DC01962u
#define FACTORY_PAD 0u                        /* bytes before them in the flash (pack.py, flash_right) */
typedef struct {
    uint8_t first, n;                    /* its patterns but the demo */
    uint8_t row, rows, stop;             /* in FACTORY_ROWS; at its end: stop */
    uint16_t seconds;
} factory_song_t;
static const factory_song_t FACTORY_SONG[DEMOS] = {
    {6, 7, 0, 10, 1, 196},   /* TECHNO */
    {13, 5, 10, 6, 1, 233},   /* AMBIENT */
    {18, 7, 16, 13, 1, 177},   /* ELECTRO */
    {25, 7, 29, 16, 1, 201},   /* HARD TECHNO */
    {32, 7, 45, 15, 1, 201},   /* ACID TECHNO */
    {39, 6, 60, 10, 1, 218},   /* DUB TECHNO */
};
static const song_row_t FACTORY_ROWS[70] = {   /* (pattern: the piece) */
    {6, 1, 0xC0}, {6, 1, 0x00}, {7, 2, 0x00}, {0, 2, 0x00}, {8, 1, 0x00}, {9, 1, 0x00}, {10, 2, 0x00}, {11, 2, 0x00}, {10, 1, 0x20}, {12, 1, 0x00},
    {13, 1, 0x00}, {1, 1, 0x00}, {14, 1, 0x00}, {15, 1, 0x00}, {16, 1, 0x00}, {17, 1, 0x00},
    {18, 1, 0x23}, {18, 1, 0x00}, {19, 1, 0x00}, {20, 1, 0x00}, {21, 1, 0x00}, {20, 1, 0x00}, {22, 1, 0x00}, {23, 1, 0x00}, {2, 1, 0x04}, {2, 1, 0x00}, {21, 1, 0x00}, {2, 1, 0x00}, {24, 1, 0x00},
    {25, 1, 0xAA}, {25, 1, 0x88}, {25, 2, 0x00}, {26, 2, 0x08}, {26, 1, 0x00}, {27, 1, 0x00}, {28, 2, 0x00}, {29, 1, 0x60}, {29, 1, 0x00}, {30, 1, 0x00}, {3, 4, 0x00}, {31, 2, 0x00}, {3, 2, 0x00}, {28, 1, 0x00}, {25, 2, 0x00}, {25, 1, 0xD2},
    {32, 1, 0xA7}, {32, 1, 0x24}, {32, 2, 0x00}, {33, 4, 0x00}, {34, 2, 0x00}, {33, 2, 0x00}, {35, 1, 0x00}, {36, 1, 0x00}, {4, 4, 0x00}, {38, 2, 0x00}, {4, 1, 0x32}, {4, 2, 0x00}, {37, 1, 0x04}, {37, 1, 0xA4}, {37, 1, 0xE6},
    {39, 1, 0x40}, {39, 1, 0x00}, {5, 2, 0x01}, {5, 2, 0x00}, {40, 1, 0x00}, {41, 2, 0x00}, {42, 1, 0x00}, {43, 2, 0x00}, {43, 1, 0x81}, {44, 1, 0x00},
};
static const uint8_t FACTORY_LIVE[303] = {   /* a LIVE set for each demo (live.json) */
    9,3,0,8,7,0,8,13,0,18,48,0,14,49,0,7,52,0,8,56,0,8,58,0,6,59,0,6,8,127,100,184,28,186,16,187,8,141,30,252,20,253,26,241,8,15,173,82,0,   /* TECHNO */
    9,1,0,244,2,0,244,4,0,222,7,0,236,10,0,20,13,0,16,56,0,6,58,0,14,59,0,8,9,127,70,184,12,186,30,187,14,141,16,252,20,253,20,232,24,240,6,15,174,145,0,   /* AMBIENT */
    12,7,0,8,8,0,20,10,0,14,15,0,14,25,0,5,48,0,10,49,0,4,52,0,10,53,0,8,56,0,4,58,0,8,59,0,6,7,127,100,184,35,186,25,138,20,141,25,252,14,253,20,15,13,50,0,   /* ELECTRO */
    11,2,0,8,3,0,2,6,0,8,8,0,14,10,0,20,11,0,20,24,0,12,49,0,5,56,0,10,58,0,14,59,0,8,6,127,100,184,40,186,30,187,12,252,16,253,20,15,45,242,0,   /* HARD TECHNO */
    9,7,0,6,8,0,20,13,0,14,48,0,12,50,0,10,51,0,20,52,0,6,56,0,14,58,0,10,7,127,100,184,45,186,45,138,30,232,28,253,30,252,12,15,172,50,0,   /* ACID TECHNO */
    9,2,0,18,6,0,8,13,0,20,25,0,12,48,0,12,49,0,6,52,0,8,56,0,8,59,0,6,8,127,100,184,28,186,14,187,8,141,30,252,20,253,26,241,8,15,173,210,0,   /* DUB TECHNO */
};
