#include "common.h"
#include "ultra64.h"
#include "pak.h"
#include "include_asm.h"

typedef enum {
    FILE_TYPE_RAW,
    FILE_TYPE_LZ,
    FILE_TYPE_LZ_CHUNKED
} FileType;

typedef struct {
    /* 0x00 */ char *name;
    /* 0x04 */ u8 type;
    /* 0x08 */ u32 storedSize;
    /* 0x0C */ u32 size;
    /* 0x10 */ u32 firstChunkSize;
    /* 0x14 */ u32 romStart;
    /* 0x18 */ u32 romEnd;
} FileEntry; /* size = 0x1C */

typedef struct {
    /* 0x00 */ u8 unk00[8];
    /* 0x08 */ s32 status;
    /* 0x0C */ u8 unk0C[4];
} PakHandle; /* size = 0x10 */

typedef struct {
    /* 0x00 */ FileEntry *table;
    /* 0x04 */ s32 count;
    /* 0x08 */ PakHandle *handles[4];
    /* 0x18 */ u8 initialized[4];
} FileSystem; /* size = 0x1C */

/* Save block: SAVE_DATA_SIZE bytes of data, then an s32 byte-sum checksum.
   Kept as a byte array: an s32 member would raise the alignment and turn the
   struct copies in Save_Read from lwl/lwr into lw/sw. */
#define SAVE_DATA_SIZE 0xD90
typedef struct {
    /* 0x00 */ u8 data[0xDA0];
} SaveBlock; /* size = 0xDA0 */

#define LZ_CHUNK_HEADER_SIZE 8 /* u32 size of the next chunk + 4 bytes of padding */

typedef struct {
    /* 0x00 */ u8 ioMesg[0x18];
    /* 0x18 */ u8 queue[0x18];
    /* 0x30 */ void *msg;
    /* 0x34 */ u8 unk34[4];
    /* 0x38 */ void *buffer;
    /* 0x3C */ void *dst;
    /* 0x40 */ u8 unk40[4];
    /* 0x44 */ u8 active;
    /* 0x45 */ u8 type;
} AsyncRead; /* size = 0x48 */

typedef struct {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ u8 unk04[0x50];
} PakState; /* size = 0x54 */

extern PakState gRumbleState[];
extern u8 D_80102220[];

/* Every file in the ROM file area, in ROM order: symbol, name, type, stored size,
   size, first chunk size. ROM bounds come from the linker (rom_files_<sym>_ROM_START/END),
   so the table follows the files if anything before them changes size. */
