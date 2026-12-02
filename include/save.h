#ifndef SAVE_H
#define SAVE_H

/* One high-score entry: player name and score (or time in ms). */
typedef struct {
    /* 0x00 */ char name[12];
    /* 0x0C */ u32 value;
} SaveRecord; /* size = 0x10 */

/* Five entries, best first. */
typedef struct {
    /* 0x00 */ SaveRecord e[5];
} SaveRecTable; /* size = 0x50 */

/* Game save (0x88C bytes, gActiveSave): record tables, then the options and the ids of the
   two active player profiles. */
typedef struct {
    /* 0x000 */ u8 pad0[4];
    /* 0x004 */ SaveRecTable raceRecords[12]; /* per track: race score (Records_InsertHighA) */
    /* 0x3C4 */ SaveRecTable lapRecords[12];  /* per track: best lap time (Records_InsertTime) */
    /* 0x784 */ SaveRecTable cupRecords[3];   /* per cup (Records_InsertHighB) */
    /* 0x874 */ u8 flag874;                   /* cleared by Save_InitDefault; no other use found */
    /* 0x875 */ u8 pad875[3];
    /* 0x878 */ s32 gameMode;   /* 0-4, selected with GameMode_Prev/Next */
    /* 0x87C */ u8 sfxVolume;
    /* 0x87D */ u8 musicVolume;
    /* 0x87E */ u8 option0;     /* first Options entry (0-255), copied to gRaceSetup.f9C */
    /* 0x87F */ u8 pad87F;
    /* 0x880 */ u8 voiceVolume;
    /* 0x881 */ u8 pad881[3];
    /* 0x884 */ s32 playerIds[2]; /* Profile.id of player 1 and 2 (SaveSlot_FindPlayer) */
} GameSave; /* size = 0x88C */

/* Controller Pak save file (Save_ReadAll, Save_Commit, Save_CreateOnPak): the GameSave, the
   profile count, up to four profiles and a byte-sum checksum of everything before it. */
#define SAVE_FILE_SIZE 0xDA0
#define SAVE_FILE_COUNT 0x88C    /* u8: number of profiles */
#define SAVE_FILE_PROFILES 0x890 /* Profile[4] */
#define SAVE_FILE_CHECKSUM 0xD90 /* u32 */

#endif
