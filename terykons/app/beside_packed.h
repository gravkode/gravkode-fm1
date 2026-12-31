/* Written by tools/pack_beside.py: do not edit. What lies in the flash beside the image (app/beside.c) */
#define BESIDE_FM_LO 0x93000u
#define BESIDE_FM_PAD 0u
#define BESIDE_FM_LEN 16364u
#define BESIDE_FM_CRC 0x00BBEA5Du
#define BESIDE_SOUNDS_LO 0xF7000u
#define BESIDE_SOUNDS_PAD 0u
#define BESIDE_SOUNDS_LEN 20469u
#define BESIDE_SOUNDS_CRC 0x657FDCF9u
#define BESIDE_ART_AT 7050u              /* in the sounds' region: HOME's pictures, after the factory banks */
#define BESIDE_ART_LEN 5883u
#define BESIDE_WORDS_AT {17735u, 18968u, 12288u, 13840u, 12933u, 19868u}   /* SPEECH's banks of words, each in its region: */
#define BESIDE_WORDS_FM 0x0Cu             /* these (a bit each) in the FM banks', the rest in the sounds' */