#define ROM_FILES(X) \
    X(4X4_DUP, "4X4.DUP", FILE_TYPE_RAW, 0xAD, 0xAD, 0x0) \
    X(ACTNFNT_OVL, "ACTNFNT.OVL", FILE_TYPE_LZ, 0x2937, 0xE350, 0x0) \
    X(ACTNOVL1_OVL, "ACTNOVL1.OVL", FILE_TYPE_LZ, 0x33C5, 0x9CA8, 0x0) \
    X(ACTNOVL2_OVL, "ACTNOVL2.OVL", FILE_TYPE_LZ, 0x3118, 0x89B0, 0x0) \
    X(AIGRP_PRM, "AIGRP.PRM", FILE_TYPE_RAW, 0x8, 0x8, 0x0) \
    X(ARROWD_OBJ, "ARROWD.OBJ", FILE_TYPE_LZ, 0xA6, 0x134, 0x0) \
    X(ARROWL_OBJ, "ARROWL.OBJ", FILE_TYPE_LZ, 0xA4, 0x134, 0x0) \
    X(ARROWR_OBJ, "ARROWR.OBJ", FILE_TYPE_LZ, 0xA5, 0x134, 0x0) \
    X(ARROWU_OBJ, "ARROWU.OBJ", FILE_TYPE_LZ, 0xAC, 0x134, 0x0) \
    X(BISECTOR_CAR, "BISECTOR.CAR", FILE_TYPE_LZ, 0x7D79, 0xEA58, 0x0) \
    X(BISECTOR_CWH, "BISECTOR.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(BLACK_OVL, "BLACK.OVL", FILE_TYPE_LZ, 0x32DB, 0xB560, 0x0) \
    X(BRAKES_DUP, "BRAKES.DUP", FILE_TYPE_RAW, 0xAD, 0xAD, 0x0) \
    X(BUTTONS_OVL, "BUTTONS.OVL", FILE_TYPE_LZ, 0x376D, 0xF1D8, 0x0) \
    X(CATAPULT_CAR, "CATAPULT.CAR", FILE_TYPE_LZ, 0x7CB5, 0xD3A8, 0x0) \
    X(CATAPULT_CWH, "CATAPULT.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(CCCSND_BFX, "CCCSND.BFX", FILE_TYPE_RAW, 0xFAC, 0xFAC, 0x0) \
    X(CCCSND_BIN, "CCCSND.BIN", FILE_TYPE_RAW, 0x1, 0x1, 0x0) \
    X(CCCSND_PTR, "CCCSND.PTR", FILE_TYPE_RAW, 0x5C78, 0x5C78, 0x0) \
    X(CCCSND_WBK, "CCCSND.WBK", FILE_TYPE_RAW, 0x2CAB9E, 0x2CAB9E, 0x0) \
    X(CLOUD00_TEX, "CLOUD00.TEX", FILE_TYPE_RAW, 0x200, 0x200, 0x0) \
    X(CLOUD01_TEX, "CLOUD01.TEX", FILE_TYPE_RAW, 0x200, 0x200, 0x0) \
    X(CLOUD02_TEX, "CLOUD02.TEX", FILE_TYPE_RAW, 0x200, 0x200, 0x0) \
    X(CLOUD03_TEX, "CLOUD03.TEX", FILE_TYPE_RAW, 0x200, 0x200, 0x0) \
    X(CLOUD04_TEX, "CLOUD04.TEX", FILE_TYPE_RAW, 0x200, 0x200, 0x0) \
    X(DEORA_CAR, "DEORA.CAR", FILE_TYPE_LZ, 0x903B, 0xFEA8, 0x0) \
    X(DEORA_CWH, "DEORA.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(DESERT1_BLD, "DESERT1.BLD", FILE_TYPE_RAW, 0x44D1, 0x44D1, 0x0) \
    X(DESERT1_OBJ, "DESERT1.OBJ", FILE_TYPE_LZ, 0xFEE, 0x12F8, 0x0) \
    X(DESERT1_SCN, "DESERT1.SCN", FILE_TYPE_LZ, 0x11483, 0x16218, 0x0) \
    X(DESERT1_SKY, "DESERT1.SKY", FILE_TYPE_LZ, 0x62FA, 0x1069C, 0x0) \
    X(DESERT1_WLD, "DESERT1.WLD", FILE_TYPE_LZ, 0x47DE6, 0x66528, 0x0) \
    X(DESERT2_BLD, "DESERT2.BLD", FILE_TYPE_RAW, 0x4F82, 0x4F82, 0x0) \
    X(DESERT2_OBJ, "DESERT2.OBJ", FILE_TYPE_LZ, 0x10DD, 0x1448, 0x0) \
    X(DESERT2_SCN, "DESERT2.SCN", FILE_TYPE_LZ, 0xEF0F, 0x13088, 0x0) \
    X(DESERT2_SKY, "DESERT2.SKY", FILE_TYPE_LZ, 0x42BF, 0x1069C, 0x0) \
    X(DESERT2_WLD, "DESERT2.WLD", FILE_TYPE_LZ, 0x437E5, 0x63C68, 0x0) \
    X(DESERT3_BLD, "DESERT3.BLD", FILE_TYPE_RAW, 0x3460, 0x3460, 0x0) \
    X(DESERT3_OBJ, "DESERT3.OBJ", FILE_TYPE_LZ, 0xCAB, 0xF9C, 0x0) \
    X(DESERT3_SCN, "DESERT3.SCN", FILE_TYPE_LZ, 0xCF75, 0x112C0, 0x0) \
    X(DESERT3_SKY, "DESERT3.SKY", FILE_TYPE_LZ, 0x6D59, 0x1069C, 0x0) \
    X(DESERT3_WLD, "DESERT3.WLD", FILE_TYPE_LZ, 0x42304, 0x639C0, 0x0) \
    X(DOUBLEV_CAR, "DOUBLEV.CAR", FILE_TYPE_LZ, 0x97AC, 0xFE88, 0x0) \
    X(DOUBLEV_CWH, "DOUBLEV.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(DRAGSTER_CAR, "DRAGSTER.CAR", FILE_TYPE_LZ, 0x7F33, 0xE720, 0x0) \
    X(DRAGSTER_CWH, "DRAGSTER.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(EFFECTS_TEX, "EFFECTS.TEX", FILE_TYPE_RAW, 0x148F0, 0x148F0, 0x0) \
    X(ENGCARS_CDT, "ENGCARS.CDT", FILE_TYPE_RAW, 0xB21, 0xB21, 0x0) \
    X(ENGLISH_HWT, "ENGLISH.HWT", FILE_TYPE_RAW, 0x1635, 0x1635, 0x0) \
    X(ENGNAME_CHM, "ENGNAME.CHM", FILE_TYPE_RAW, 0x6C, 0x6C, 0x0) \
    X(ENGPWD_CHM, "ENGPWD.CHM", FILE_TYPE_RAW, 0x5E, 0x5E, 0x0) \
    X(ENVMAP1_TEX, "ENVMAP1.TEX", FILE_TYPE_RAW, 0x808, 0x808, 0x0) \
    X(EVILWEVL_CAR, "EVILWEVL.CAR", FILE_TYPE_LZ, 0xAFBB, 0x10AA0, 0x0) \
    X(EVILWEVL_CWH, "EVILWEVL.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(FORM5G_CAR, "FORM5G.CAR", FILE_TYPE_LZ, 0x6F4C, 0xB3B0, 0x0) \
    X(FORM5G_CWH, "FORM5G.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(GAUGEB_OBJ, "GAUGEB.OBJ", FILE_TYPE_LZ, 0xB0, 0x140, 0x0) \
    X(GAUGEDB_OBJ, "GAUGEDB.OBJ", FILE_TYPE_LZ, 0xAD, 0x140, 0x0) \
    X(GAUGER_OBJ, "GAUGER.OBJ", FILE_TYPE_LZ, 0xB0, 0x140, 0x0) \
    X(GAUGEY_OBJ, "GAUGEY.OBJ", FILE_TYPE_LZ, 0xAF, 0x140, 0x0) \
    X(GLACIAL1_BLD, "GLACIAL1.BLD", FILE_TYPE_RAW, 0x7EA7, 0x7EA7, 0x0) \
    X(GLACIAL1_OBJ, "GLACIAL1.OBJ", FILE_TYPE_LZ, 0xEDE, 0x11E8, 0x0) \
    X(GLACIAL1_SCN, "GLACIAL1.SCN", FILE_TYPE_LZ, 0x1302A, 0x18E20, 0x0) \
    X(GLACIAL1_SKY, "GLACIAL1.SKY", FILE_TYPE_LZ, 0x4BCC, 0x1069C, 0x0) \
    X(GLACIAL1_WLD, "GLACIAL1.WLD", FILE_TYPE_LZ, 0x3E6C5, 0x60390, 0x0) \
    X(GLACIAL2_BLD, "GLACIAL2.BLD", FILE_TYPE_RAW, 0x7139, 0x7139, 0x0) \
    X(GLACIAL2_OBJ, "GLACIAL2.OBJ", FILE_TYPE_LZ, 0xEF4, 0x1294, 0x0) \
    X(GLACIAL2_SCN, "GLACIAL2.SCN", FILE_TYPE_LZ, 0x1038E, 0x16480, 0x0) \
    X(GLACIAL2_SKY, "GLACIAL2.SKY", FILE_TYPE_LZ, 0x4AFF, 0x1069C, 0x0) \
    X(GLACIAL2_WLD, "GLACIAL2.WLD", FILE_TYPE_LZ, 0x36D80, 0x57840, 0x0) \
    X(GLACIAL3_BLD, "GLACIAL3.BLD", FILE_TYPE_RAW, 0x6F54, 0x6F54, 0x0) \
    X(GLACIAL3_OBJ, "GLACIAL3.OBJ", FILE_TYPE_LZ, 0xC2F, 0xFBC, 0x0) \
    X(GLACIAL3_SCN, "GLACIAL3.SCN", FILE_TYPE_LZ, 0x9E91, 0xC5C8, 0x0) \
    X(GLACIAL3_SKY, "GLACIAL3.SKY", FILE_TYPE_LZ, 0x4AFF, 0x1069C, 0x0) \
    X(GLACIAL3_WLD, "GLACIAL3.WLD", FILE_TYPE_LZ, 0x24CD8, 0x420E8, 0x0) \
    X(GOCART_CAR, "GOCART.CAR", FILE_TYPE_LZ, 0x91E2, 0xE9F8, 0x0) \
    X(GOCART_CWH, "GOCART.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(GULCHSTP_CAR, "GULCHSTP.CAR", FILE_TYPE_LZ, 0x8E29, 0xF250, 0x0) \
    X(GULCHSTP_CWH, "GULCHSTP.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(GYRO_DUP, "GYRO.DUP", FILE_TYPE_RAW, 0xAD, 0xAD, 0x0) \
    X(HANDLING_DUP, "HANDLING.DUP", FILE_TYPE_RAW, 0xAD, 0xAD, 0x0) \
    X(HAUNTED1_OBJ, "HAUNTED1.OBJ", FILE_TYPE_LZ, 0xADE, 0xDAC, 0x0) \
    X(HAUNTED2_BLD, "HAUNTED2.BLD", FILE_TYPE_RAW, 0x445C, 0x445C, 0x0) \
    X(HAUNTED2_OBJ, "HAUNTED2.OBJ", FILE_TYPE_LZ, 0x106B, 0x1410, 0x0) \
    X(HAUNTED2_SCN, "HAUNTED2.SCN", FILE_TYPE_LZ, 0x10097, 0x16890, 0x0) \
    X(HAUNTED2_SKY, "HAUNTED2.SKY", FILE_TYPE_LZ, 0x5FF6, 0x10658, 0x0) \
    X(HAUNTED2_WLD, "HAUNTED2.WLD", FILE_TYPE_LZ, 0x490CC, 0x71C08, 0x0) \
    X(HAUNTED3_BLD, "HAUNTED3.BLD", FILE_TYPE_RAW, 0x550F, 0x550F, 0x0) \
    X(HAUNTED3_OBJ, "HAUNTED3.OBJ", FILE_TYPE_LZ, 0xFC3, 0x1380, 0x0) \
    X(HAUNTED3_SCN, "HAUNTED3.SCN", FILE_TYPE_LZ, 0x975B, 0xC6EC, 0x0) \
    X(HAUNTED3_SKY, "HAUNTED3.SKY", FILE_TYPE_LZ, 0x5F96, 0x10694, 0x0) \
    X(HAUNTED3_WLD, "HAUNTED3.WLD", FILE_TYPE_LZ, 0x3677A, 0x5F0A8, 0x0) \
    X(HW500_CAR, "HW500.CAR", FILE_TYPE_LZ, 0x99D3, 0xF798, 0x0) \
    X(HW500_CWH, "HW500.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(JETHREAT_CAR, "JETHREAT.CAR", FILE_TYPE_LZ, 0xA027, 0xFA98, 0x0) \
    X(JETHREAT_CWH, "JETHREAT.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(KYLE_CAR, "KYLE.CAR", FILE_TYPE_LZ, 0x8FF9, 0xECA0, 0x0) \
    X(KYLE_CWH, "KYLE.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(LAKESTER_CAR, "LAKESTER.CAR", FILE_TYPE_LZ, 0x8188, 0xE670, 0x0) \
    X(LAKESTER_CWH, "LAKESTER.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(MONGOOSE_CAR, "MONGOOSE.CAR", FILE_TYPE_LZ, 0x935C, 0xFD50, 0x0) \
    X(MONGOOSE_CWH, "MONGOOSE.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(MYSTERY_OBJ, "MYSTERY.OBJ", FILE_TYPE_LZ, 0x8D5, 0xB24, 0x0) \
    X(N64CPRES_BG, "N64CPRES.BG", FILE_TYPE_LZ_CHUNKED, 0x283E0, 0x4B200, 0x1D98) \
    X(N64CRED_BG, "N64CRED.BG", FILE_TYPE_LZ_CHUNKED, 0x24FE0, 0x4B200, 0x1EA8) \
    X(N64CRED2_BG, "N64CRED2.BG", FILE_TYPE_LZ_CHUNKED, 0x26030, 0x4B200, 0x1D38) \
    X(N64CTRL_BG, "N64CTRL.BG", FILE_TYPE_LZ_CHUNKED, 0x281A8, 0x4B200, 0x1C98) \
    X(N64EA_BG, "N64EA.BG", FILE_TYPE_LZ_CHUNKED, 0x13880, 0x4B200, 0xCB8) \
    X(N64GAR_BG, "N64GAR.BG", FILE_TYPE_LZ_CHUNKED, 0x22280, 0x4B200, 0x16A8) \
    X(N64GAR1_BG, "N64GAR1.BG", FILE_TYPE_LZ_CHUNKED, 0x1A940, 0x4B200, 0xCB0) \
    X(N64HELP0_BG, "N64HELP0.BG", FILE_TYPE_LZ_CHUNKED, 0x249F0, 0x4B200, 0xD08) \
    X(N64HELP1_BG, "N64HELP1.BG", FILE_TYPE_LZ_CHUNKED, 0x22158, 0x4B200, 0x1EB0) \
    X(N64HELP2_BG, "N64HELP2.BG", FILE_TYPE_LZ_CHUNKED, 0x29848, 0x4B200, 0x16B0) \
    X(N64HELP3_BG, "N64HELP3.BG", FILE_TYPE_LZ_CHUNKED, 0x21708, 0x4B200, 0x1828) \
    X(N64HELP4_BG, "N64HELP4.BG", FILE_TYPE_LZ_CHUNKED, 0x2D630, 0x4B200, 0xC50) \
    X(N64HELP5_BG, "N64HELP5.BG", FILE_TYPE_LZ_CHUNKED, 0x29210, 0x4B200, 0x2690) \
    X(N64HELP6_BG, "N64HELP6.BG", FILE_TYPE_LZ_CHUNKED, 0x16BD0, 0x4B200, 0x418) \
    X(N64HELP7_BG, "N64HELP7.BG", FILE_TYPE_LZ_CHUNKED, 0x26A98, 0x4B200, 0x600) \
    X(N64HELP8_BG, "N64HELP8.BG", FILE_TYPE_LZ_CHUNKED, 0x29D88, 0x4B200, 0xB18) \
    X(N64HELP9_BG, "N64HELP9.BG", FILE_TYPE_LZ_CHUNKED, 0x26928, 0x4B200, 0x1050) \
    X(N64HIGH_BG, "N64HIGH.BG", FILE_TYPE_LZ_CHUNKED, 0x28830, 0x4B200, 0x1C00) \
    X(N64HWC_BG, "N64HWC.BG", FILE_TYPE_LZ_CHUNKED, 0x22080, 0x4B200, 0x1FF0) \
    X(N64LEGAL_BG, "N64LEGAL.BG", FILE_TYPE_LZ_CHUNKED, 0x70C0, 0x4B200, 0x130) \
    X(N64LOAD_BG, "N64LOAD.BG", FILE_TYPE_LZ_CHUNKED, 0x271F0, 0x4B200, 0x1A70) \
    X(N64LOSE_BG, "N64LOSE.BG", FILE_TYPE_LZ_CHUNKED, 0x2A2F0, 0x4B200, 0x1DD0) \
    X(N64MAIN_BG, "N64MAIN.BG", FILE_TYPE_LZ_CHUNKED, 0x21F68, 0x4B200, 0x2170) \
    X(N64OPT_BG, "N64OPT.BG", FILE_TYPE_LZ_CHUNKED, 0x26718, 0x4B200, 0x1EA8) \
    X(N64REG_BG, "N64REG.BG", FILE_TYPE_LZ_CHUNKED, 0x281F8, 0x4B200, 0x1AA8) \
    X(N64SFS_BG, "N64SFS.BG", FILE_TYPE_LZ_CHUNKED, 0xDD10, 0x4B200, 0x348) \
    X(N64SPL_BG, "N64SPL.BG", FILE_TYPE_LZ_CHUNKED, 0x23DC8, 0x4B200, 0x23D8) \
    X(N64UNLOK_BG, "N64UNLOK.BG", FILE_TYPE_LZ_CHUNKED, 0x24C30, 0x4B200, 0x1D90) \
    X(N64WIN_BG, "N64WIN.BG", FILE_TYPE_LZ_CHUNKED, 0x2DB90, 0x4B200, 0x1C10) \
    X(POP1_OBJ, "POP1.OBJ", FILE_TYPE_LZ, 0x5A6, 0xE70, 0x0) \
    X(PPASSION_CAR, "PPASSION.CAR", FILE_TYPE_LZ, 0x7E87, 0xDB78, 0x0) \
    X(PPASSION_CWH, "PPASSION.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(PTEST1_OBJ, "PTEST1.OBJ", FILE_TYPE_LZ, 0x7B8, 0x964, 0x0) \
    X(PWRPIPES_CAR, "PWRPIPES.CAR", FILE_TYPE_LZ, 0x82C4, 0xD620, 0x0) \
    X(PWRPIPES_CWH, "PWRPIPES.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(PWRPSTN_CAR, "PWRPSTN.CAR", FILE_TYPE_LZ, 0x9C36, 0xF8D0, 0x0) \
    X(PWRPSTN_CWH, "PWRPSTN.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(RASH1_CAR, "RASH1.CAR", FILE_TYPE_LZ, 0x9087, 0xF2C8, 0x0) \
    X(RASH1_CWH, "RASH1.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(RDROCKET_CAR, "RDROCKET.CAR", FILE_TYPE_LZ, 0x9215, 0xE8A8, 0x0) \
    X(RDROCKET_CWH, "RDROCKET.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(REDBARON_CAR, "REDBARON.CAR", FILE_TYPE_LZ, 0x71CB, 0xBDA0, 0x0) \
    X(REDBARON_CWH, "REDBARON.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(RIGOMTR_CAR, "RIGOMTR.CAR", FILE_TYPE_LZ, 0xABA6, 0x110B8, 0x0) \
    X(RIGOMTR_CWH, "RIGOMTR.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(ROCKET_CAR, "ROCKET.CAR", FILE_TYPE_LZ, 0x9F14, 0xF7E8, 0x0) \
    X(ROCKET_CWH, "ROCKET.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(RODDER_CAR, "RODDER.CAR", FILE_TYPE_LZ, 0x9F15, 0x104E0, 0x0) \
    X(RODDER_CWH, "RODDER.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(ROKBUSTR_CAR, "ROKBUSTR.CAR", FILE_TYPE_LZ, 0xA1CD, 0xFC08, 0x0) \
    X(ROKBUSTR_CWH, "ROKBUSTR.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(RUBBER_DUP, "RUBBER.DUP", FILE_TYPE_RAW, 0xAD, 0xAD, 0x0) \
    X(SCCUP1_BLD, "SCCUP1.BLD", FILE_TYPE_RAW, 0x410B, 0x410B, 0x0) \
    X(SCCUP2_BLD, "SCCUP2.BLD", FILE_TYPE_RAW, 0x5026, 0x5026, 0x0) \
    X(SHDOWJET_CAR, "SHDOWJET.CAR", FILE_TYPE_LZ, 0x84C4, 0xEF70, 0x0) \
    X(SHDOWJET_CWH, "SHDOWJET.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(SIGNCURS_OBJ, "SIGNCURS.OBJ", FILE_TYPE_LZ, 0x20D, 0x360, 0x0) \
    X(SILHOUET_CAR, "SILHOUET.CAR", FILE_TYPE_LZ, 0x8B70, 0xEC30, 0x0) \
    X(SILHOUET_CWH, "SILHOUET.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(SLIDEBUT_OBJ, "SLIDEBUT.OBJ", FILE_TYPE_LZ, 0x5FF, 0x990, 0x0) \
    X(SLIDEOUT_CAR, "SLIDEOUT.CAR", FILE_TYPE_LZ, 0x8500, 0xDB38, 0x0) \
    X(SLIDEOUT_CWH, "SLIDEOUT.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(SNAKE_CAR, "SNAKE.CAR", FILE_TYPE_LZ, 0x924C, 0xF058, 0x0) \
    X(SNAKE_CWH, "SNAKE.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(SOLAIRE_CAR, "SOLAIRE.CAR", FILE_TYPE_LZ, 0x85B3, 0xE480, 0x0) \
    X(SOLAIRE_CWH, "SOLAIRE.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(SPDBLSTR_CAR, "SPDBLSTR.CAR", FILE_TYPE_LZ, 0x8079, 0xCCC0, 0x0) \
    X(SPDBLSTR_CWH, "SPDBLSTR.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(SPLTIMG_CAR, "SPLTIMG.CAR", FILE_TYPE_LZ, 0x8F4A, 0xFA60, 0x0) \
    X(SPLTIMG_CWH, "SPLTIMG.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(STEALTH_CAR, "STEALTH.CAR", FILE_TYPE_LZ, 0x771F, 0xBA70, 0x0) \
    X(STEALTH_CWH, "STEALTH.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(STEEL_DUP, "STEEL.DUP", FILE_TYPE_RAW, 0xAD, 0xAD, 0x0) \
    X(STGFRT_CAR, "STGFRT.CAR", FILE_TYPE_LZ, 0x834B, 0xC190, 0x0) \
    X(STGFRT_CWH, "STGFRT.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(STICKY_DUP, "STICKY.DUP", FILE_TYPE_RAW, 0xAD, 0xAD, 0x0) \
    X(STRIP_T_CAR, "STRIP_T.CAR", FILE_TYPE_LZ, 0xA25A, 0xFA68, 0x0) \
    X(STRIP_T_CWH, "STRIP_T.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(SUPERVAN_CAR, "SUPERVAN.CAR", FILE_TYPE_LZ, 0x77CF, 0xE7C0, 0x0) \
    X(SUPERVAN_CWH, "SUPERVAN.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(SWT16_CAR, "SWT16.CAR", FILE_TYPE_LZ, 0x9FE1, 0xF2F8, 0x0) \
    X(SWT16_CWH, "SWT16.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(TCUP_BLD, "TCUP.BLD", FILE_TYPE_RAW, 0x2202, 0x2202, 0x0) \
    X(THUNDER_CAR, "THUNDER.CAR", FILE_TYPE_LZ, 0x8D7E, 0xF228, 0x0) \
    X(THUNDER_CWH, "THUNDER.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(TOWJAM_CAR, "TOWJAM.CAR", FILE_TYPE_LZ, 0x74CD, 0xDA60, 0x0) \
    X(TOWJAM_CWH, "TOWJAM.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(TUNING_PRM, "TUNING.PRM", FILE_TYPE_RAW, 0x100, 0x100, 0x0) \
    X(TURBO_DUP, "TURBO.DUP", FILE_TYPE_RAW, 0xAD, 0xAD, 0x0) \
    X(TWINMIL2_CAR, "TWINMIL2.CAR", FILE_TYPE_LZ, 0x89F1, 0xF780, 0x0) \
    X(TWINMIL2_CWH, "TWINMIL2.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(TWINMILL_CAR, "TWINMILL.CAR", FILE_TYPE_LZ, 0xA0A8, 0xF3E0, 0x0) \
    X(TWINMILL_CWH, "TWINMILL.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(UNCAR1_DUP, "UNCAR1.DUP", FILE_TYPE_RAW, 0xAD, 0xAD, 0x0) \
    X(UNCAR2_DUP, "UNCAR2.DUP", FILE_TYPE_RAW, 0xAD, 0xAD, 0x0) \
    X(WAY2FAST_CAR, "WAY2FAST.CAR", FILE_TYPE_LZ, 0x8E06, 0xFFD0, 0x0) \
    X(WAY2FAST_CWH, "WAY2FAST.CWH", FILE_TYPE_RAW, 0x158, 0x158, 0x0) \
    X(YELLOW_OVL, "YELLOW.OVL", FILE_TYPE_LZ, 0x44AD, 0xCE48, 0x0) \

#define ROM_FILE_EXTERN(sym, name, type, stored, size, first) extern u8 rom_files_##sym##_ROM_START[], rom_files_##sym##_ROM_END[];
ROM_FILES(ROM_FILE_EXTERN)

#define ROM_FILE_ENTRY(sym, name, type, stored, size, first) \
    { name, type, stored, size, first, (u32)rom_files_##sym##_ROM_START, (u32)rom_files_##sym##_ROM_END },
FileEntry gFileTable[] = { ROM_FILES(ROM_FILE_ENTRY) };
FileSystem gFileSystem = { 0 };
AsyncRead gAsyncReads[2] = { 0 };
u8 D_800F1C98[4] = { 0 };
s32 D_800F1C9C[5] = { 0 };

s32 File_LoadLZ(s32 index, void *dst);
s32 File_LoadLZChunked(s32 index, u8 *dst);
s32 File_LoadLZChunkedAsync();
void *Memory_Alloc(u32 size);
void Memory_Free(void *ptr);
void nuPiReadRom(u32 romAddr, void *dst, u32 size);
void nuContPakOpen(PakHandle *handle, s32 port);
void nuContPakRepairId(PakHandle *handle);
void nuContRmbModeSet(s32 port, s32 arg1);
u8 Rumble_Probe(u8 port);
void nuContPakFileOpenJis(PakHandle *handle, const char *name, const char *ext, s32 create, s32 size);
void nuContPakFileReadWrite(PakHandle *handle, s32 offset, s32 size, void *buffer, s32 write);
s32 Pak_Open(s32 port);
s32 File_LoadLZAsync(s32 index, void *dst, s32 slot);
s32 File_FinishLZAsync(s32 slot);
void Rom_ReadAsync(u32 romAddr, void *dst, u32 size, AsyncRead *read);
u8 Rom_PollAsync(AsyncRead *read);
s32 LZ_Decompress(u8 *src, u8 *dst);
s32 strcasecmp(const char *a, const char *b);

s32 FileTable_Init(void) {
    memset(&gFileSystem, 0, sizeof(FileSystem));
    gFileSystem.table = gFileTable;
    gFileSystem.count = 201;
    return 1;
}

s32 File_Load(char *name, void *dst) {
    s32 high = gFileSystem.count;
    s32 low = 0;
    s32 mid = 0;
    s32 cmp = -1;
    u32 size;

    while (low <= high) {
        mid = (low + high) / 2;
        cmp = strcasecmp(name, gFileSystem.table[mid].name);
        if (cmp == 0) {
            break;
        }
        if (cmp > 0) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    /* TODO (Clean version): [evaluated 2026-11-18: an inline File_FindEntry helper
    changes codegen in File_Load; the search stays duplicated for matching. Note that
    the original starts with high = count, one past the last entry.]
    The binary search logic is duplicated across File_Load, File_LoadAsync, and File_GetSize.
    A helper function like `static s32 File_FindEntry(const char *name)` should be used:
    
    static FileEntry* File_FindEntry(const char *name) {
        s32 low = 0, high = gFileSystem.count - 1;
        while (low <= high) {
            s32 mid = (low + high) / 2;
            s32 cmp = strcasecmp(name, gFileSystem.table[mid].name);
            if (cmp == 0) return &gFileSystem.table[mid];
            if (cmp > 0) low = mid + 1;
            else high = mid - 1;
        }
        return NULL;
    }
    */
    if (cmp != 0) {
        return 0;
    }

    switch (gFileSystem.table[mid].type) {
        case FILE_TYPE_LZ_CHUNKED:
            File_LoadLZChunked(mid, dst);
            break;
        case FILE_TYPE_LZ:
            File_LoadLZ(mid, dst);
            break;
        case FILE_TYPE_RAW:
        default:
            size = gFileSystem.table[mid].size;
            if (size & 1) {
                nuPiReadRom(gFileSystem.table[mid].romStart, dst, size + 1);
            } else {
                nuPiReadRom(gFileSystem.table[mid].romStart, dst, size);
            }
            /* TODO (Clean version): [evaluated 2026-11-18: both ALIGN_2(size) and a
            ternary argument merge the two calls and change codegen (37 words differ);
            kept for matching]
            CHECK_1
            The odd-size alignment check can be cleanly encapsulated in an alignment macro:
            #define ALIGN_2(val) (((val) + 1) & ~1)
            nuPiReadRom(romStart, dst, ALIGN_2(size));
            */
            break;
    }
    return gFileSystem.table[mid].size;
}

s32 File_LoadAsync(char *name, void *dst) {
    s32 high;
    s32 low;
    s32 mid;
    s32 cmp;
    s32 slot;
    u32 size;

    low = 0;
    high = gFileSystem.count;
    mid = 0;
    cmp = -1;
    slot = 0;

    if (gAsyncReads[0].active) {
        if (gAsyncReads[1].active) {
            return -1;
        }
        slot = 1;
    }
    while (low <= high) {
        mid = (low + high) / 2;
        cmp = strcasecmp(name, gFileSystem.table[mid].name);
        if (cmp == 0) {
            break;
        }
        if (cmp > 0) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    if (cmp != 0) {
        return 0;
    }

    gAsyncReads[slot].type = gFileSystem.table[mid].type;
    gAsyncReads[slot].active = 1;
    switch (gFileSystem.table[mid].type) {
        case FILE_TYPE_LZ_CHUNKED:
            File_LoadLZChunkedAsync(mid, dst, slot);
            break;
        case FILE_TYPE_LZ:
            File_LoadLZAsync(mid, dst, slot);
            break;
        case FILE_TYPE_RAW:
            size = gFileSystem.table[mid].size;
            if (size & 1) {
                Rom_ReadAsync(gFileSystem.table[mid].romStart, dst, size + 1, &gAsyncReads[slot]);
            } else {
                Rom_ReadAsync(gFileSystem.table[mid].romStart, dst, size, &gAsyncReads[slot]);
            }
            /* TODO (Clean version): [evaluated 2026-11-18: same result as CHECK_1]
            CHECK_2
            The odd-size alignment check can be cleanly encapsulated in an alignment macro,
            similar to CHECK_1
            */
            break;
    }
    return slot;
}

/* TODO(match-debt): the register pins and the duplicated File_FinishLZAsync branch reproduce the
 * original's dead `sltiu` and the slot*0x48 recomputed for the final store; no natural form found
 * (plain `if (type == 1)` differs by 22 words). */
s32 File_PollAsync(s32 slot) {
    register s32 offset asm("$16");
    register s32 temp asm("$2");
    s32 ret = 0;
    u8 lz;

    if (slot >= 2) {
        return 1;
    }
    temp = (slot << 3) + slot;
    offset = temp << 3;
    if (!*(u8 *)((u8 *)gAsyncReads + offset + 0x44)) {
        return 1;
    }
    if (Rom_PollAsync((AsyncRead *)((u8 *)gAsyncReads + offset))) {
        s32 isLz = *(u8 *)((u8 *)gAsyncReads + offset + 0x45) == 1;
        lz = isLz;
        if (lz) {
            if (isLz) {
                File_FinishLZAsync(slot);
            } else {
                File_FinishLZAsync(slot);
            }
        }
        ret = 1;
        gAsyncReads[slot].active = 0;
    }

    return ret;
}

s32 File_GetSize(char *name) {
    s32 high = gFileSystem.count;
    s32 low = 0;
    s32 mid = 0;
    s32 cmp = -1;

    while (low <= high) {
        mid = (low + high) / 2;
        cmp = strcasecmp(name, gFileSystem.table[mid].name);
        if (cmp == 0) {
            break;
        }
        if (cmp > 0) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    if (cmp != 0) {
        return 0;
    }
    return gFileSystem.table[mid].size;
}

const char sPakStatusFormat[] = "%d\n";
const char sPakGameName[16] = "Hot Wheels";
const char sPakExtName[8] = "";

s32 Pak_Open(s32 port) {
    PakHandle *handle;

    D_800F1C98[port] = 1;
    gFileSystem.initialized[port] = 0;
    if (gFileSystem.handles[port] != NULL) {
        Memory_Free(gFileSystem.handles[port]);
        gFileSystem.handles[port] = NULL;
    }
    handle = Memory_Alloc(sizeof(PakHandle));
    memset(handle, 0, sizeof(PakHandle));
    nuContPakOpen(handle, port);
    if (port == 0) {
        osSyncPrintf(sPakStatusFormat, handle->status);
    }
    if (handle->status != 0) {
        gFileSystem.handles[port] = handle;
        switch (handle->status) {
            case PFS_ERR_NOPACK:
                Memory_Free(handle);
                gFileSystem.handles[port] = NULL;
                D_800F1C9C[port] = PAK_STATE_NONE;
                return PAK_STATE_NONE;
            case PFS_ERR_DEVICE: /* not a Controller Pak: probe for a Rumble Pak */
                Memory_Free(handle);
                gFileSystem.handles[port] = NULL;
                if (Rumble_Probe(port)) {
                    D_800F1C9C[port] = PAK_STATE_NONE;
                } else {
                    D_800F1C9C[port] = PAK_STATE_RUMBLE;
                }
                return D_800F1C9C[port];
            case PFS_ERR_NEW_PACK:
                D_800F1C9C[port] = PAK_STATE_CHANGED;
                return PAK_STATE_CHANGED;
            case PFS_ERR_ID_FATAL:
                gRumbleState[port].unk00 = 1;
                D_800F1C9C[port] = PAK_STATE_DAMAGED;
                return PAK_STATE_DAMAGED;
            case PFS_ERR_INCONSISTENT:
            default:
                D_800F1C9C[port] = PAK_STATE_NONE;
                return PAK_STATE_NONE;
        }
    }
    if (gRumbleState[port].unk00 == 2) {
        nuContRmbModeSet(port, 0);
    }
    nuContPakFileOpenJis(handle, sPakGameName, sPakExtName, 0, 0);
    if (handle->status != 0) {
        gFileSystem.handles[port] = handle;
        switch (handle->status) {
            case PFS_ERR_NOPACK:
                Memory_Free(handle);
                gFileSystem.handles[port] = NULL;
                gRumbleState[port].unk00 = 0;
                D_800F1C9C[port] = PAK_STATE_NONE;
                return PAK_STATE_NONE;
            case PFS_ERR_NEW_PACK:
                D_800F1C9C[port] = PAK_STATE_CHANGED;
                return PAK_STATE_CHANGED;
            case PFS_ERR_INVALID:
                D_800F1C9C[port] = PAK_STATE_NO_FILE;
                return PAK_STATE_NO_FILE;
            case PFS_ERR_CONTRFAIL:
                D_800F1C9C[port] = PAK_STATE_NONE;
                return PAK_STATE_NONE;
        }
    }
    gFileSystem.initialized[port] = 1;
    gFileSystem.handles[port] = handle;
    D_800F1C9C[port] = PAK_STATE_OK;
    return PAK_STATE_OK;
}

s32 Pak_GetState(s32 port) {
    PakHandle *handle;

    if (D_800F1C98[port]) {
        return D_800F1C9C[port];
    }
    handle = gFileSystem.handles[port];
    if (handle == NULL) {
        return PAK_STATE_NONE;
    }
    if (!gFileSystem.initialized[port]) {
        if (handle->status == PFS_DATA_FULL || handle->status == PFS_DIR_FULL) {
            return PAK_STATE_FULL;
        }
        return PAK_STATE_NONE;
    }
    switch (handle->status) {
        case 0:
            return PAK_STATE_OK;
        case PFS_ERR_NEW_PACK:
            return PAK_STATE_CHANGED;
        case PFS_DATA_FULL:
        case PFS_DIR_FULL:
            return PAK_STATE_FULL;
        case PFS_ERR_EXIST:
        case PFS_ERR_ID_FATAL:
            return PAK_STATE_DAMAGED;
        case PFS_ERR_NEW_GBCART:
        default:
            return PAK_STATE_NONE;
    }
}

u8 Save_IsChecksumValid(SaveBlock *block) {
    s32 sum = 0;
    u8 *p = block->data;
    u16 i = 0;
    u32 size = SAVE_DATA_SIZE;

    for (; i < size; i++) {
        sum += *p++;
    }
    return *(s32 *)&block->data[SAVE_DATA_SIZE] == sum;
}

s32 Save_Read(s32 port, SaveBlock *dst) {
    SaveBlock *blocks[2];
    u8 errors[2];
    PakHandle *handle;

    blocks[0] = Memory_Alloc(sizeof(SaveBlock));
    blocks[1] = Memory_Alloc(sizeof(SaveBlock));
    D_800F1C98[port] = 0;
    handle = gFileSystem.handles[port];
    if (handle != NULL && gFileSystem.initialized[port]) {
        nuContPakFileReadWrite(handle, 0, sizeof(SaveBlock), blocks[0], 0);
        errors[0] = handle->status != 0;
        nuContPakFileReadWrite(handle, sizeof(SaveBlock), sizeof(SaveBlock), blocks[1], 0);
        errors[1] = handle->status != 0;
        if (Save_IsChecksumValid(blocks[0]) && !errors[0]) {
            goto first_valid;
        }
        if (Save_IsChecksumValid(blocks[1]) && !errors[1]) {
            goto second_only;
        }
        /* TODO (Clean version): [evaluated 2026-11-18: without gotos, gcc places the
        success paths before the shared failure exit (152-209 words differ); kept for matching]
        The control flow can be refactored into a clear conditional block without gotos:
        
        bool valid0 = !errors[0] && Save_IsChecksumValid(blocks[0]);
        bool valid1 = !errors[1] && Save_IsChecksumValid(blocks[1]);
        
        if (valid0) {
            *dst = *blocks[0];
            if (!valid1) {
                nuContPakFileReadWrite(handle, sizeof(SaveBlock), sizeof(SaveBlock), blocks[0], 1);
            }
        } else if (valid1) {
            *dst = *blocks[1];
            nuContPakFileReadWrite(handle, 0, sizeof(SaveBlock), blocks[1], 1);
        } else {
            // Handle total read/checksum failure
            Memory_Free(blocks[0]);
            Memory_Free(blocks[1]);
            return 0;
        }
        */
    }
    Memory_Free(blocks[0]);
    Memory_Free(blocks[1]);
    return 0;

second_only:
    nuContPakFileReadWrite(handle, 0, sizeof(SaveBlock), blocks[1], 1);
    *dst = *blocks[1];
    goto done;

first_valid:
    if (!Save_IsChecksumValid(blocks[1]) || errors[1]) {
        nuContPakFileReadWrite(handle, sizeof(SaveBlock), sizeof(SaveBlock), blocks[0], 1);
        *dst = *blocks[0];
    } else {
        *dst = *blocks[0];
    }

done:
    Memory_Free(blocks[0]);
    Memory_Free(blocks[1]);
    return 1;
}

s32 Save_Write(s32 port, SaveBlock *src) {
    PakHandle *handle;

    D_800F1C98[port] = 0;
    handle = gFileSystem.handles[port];
    if (handle == NULL) {
        return 0;
    }
    if (!gFileSystem.initialized[port]) {
        nuContPakFileOpenJis(handle, sPakGameName, sPakExtName, 1, 0x1B40);
        if (handle->status != 0) {
            return 0;
        }
        gFileSystem.initialized[port] = 1;
    }
    /* Write the primary block and then the backup copy, so a failed write never
       leaves the pak without one valid block (Save_Read restores the bad one). */
    nuContPakFileReadWrite(handle, 0, sizeof(SaveBlock), src, 1);
    nuContPakFileReadWrite(handle, sizeof(SaveBlock), sizeof(SaveBlock), src, 1);
    return handle->status == 0;
}

s32 Pak_Repair(s32 port) {
    PakHandle *handle;

    D_800F1C98[port] = 0;
    handle = gFileSystem.handles[port];
    if (handle == NULL) {
        return 0;
    }
    nuContPakRepairId(handle);
    if (handle->status == 0) {
        return Pak_Open(port) != 10;
    }
    return 0;
}

s32 File_LoadLZ(s32 index, void *dst) {
    void *buffer;
    u32 size;

    buffer = Memory_Alloc(gFileSystem.table[index].storedSize);
    if (buffer == NULL) {
        return 0;
    }
    size = gFileSystem.table[index].storedSize;
    if (size & 1) {
        nuPiReadRom(gFileSystem.table[index].romStart, buffer, size + 1);
    } else {
        nuPiReadRom(gFileSystem.table[index].romStart, buffer, size);
    }
    LZ_Decompress(buffer, dst);
    Memory_Free(buffer);
    return 1;
}

s32 File_LoadLZChunked(s32 index, u8 *dst) {
    u8 mesg[0x38];
    u8 *buffer = D_80102220;
    /* TODO (Clean version): [evaluated 2026-11-18: `mesg` cannot become a local
       AsyncRead, which is 0x48 bytes and would change the stack frame; only its
       first 0x38 bytes are used here. The header size is now LZ_CHUNK_HEADER_SIZE.] */
    u8 *out = dst;
    u32 offset = 0;
    u32 chunkSize = gFileSystem.table[index].firstChunkSize;

    do {
        Rom_ReadAsync(gFileSystem.table[index].romStart + offset, buffer, chunkSize, (AsyncRead *)mesg);
        while (!Rom_PollAsync((AsyncRead *)mesg)) {
        }
        offset += chunkSize;
        chunkSize = *(u32 *)buffer;
        buffer += LZ_CHUNK_HEADER_SIZE;
        out += LZ_Decompress(buffer, out);
    } while (chunkSize != 0);
    return 1;
}

s32 File_LoadLZAsync(s32 index, void *dst, s32 slot) {
    void *buffer;
    u32 size;

    buffer = Memory_Alloc(gFileSystem.table[index].storedSize);
    if (buffer == NULL) {
        return 0;
    }
    size = gFileSystem.table[index].storedSize;
    if (size & 1) {
        Rom_ReadAsync(gFileSystem.table[index].romStart, buffer, size + 1, &gAsyncReads[slot]);
    } else {
        Rom_ReadAsync(gFileSystem.table[index].romStart, buffer, size, &gAsyncReads[slot]);
    }
    gAsyncReads[slot].buffer = buffer;
    gAsyncReads[slot].dst = dst;
    return 1;
}

s32 File_FinishLZAsync(s32 slot) {
    LZ_Decompress(gAsyncReads[slot].buffer, gAsyncReads[slot].dst);
    Memory_Free(gAsyncReads[slot].buffer);
    return 1;
}

s32 File_LoadLZChunkedAsync() {
    return 0;
}

s32 func_8006F0EC(void) {
    return 0;
}

s32 func_8006F0F4(void) {
    return 0;
}

void Rom_ReadAsync(u32 romAddr, void *dst, u32 size, AsyncRead *read) {
    osInvalDCache(dst, size);
    osCreateMesgQueue(read->queue, &read->msg, 1);
    osPiStartDma(read, 0, 0, romAddr, dst, size, read->queue);
}

void Rom_WaitAsync(AsyncRead *read) {
    osRecvMesg(read->queue, NULL, 1);
}

u8 Rom_PollAsync(AsyncRead *read) {
    return osRecvMesg(read->queue, NULL, 0) == 0;
}
