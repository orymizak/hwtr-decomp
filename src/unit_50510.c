#include "common.h"
#include "ultra64.h"
#include "pak.h"
#include "save.h"
#include "profile.h"
/* TODO(match-debt): profiles are copied as plain words; a Profile struct copy (u8/char members) is scheduled differently by GCC 2.7.2. */
typedef struct { s32 w[sizeof(Profile) / 4]; } ProfileWords;
#include "include_asm.h"
s32 strcmp(const char *, const char *);
typedef struct { u8 d[0x2C]; } E2C5_;
typedef struct { u8 n; u8 pad[3]; E2C5_ *arr; } T2C5_;
extern s8 gUnlockBitMap[];
extern u8 gPakUsable[];
void MenuFont_LoadAll(void);
void Menu_LayoutAll(void);
void Menu_ResetAllPos(void);
extern s32 gMenuAnimTime[];
extern u8 gNameListCount;
extern void *gNameList[];
extern u8 sNameListEmpty;
void NameList_Clear(void);
typedef struct { u8 a; u8 pad; u16 x; u16 y; u16 x2; u16 y2; } E0A2_;
typedef struct { u8 pad[2]; u8 n; u8 pad2; E0A2_ *arr; u8 pad3[0xB]; u8 mode; } T0A2_;
typedef struct { s16 x; s16 y; } P16b_;
typedef struct { u8 a; u8 pad; u16 x; u16 y; u16 x2; u16 y2; } E0A5_;
typedef struct { s32 pad0; s16 a; s16 b; s16 c; u8 kind; u8 padB; u16 d; u16 padE; } Src10_;
typedef struct { f32 p[3]; f32 q[3]; f32 v[3]; f32 w[3]; u16 e; u16 f; } Dst34_;
extern u8 *gMenuObjs[];
typedef struct { u8 a; u8 pad; s16 x; s16 y; s16 x2; s16 y2; } E0A7_;
u8 Pos_IsNear(P16b_, P16b_);
f32 MenuPos_ToWorldY(s32 ms);
void *Memory_Alloc(s32);
void Memory_Free(void *);
extern u8 gPakSaveLoaded[];
extern u8 gPakHasSave[];
extern s32 gSaveIds[];
extern s32 (*sysPakOpen[])(s32);
extern s32 (*sysTimeGetMillis)(void);
void MenuText_Animate(u8 *, f32);
void MenuSprite_Animate(u8 *, f32);
void MenuButton_Animate(u8 *, f32);
void MenuModel_Animate(void *, f32);
s32 MenuModels_StartEnter(s32 arg0);
void MenuText_Layout(u8 *t);
s32 MenuFont_Kerning(s32, u8, u8);
s32 MenuFont_CharWidth(s32, u8);
void MenuText_ResetPos(u8 *t);
extern u32 gPakStatus[];
extern u32 (*sysPakGetState)(u32);
s8 NameList_Add(char *s);
extern Profile gSaveSlots[][4];
extern void (*sysWorldLoad)(u8, s32);
void Menu_LoadModel(s32 x);
extern s32 gSaveSlotCount[];
extern GameSave gSaves[4];

extern s32 (*sysRandRange)(s32);
s32 Password_Encode();
extern s32 (*sysWorldFree)(s32);
void Menu_PrepareEnter();
void Menu_PrepareLeave();
s32 MenuModels_StartLeave(s32);
s32 MenuFont_FreeAll();

s32 Save_Probe(void) {
    u32 i;
    u32 j;
    s32 s;
    s32 ok;

    for (i = 0; i < 4; i++) {
        memset(&gSaves[i], 0, sizeof(GameSave));
        gPakSaveLoaded[i] = 0;
    }
    memset(gPakHasSave, 0, 4);
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            memset(&gSaveSlots[i][j], 0, sizeof(Profile));
        }
    }
    for (i = 0; i < 4; i++) {
        gSaveIds[i] = 0;
        gSaveSlotCount[i] = 0;
    }
    for (i = 0; i < 4; i++) {
        sysPakOpen[0](i);
        s = sysPakOpen[1](i);
        gPakStatus[i] = s;
        if (s != 4) {
            gPakHasSave[i] = 1;
        } else {
            gPakHasSave[i] = 0;
        }
        if (gPakStatus[i] != 1) {
            gPakUsable[i] = 1;
        } else {
            gPakUsable[i] = 0;
        }
    }
    if (gPakUsable[0] || gPakUsable[1] || gPakUsable[2] || gPakUsable[3]) {
        ok = 0;
        if (!(gPakUsable[0] && gPakStatus[0]) && !(gPakUsable[1] && gPakStatus[1]) &&
            !(gPakUsable[2] && gPakStatus[2]) && !(gPakUsable[3] && gPakStatus[3])) {
            ok = 1;
        }
        return ok;
    }
    return 0;
}

s32 Save_IsSupported(void) {
    return 1;
}

s32 Pak_GetStatus(u32 i) {
    u32 s;

    if (i >= 4) {
        return PAK_STATUS_DAMAGED;
    }
    if (gPakStatus[i] & 0x40) {
        return PAK_STATUS_UNK8;
    }
    s = sysPakGetState(i);
    if (s == PAK_STATE_OK) {
        return PAK_STATUS_OK;
    } else if (s & PAK_STATE_CHANGED) {
        return PAK_STATUS_CHANGED;
    } else if (s == PAK_STATE_NO_FILE) {
        return PAK_STATUS_NO_FILE;
    } else if (s & PAK_STATE_NONE) {
        return PAK_STATUS_NONE;
    } else if (s & PAK_STATE_DAMAGED) {
        return PAK_STATUS_DAMAGED;
    } else if (s & PAK_STATE_FULL) {
        return PAK_STATUS_FULL;
    } else if (s & PAK_STATE_UNK10) {
        return PAK_STATUS_UNK6;
    } else if (s & PAK_STATE_UNK40) {
        return PAK_STATUS_UNK8;
    } else if (s & PAK_STATE_RUMBLE) {
        return PAK_STATUS_RUMBLE;
    }
    return PAK_STATUS_DAMAGED;
}


void Save_NewId(void);

s32 Save_CreateOnPak(u32 i) {
    u8 *buf;
    u32 sum;
    u16 j;
    u8 ok;
    u8 *p;
    u32 n;

    if (i >= 4) {
        return 0;
    }
    buf = Memory_Alloc(SAVE_FILE_SIZE);
    memset(buf, 0, SAVE_FILE_SIZE);
    *(s32 *)buf = ((s32 (*)(void))Save_NewId)();
    sum = 0;
    p = buf;
    for (j = 0, n = SAVE_FILE_CHECKSUM; j < n; j++) {
        sum += *p++;
    }
    *(u32 *)(buf + SAVE_FILE_CHECKSUM) = sum;
    ok = ((u8 (*)(u32, u8 *))sysPakOpen[3])(i, buf);
    Memory_Free(buf);
    if (ok) {
        gPakStatus[i] &= ~4;
    }
    return ok;
}

extern void *sysSaveRead[];

u8 Save_ReadAll(void) {
    u32 i;
    u32 j;
    u16 k;
    u32 n;
    u32 sum;
    u8 *buf;
    u8 *c;
    u8 r;

    for (j = 0; j < 4; j++) {
        gPakSaveLoaded[j] = 0;
    }
    for (j = 0; j < 4; j++) {
        gSaveIds[j] = 0;
    }
    buf = Memory_Alloc(SAVE_FILE_SIZE);
    for (i = 0; i < 4; i++) {
        if (gPakUsable[i] == 0) {
            continue;
        }
        if (((s32 (*)(u32, u8 *))sysSaveRead[0])(i, buf) != 0) {
            sum = 0;
            c = buf;
            for (k = 0, n = SAVE_FILE_CHECKSUM; k < n; k++) {
                sum += *c++;
            }
            if (*(u32 *)(buf + SAVE_FILE_CHECKSUM) != sum) {
                gPakStatus[i] = 0x40;
            } else {
                if (gPakSaveLoaded[i] == 0) {
                    gSaves[i] = *(GameSave *)buf;
                }
                gSaveIds[i] = *(s32 *)buf;
                gSaveSlotCount[i] = buf[SAVE_FILE_COUNT];
                for (j = 0; j < buf[SAVE_FILE_COUNT]; j++) {
                    *(ProfileWords *)&gSaveSlots[i][j] = *(ProfileWords *)(buf + SAVE_FILE_PROFILES + j * sizeof(Profile));
                    gSaveSlots[i][j].saveId = gSaveIds[i];
                }
                gPakSaveLoaded[i] = 1;
            }
        } else {
            gPakStatus[i] = ((u32 (*)(u32))sysSaveRead[-1])(i);
        }
    }
    Memory_Free(buf);
    r = 0;
    if (gPakUsable[0] == 0 || gPakSaveLoaded[0] != 0 || gPakUsable[1] == 0 || gPakSaveLoaded[1] != 0 ||
        gPakUsable[2] == 0 || gPakSaveLoaded[2] != 0 || gPakUsable[3] == 0 || gPakSaveLoaded[3] != 0) {
        r = 1;
    }
    return r;
}

void Save_NewId(void);
s32 Save_Commit(void) {
    u8 *buf;
    u32 i;
    u32 j;
    u16 k;
    s32 sum;
    s32 done;
    s32 *id;
    u8 *c;
    u16 n;

    done = 0;
    buf = Memory_Alloc(SAVE_FILE_SIZE);
    for (i = 0; i < 4; i++) {
        if (gPakUsable[i] != 0 && (gPakHasSave[i] != 0 || (done ^ 1))) {
            *(GameSave *)buf = gSaves[i];
            id = &gSaveIds[i];
            if (*id == 0) {
                *id = ((s32 (*)(void))Save_NewId)();
            }
            *(s32 *)buf = *id;
            buf[SAVE_FILE_COUNT] = gSaveSlotCount[i];
            for (j = 0; j < (u32)gSaveSlotCount[i]; j++) {
                *(ProfileWords *)(buf + SAVE_FILE_PROFILES + j * sizeof(Profile)) = *(ProfileWords *)&gSaveSlots[i][j];
            }
            sum = 0;
            c = buf;
            n = SAVE_FILE_CHECKSUM;
            for (k = 0; k < n; k++) {
                sum += *c++;
            }
            *(s32 *)(buf + SAVE_FILE_CHECKSUM) = sum;
            if (((s32 (*)(s32, u8 *))sysPakOpen[3])(i, buf) == 0) {
                gPakStatus[i] = ((u32 (*)(u32))sysPakOpen[1])(i);
                Memory_Free(buf);
                return 0;
            }
            if (gPakHasSave[i] == 0) {
                done = 1;
            }
        }
    }
    Memory_Free(buf);
    return 1;
}

GameSave *Save_GetActiveProfile(void) {
    u8 i;

    for (i = 0; i < 4; i++) {
        if (gPakUsable[i] != 0) {
            return &gSaves[i];
        }
    }
    return &gSaves[0];
}


GameSave *Save_GetProfile(s32 arg0) {
    return &gSaves[arg0];
}

Profile *SaveSlot_Get(u32 i, u32 j) {
    if (i >= 4 || j >= (u32)gSaveSlotCount[i]) {
        return NULL;
    }
    return &gSaveSlots[i][j];
}


Profile *SaveSlot_FindPlayer(u32 i) {
    u32 k;
    u32 m;

    if (i >= 2) {
        return NULL;
    }
    for (k = 0; k < 4; k++) {
        for (m = 0; m < 4; m++) {
            if (gPakSaveLoaded[k] && m < (u32)gSaveSlotCount[k] && gSaveSlots[k][m].id == gSaves[k].playerIds[i]) {
                return &gSaveSlots[k][m];
            }
        }
    }
    return NULL;
}

s32 SaveSlot_GetCount(u32 i) {
    s32 r;

    if (i < 4) {
        r = gSaveSlotCount[i];
    } else {
        r = 0;
    }
    return r;
}

s32 SaveSlot_Add(u32 i, Profile *src) {
    s32 *pCount;
    s32 row;
    s32 id;

    if (i < 4) {
        if ((u32)gSaveSlotCount[i] < 4) {
            goto ok;
        }
    }
    return 0;
ok:
    *(ProfileWords *)&gSaveSlots[i][gSaveSlotCount[i]] = *(ProfileWords *)src;
    /* TODO(match-debt): row is a byte offset computed before Save_NewId; gSaveSlots[i][n].id moves it after the call. */
    row = i * sizeof(gSaveSlots[0]);
    id = ((s32 (*)(void))Save_NewId)();
    pCount = &gSaveSlotCount[i];
    ((Profile *)((u8 *)gSaveSlots + row))[*pCount].id = id;
    (*pCount)++;
    return 1;
}

s32 SaveSlot_Delete(u32 i, u32 j) {
    u32 k;

    if (i >= 4 || j >= (u32)gSaveSlotCount[i]) {
        return 0;
    }
    for (k = j; k < 3; k++) {
        *(ProfileWords *)&gSaveSlots[i][k] = *(ProfileWords *)&gSaveSlots[i][k + 1];
    }
    gSaveSlotCount[i]--;
    return 1;
}

void Stats_PickupCollectedNop(void) {

}

void Stats_UnusedNop(void) {

}

void Save_NewId(void) {
    do {

    } while (sysRandRange(0x17D78400) == 0);
}

inline void Unlocks_GetMask(Profile *b, u32 *mask) {
    u8 i;
    s32 bit;

    i = 0;
    *mask = 0;
    for (; i < 24; i++) {
        bit = gUnlockBitMap[i];
        if (bit == -1) {
            return;
        }
        if (bit >= 32) {
            if ((b->carUnlocks[1] >> (bit - 32)) & 1) {
                *mask |= 1 << i;
            }
        } else if ((b->carUnlocks[0] >> bit) & 1) {
            *mask |= 1 << i;
        }
    }
}

inline void Unlocks_SetMask(Profile *b, u32 mask) {
    u8 i;

    for (i = 0; i < 24; i++, mask >>= 1) {
        if (mask == 0) {
            return;
        }
        if (mask & 1) {
            s8 bit = gUnlockBitMap[i];

            if (bit >= 32) {
                b->carUnlocks[1] |= 1 << (bit - 32);
            } else {
                b->carUnlocks[0] |= 1 << bit;
            }
        }
    }
}

extern u8 gPasswordChars[];
extern u8 gPasswordEncMask[];
extern u8 gPasswordSwaps[6][2];
extern u8 gPasswordPrevChar;
s32 Password_Encode(p, out)
    Profile *p;
    u8 *out;
{
    u8 buf[12];
    u32 mask;
    u8 bi;
    u8 k;
    u8 r;
    u32 sum;
    u8 t;

    Unlocks_GetMask(p, &mask);
    buf[0] = mask;
    buf[1] = mask >> 8;
    buf[2] = mask >> 16;
    buf[3] = p->trackUnlocks;
    buf[4] = p->trackUnlocks >> 8;
    buf[5] = (p->cupPoints[0] & 0x7F) | ((p->cup & 1) << 7);
    buf[6] = (p->cupPoints[1] & 0x7F) | ((u8)(p->cup << 6) & 0x80);
    buf[7] = (p->cupPoints[2] & 0x7F) | ((p->cupRace & 1) << 7);
    buf[8] = (p->cupPoints[3] & 0x7F) | ((u8)(p->cupRace << 6) & 0x80);
    buf[9] = (p->cupPoints[4] & 0x7F) | ((u8)(p->cupRace << 5) & 0x80);
    buf[10] = (p->cupPoints[5] & 0x7F) | ((u8)(p->cupRace << 4) & 0x80);
    buf[11] = 0;
    gPasswordPrevChar = 0;
    bi = 0;
    k = 0;
    r = 0;
    do {
        if (r < 4) {
            gPasswordPrevChar = (((buf[bi] >> r) & 0x1F) + gPasswordPrevChar) % 32;
            out[k] = gPasswordChars[gPasswordPrevChar];
        } else {
            gPasswordPrevChar = ((((buf[bi] >> r) | ((buf[bi + 1] & gPasswordEncMask[r]) << (8 - r))) & 0x1F) + gPasswordPrevChar) % 32;
            out[k] = gPasswordChars[gPasswordPrevChar];
        }
        k++;
        r += 5;
        if (r >= 8) {
            bi++;
            r -= 8;
        }
    } while (k < 18);
    sum = 0;
    for (bi = 0; bi < 18; bi++) {
        sum += out[bi];
    }
    out[18] = gPasswordChars[sum & 0x1F];
    out[19] = gPasswordChars[31 - (sum & 0x1F)];
    out[20] = 0;
    for (bi = 0; bi < 6; bi++) {
        t = out[gPasswordSwaps[bi][0]];
        out[gPasswordSwaps[bi][0]] = out[gPasswordSwaps[bi][1]];
        out[gPasswordSwaps[bi][1]] = t;
    }
}

typedef struct { char s[20]; } PasswordText;
/* Fixed password (gPasswordCheats): unlock mask (Unlocks_SetMask bits) and track bits it grants. */
typedef struct { char *code; u32 unlockMask; u32 trackUnlocks; } PasswordCheat;
extern u8 gPasswordDecMask[];
extern char sPasswordTwinmill[];
extern PasswordCheat gPasswordCheats[7];

static inline void Password_Unscramble_(u8 *p) {
    u8 i;
    u8 t;

    i = 6;
    do {
        i--;
        t = p[gPasswordSwaps[i][0]];
        p[gPasswordSwaps[i][0]] = p[gPasswordSwaps[i][1]];
        p[gPasswordSwaps[i][1]] = t;
    } while (i != 0);
}

s32 Password_Decode(char *in, Profile *dst) {
    u8 buf[12];
    u8 name[21];
    u8 bi;
    u8 k;
    u8 r;
    u32 sum;
    s32 val;
    u32 idx;

    *(PasswordText *)name = *(PasswordText *)in;
    name[20] = 0;
    if (strcmp((char *)name, sPasswordTwinmill) == 0) {
        dst->carUnlocks[1] |= 0x20;
        return 0;
    }
    for (bi = 0; bi < 7; bi++) {
        idx = bi;
        if (strcmp(gPasswordCheats[idx].code, (char *)name) == 0) {
            Unlocks_SetMask(dst, gPasswordCheats[bi].unlockMask);
            dst->trackUnlocks |= gPasswordCheats[bi].trackUnlocks;
            return 0;
        }
    }
    Password_Unscramble_(name);
    sum = 0;
    for (bi = 0; bi < 18; bi++) {
        sum += name[bi];
    }
    if (name[18] != gPasswordChars[sum & 0x1F] || name[19] != gPasswordChars[31 - (sum & 0x1F)]) {
        return 1;
    }
    for (bi = 0; bi < 11; bi++) {
        buf[bi] = 0;
    }
    gPasswordPrevChar = 0;
    bi = 0;
    k = 0;
    r = 0;
    do {
        u8 fi;
        u8 v;
        u8 prev;
        u8 ch = name[k];

        for (fi = 0; fi < 32; fi++) {
            idx = fi;
            if (gPasswordChars[idx] == ch) {
                v = idx;
                goto found;
            }
        }
        v = 0xFF;
    found:
        prev = gPasswordPrevChar;
        gPasswordPrevChar = v;
        {
            s32 d = v - prev;
            s16 dr = d;
            u8 res;

            if (d >= 0) {
                res = dr;
            } else {
                res = dr + 32;
            }
            val = res;
        }
        if (r < 4) {
            buf[bi] |= (val & 0x1F) << r;
        } else {
            buf[bi] |= val << r;
            buf[bi + 1] |= gPasswordDecMask[r] & (val >> (8 - r));
        }
        k++;
        r += 5;
        if (r >= 8) {
            r -= 8;
            bi++;
        }
    } while (k < 18);
    Unlocks_SetMask(dst, buf[0] | (buf[1] << 8) | (buf[2] << 16));
    dst->trackUnlocks |= buf[3] | (buf[4] << 8);
    dst->cupPoints[0] = buf[5] & 0x7F;
    dst->cupPoints[1] = buf[6] & 0x7F;
    dst->cupPoints[2] = buf[7] & 0x7F;
    dst->cupPoints[3] = buf[8] & 0x7F;
    dst->cupPoints[4] = buf[9] & 0x7F;
    dst->cupPoints[5] = buf[10] & 0x7F;
    dst->cup = (buf[5] >> 7) | ((buf[6] >> 6) & 2);
    dst->cupRace = (buf[7] >> 7) | ((buf[8] >> 6) & 2) | ((buf[9] >> 5) & 4) | ((buf[10] >> 4) & 8);
    if (dst->cup > 2) {
        dst->cup = 0;
    }
    if (dst->cupRace > 5) {
        dst->cupRace = 0;
    }
    return 0;
}

s32 Password_Get(void) {
    Password_Encode();
    return 1;
}

s32 Password_Apply(char *in, Profile *dst) {
    return Password_Decode(in, dst);
}

s8 NameList_Add(char *s) {
    u8 i;
    u8 n;

    for (i = 0; i < gNameListCount; i++) {
        if (strcmp(s, gNameList[i]) == 0) {
            return -1;
        }
    }
    n = gNameListCount;
    gNameList[n] = s;
    gNameListCount = n + 1;
    return n;
}


s8 NameList_Find(char *s) {
    u8 i;

    for (i = 0; i < gNameListCount; i++) {
        if (strcmp(s, gNameList[i]) == 0) {
            return i;
        }
    }
    return -1;
}

void NameList_Remove(char *s) {
    u8 i;
    u8 j;

    for (i = 0; i < gNameListCount; i++) {
        if (strcmp(s, gNameList[i]) == 0) {
            for (j = i; j < gNameListCount; j++) {
                gNameList[j] = gNameList[j + 1];
            }
            gNameList[j] = &sNameListEmpty;
            gNameListCount--;
            return;
        }
    }
}

void NameList_Clear(void) {
    u8 i;

    for (i = 0; i < gNameListCount; i++) {
        gNameList[i] = &sNameListEmpty;
    }
    gNameListCount = 0;
}


void Menu_LoadModel(s32 x) {
    s8 r = NameList_Add(x);

    if (r >= 0) {
        sysWorldLoad(r, x);
    }
}

f32 MenuPos_ToWorldX(s32 arg0) {
    return (((f32) arg0 / 1000.0f) * 1000.0f) + -500.0f;
}

f32 MenuPos_ToWorldY(s32 ms) {
    f32 t;
    t = ms / 1000.0f;
    t = -t * 750.0f;
    return t + 375.0f;
}


f32 MenuPos_ToWorldZ(s32 arg0) {
    return (((f32) (arg0 + 0x1F4) / 1000.0f) * 1000.0f) + -500.0f;
}

void MenuText_Layout(u8 *t) {
    s32 i;
    s32 w;
    s16 x;
    s32 y;
    s32 v;

    w = 0;
    if (t[0x18] != 0) {
        for (i = 0; i < t[0x18] - 1; i++) {
            if (t[0x28] == 2) {
                w += 0x23;
            } else {
                w += MenuFont_Kerning(t[0x28], (*(E0A5_ **)(t + 0x1C))[i].a, (*(E0A5_ **)(t + 0x1C))[i + 1].a);
            }
        }
        if (t[0x28] == 2) {
            w += 0x23;
        } else {
            w += MenuFont_CharWidth(t[0x28], (*(E0A5_ **)(t + 0x1C))[i].a);
        }
        w /= 2;
        if (t[0x27] == 0) {
            v = *(s16 *)(t + 0x20);
        } else {
            v = *(s16 *)(t + 0x20) - w;
        }
        y = *(s16 *)(t + 0x22);
        x = v;
        (*(E0A5_ **)(t + 0x1C))[0].x2 = x;
        (*(E0A5_ **)(t + 0x1C))[0].y2 = y;
        *(P16b_ *)&(*(E0A5_ **)(t + 0x1C))[0].x = *(P16b_ *)&(*(E0A5_ **)(t + 0x1C))[0].x2;
        for (i = 1; i < t[0x18]; i++) {
            if (t[0x28] == 2) {
                x += 0x23;
            } else {
                x += MenuFont_Kerning(t[0x28], (*(E0A5_ **)(t + 0x1C))[i - 1].a, (*(E0A5_ **)(t + 0x1C))[i].a);
            }
            (*(E0A5_ **)(t + 0x1C))[i].x2 = x;
            (*(E0A5_ **)(t + 0x1C))[i].y2 = y;
            *(P16b_ *)&(*(E0A5_ **)(t + 0x1C))[i].x = *(P16b_ *)&(*(E0A5_ **)(t + 0x1C))[i].x2;
        }
    }
}

void MenuSprite_Layout(u8 *t) {
    u8 i;
    s32 w;
    s32 x;
    s32 y;

    i = 0;
    w = 0;
    x = (*(s16 *)(t + 8) + *(s16 *)(t + 0xA)) / 2;
    y = *(s16 *)(t + 0xC);
    for (; i < t[2] - 1; i++) {
        w += MenuFont_Kerning(0, (*(E0A5_ **)(t + 4))[i].a, (*(E0A5_ **)(t + 4))[i + 1].a);
    }
    w += MenuFont_CharWidth(0, (*(E0A5_ **)(t + 4))[i].a);
    w /= 2;
    x -= w;
    (*(E0A5_ **)(t + 4))[0].x2 = x;
    (*(E0A5_ **)(t + 4))[0].y2 = y;
    *(P16b_ *)&(*(E0A5_ **)(t + 4))[0].x = *(P16b_ *)&(*(E0A5_ **)(t + 4))[0].x2;
    for (i = 1; i < t[2]; i++) {
        x += MenuFont_Kerning(0, (*(E0A5_ **)(t + 4))[i - 1].a, (*(E0A5_ **)(t + 4))[i].a);
        (*(E0A5_ **)(t + 4))[i].x2 = x;
        (*(E0A5_ **)(t + 4))[i].y2 = y;
        *(P16b_ *)&(*(E0A5_ **)(t + 4))[i].x = *(P16b_ *)&(*(E0A5_ **)(t + 4))[i].x2;
    }
}

/* Lays out a button label: centred between x0 and x1, or left-aligned at x0 when t[0x13] is 1. */
void MenuButton_Layout(u8 *t) {
    s32 i;
    s32 w;
    s32 x;
    s32 y;
    s32 mid;

    mid = (*(s16 *)(t + 8) + *(s16 *)(t + 0xA)) / 2;
    y = *(s16 *)(t + 0xC);
    if (t[0x13] != 1) {
        w = 0;
        for (i = 0; i < t[2] - 1; i++) {
            w += MenuFont_Kerning(0, (*(E0A5_ **)(t + 4))[i].a, (*(E0A5_ **)(t + 4))[i + 1].a);
        }
        w += MenuFont_CharWidth(0, (*(E0A5_ **)(t + 4))[i].a);
        w /= 2;
        x = mid - w;
    } else {
        x = *(s16 *)(t + 8);
    }
    (*(E0A5_ **)(t + 4))[0].x2 = x;
    (*(E0A5_ **)(t + 4))[0].y2 = y;
    *(P16b_ *)&(*(E0A5_ **)(t + 4))[0].x = *(P16b_ *)&(*(E0A5_ **)(t + 4))[0].x2;
    for (i = 1; i < t[2]; i++) {
        x += MenuFont_Kerning(0, (*(E0A5_ **)(t + 4))[i - 1].a, (*(E0A5_ **)(t + 4))[i].a);
        (*(E0A5_ **)(t + 4))[i].x2 = x;
        (*(E0A5_ **)(t + 4))[i].y2 = y;
        *(P16b_ *)&(*(E0A5_ **)(t + 4))[i].x = *(P16b_ *)&(*(E0A5_ **)(t + 4))[i].x2;
    }
}

void Menu_LayoutAll(void) {
    u32 k;
    u32 i;

    for (k = 0; k < 33; k++) {
        for (i = 0; i < gMenuObjs[k][0]; i++) {
            MenuText_Layout(*(u8 **)(gMenuObjs[k] + 4) + i * 0x2C);
        }
        for (i = 0; i < gMenuObjs[k][8]; i++) {
            MenuSprite_Layout(*(u8 **)(gMenuObjs[k] + 0xC) + i * 0x18);
        }
        for (i = 0; i < gMenuObjs[k][0x10]; i++) {
            MenuButton_Layout(*(u8 **)(gMenuObjs[k] + 0x14) + i * 0x18);
        }
    }
}

void MenuText_ResetPos(u8 *t) {
    u32 i;

    if (t[0x26] == 2) {
        for (i = 0; i < t[0x18]; i++) {
            (*(E0A5_ **)(t + 0x1C))[i].x = (*(E0A5_ **)(t + 0x1C))[i].x2 + 640;
            (*(E0A5_ **)(t + 0x1C))[i].y = (*(E0A5_ **)(t + 0x1C))[i].y2;
        }
    } else if (t[0x26] == 1) {
        for (i = 0; i < t[0x18]; i++) {
            (*(E0A5_ **)(t + 0x1C))[i].x = (*(E0A5_ **)(t + 0x1C))[i].x2 - 640;
            (*(E0A5_ **)(t + 0x1C))[i].y = (*(E0A5_ **)(t + 0x1C))[i].y2;
        }
    } else if (t[0x26] == 0) {
        for (i = 0; i < t[0x18]; i++) {
            *(P16b_ *)&(*(E0A5_ **)(t + 0x1C))[i].x = *(P16b_ *)&(*(E0A5_ **)(t + 0x1C))[i].x2;
        }
    }
}


void MenuText_SetLeaveTarget(u8 *t) {
    u32 i;

    if (t[0x26] == 0) {
        for (i = 0; i < t[0x18]; i++) {
            (*(E0A5_ **)(t + 0x1C))[i].x2 = (*(E0A5_ **)(t + 0x1C))[i].x + 640;
            (*(E0A5_ **)(t + 0x1C))[i].y2 = (*(E0A5_ **)(t + 0x1C))[i].y;
            (*(E0A5_ **)(t + 0x1C))[i].x = (*(E0A5_ **)(t + 0x1C))[i].x2;
        }
    } else if (t[0x26] == 2) {
        for (i = 0; i < t[0x18]; i++) {
            (*(E0A5_ **)(t + 0x1C))[i].x2 = (*(E0A5_ **)(t + 0x1C))[i].x + 640;
            (*(E0A5_ **)(t + 0x1C))[i].y2 = (*(E0A5_ **)(t + 0x1C))[i].y;
        }
    } else if (t[0x26] == 1) {
        for (i = 0; i < t[0x18]; i++) {
            (*(E0A5_ **)(t + 0x1C))[i].x2 = (*(E0A5_ **)(t + 0x1C))[i].x - 640;
            (*(E0A5_ **)(t + 0x1C))[i].y2 = (*(E0A5_ **)(t + 0x1C))[i].y;
        }
    }
}

void MenuSprite_ResetPos(u8 *t) {
    u32 i;

    if (t[0x13] == 2) {
        for (i = 0; i < t[2]; i++) {
            (*(E0A5_ **)(t + 4))[i].x = (*(E0A5_ **)(t + 4))[i].x2 + 640;
            (*(E0A5_ **)(t + 4))[i].y = (*(E0A5_ **)(t + 4))[i].y2;
        }
    } else if (t[0x13] == 1) {
        for (i = 0; i < t[2]; i++) {
            (*(E0A5_ **)(t + 4))[i].x = (*(E0A5_ **)(t + 4))[i].x2 - 640;
            (*(E0A5_ **)(t + 4))[i].y = (*(E0A5_ **)(t + 4))[i].y2;
        }
    } else if (t[0x13] == 0) {
        for (i = 0; i < t[2]; i++) {
            *(P16b_ *)&(*(E0A5_ **)(t + 4))[i].x = *(P16b_ *)&(*(E0A5_ **)(t + 4))[i].x2;
        }
    }
}


void MenuSprite_SetLeaveTarget(T0A2_ *t) {
    u32 i;

    if (t->mode == 2) {
        for (i = 0; i < t->n; i++) {
            t->arr[i].x2 = t->arr[i].x + 640;
            t->arr[i].y2 = t->arr[i].y;
        }
    } else if (t->mode == 1) {
        for (i = 0; i < t->n; i++) {
            t->arr[i].x2 = t->arr[i].x - 640;
            t->arr[i].y2 = t->arr[i].y;
        }
    }
}


void MenuButton_ResetPos(u8 *t) {
    u32 i;

    if (t[0x13] == 2) {
        for (i = 0; i < t[2]; i++) {
            (*(E0A5_ **)(t + 4))[i].x = (*(E0A5_ **)(t + 4))[i].x2 + 640;
            (*(E0A5_ **)(t + 4))[i].y = (*(E0A5_ **)(t + 4))[i].y2;
        }
    } else if (t[0x13] == 1) {
        for (i = 0; i < t[2]; i++) {
            (*(E0A5_ **)(t + 4))[i].x = (*(E0A5_ **)(t + 4))[i].x2 - 640;
            (*(E0A5_ **)(t + 4))[i].y = (*(E0A5_ **)(t + 4))[i].y2;
        }
    } else if (t[0x13] == 0) {
        for (i = 0; i < t[2]; i++) {
            *(P16b_ *)&(*(E0A5_ **)(t + 4))[i].x = *(P16b_ *)&(*(E0A5_ **)(t + 4))[i].x2;
        }
    }
}


void MenuButton_SetLeaveTarget(T0A2_ *t) {
    u32 i;

    if (t->mode == 2) {
        for (i = 0; i < t->n; i++) {
            t->arr[i].x2 = t->arr[i].x + 640;
            t->arr[i].y2 = t->arr[i].y;
        }
    } else if (t->mode == 1) {
        for (i = 0; i < t->n; i++) {
            t->arr[i].x2 = t->arr[i].x - 640;
            t->arr[i].y2 = t->arr[i].y;
        }
    }
}


void MenuButton_Layout(u8 *t);

void Menu_PrepareEnter(t)
    u8 *t;
{
    u32 i;

    for (i = 0; i < t[0]; i++) {
        MenuText_Layout(*(u8 **)(t + 4) + i * 0x2C);
        MenuText_ResetPos(*(u8 **)(t + 4) + i * 0x2C);
    }
    for (i = 0; i < t[8]; i++) {
        MenuSprite_Layout(*(u8 **)(t + 0xC) + i * 0x18);
        MenuSprite_ResetPos(*(u8 **)(t + 0xC) + i * 0x18);
    }
    for (i = 0; i < t[0x10]; i++) {
        MenuButton_Layout(*(u8 **)(t + 0x14) + i * 0x18);
        MenuButton_ResetPos(*(u8 **)(t + 0x14) + i * 0x18);
    }
}

typedef struct { u8 d[0x2C]; } E2Cc_;

void Menu_PrepareLeave(t)
    u8 *t;
{
    u32 i;

    for (i = 0; i < t[0]; i++) {
        MenuText_SetLeaveTarget((u8 *)&(*(E2Cc_ **)(t + 4))[i]);
    }
    for (i = 0; i < t[8]; i++) {
        MenuSprite_SetLeaveTarget((T0A2_ *)&(*(OSMesgQueue **)(t + 0xC))[i]);
    }
    for (i = 0; i < t[0x10]; i++) {
        MenuButton_SetLeaveTarget((T0A2_ *)&(*(OSMesgQueue **)(t + 0x14))[i]);
    }
}

void Menu_ResetAllPos(void) {
    u32 k;
    u32 i;

    for (k = 0; k < 33; k++) {
        for (i = 0; i < gMenuObjs[k][8]; i++) {
            MenuSprite_ResetPos(*(u8 **)(gMenuObjs[k] + 0xC) + i * 0x18);
        }
        for (i = 0; i < gMenuObjs[k][0x10]; i++) {
            MenuButton_ResetPos(*(u8 **)(gMenuObjs[k] + 0x14) + i * 0x18);
        }
    }
}

s32 MenuModels_StartEnter(s32 arg0) {
    u8 *t;
    s32 i;
    f32 off;
    Src10_ *s;
    Dst34_ *d;

    t = (u8 *) arg0;
    for (i = 0; i < t[0x20]; i++) {
        off = 500.0f - MenuPos_ToWorldX((*(Src10_ **) (t + 0x24))[i].a);
        (*(Dst34_ **) (t + 0x28))[i].q[0] = MenuPos_ToWorldX((*(Src10_ **) (t + 0x24))[i].a);
        (*(Dst34_ **) (t + 0x28))[i].q[1] = MenuPos_ToWorldY((*(Src10_ **) (t + 0x24))[i].b);
        (*(Dst34_ **) (t + 0x28))[i].q[2] = MenuPos_ToWorldZ((*(Src10_ **) (t + 0x24))[i].c);
        switch ((*(Src10_ **) (t + 0x24))[i].kind) {
            case 0:
                (*(Dst34_ **) (t + 0x28))[i].p[0] = (*(Dst34_ **) (t + 0x28))[i].q[0];
                goto common;
            case 2:
                (*(Dst34_ **) (t + 0x28))[i].p[0] = (*(Dst34_ **) (t + 0x28))[i].q[0] + off;
            common:
                (*(Dst34_ **) (t + 0x28))[i].p[1] = (*(Dst34_ **) (t + 0x28))[i].q[1];
                (*(Dst34_ **) (t + 0x28))[i].p[2] = (*(Dst34_ **) (t + 0x28))[i].q[2];
                (*(Dst34_ **) (t + 0x28))[i].v[0] = 0.0f;
                (*(Dst34_ **) (t + 0x28))[i].v[1] = 0.0f;
                (*(Dst34_ **) (t + 0x28))[i].v[2] = 0.0f;
                break;
        }
        (*(Dst34_ **) (t + 0x28))[i].w[0] = 0.0f;
        (*(Dst34_ **) (t + 0x28))[i].w[1] = 0.0f;
        (*(Dst34_ **) (t + 0x28))[i].w[2] = 0.0f;
        (*(Dst34_ **) (t + 0x28))[i].e = (*(Src10_ **) (t + 0x24))[i].d;
        (*(Dst34_ **) (t + 0x28))[i].f = (*(Src10_ **) (t + 0x24))[i].d;
    }
}

s32 MenuModels_StartLeave(s32 arg0) {
    u8 *t;
    s32 i;

    t = (u8 *) arg0;
    for (i = 0; i < t[0x20]; i++) {
        switch ((*(Src10_ **) (t + 0x24))[i].kind) {
            case 0:
                break;
            case 2:
                (*(Dst34_ **) (t + 0x28))[i].q[0] = (*(Dst34_ **) (t + 0x28))[i].p[0] + 1000.0f;
                (*(Dst34_ **) (t + 0x28))[i].q[1] = (*(Dst34_ **) (t + 0x28))[i].p[1];
                (*(Dst34_ **) (t + 0x28))[i].q[2] = (*(Dst34_ **) (t + 0x28))[i].p[2];
                (*(Dst34_ **) (t + 0x28))[i].w[0] = 0.0f;
                (*(Dst34_ **) (t + 0x28))[i].w[1] = 0.0f;
                (*(Dst34_ **) (t + 0x28))[i].w[2] = 0.0f;
                break;
        }
        (*(Dst34_ **) (t + 0x28))[i].v[0] = 0.0f;
        (*(Dst34_ **) (t + 0x28))[i].v[1] = 0.0f;
        (*(Dst34_ **) (t + 0x28))[i].v[2] = 0.0f;
        (*(Dst34_ **) (t + 0x28))[i].e = (*(Src10_ **) (t + 0x24))[i].d;
        (*(Dst34_ **) (t + 0x28))[i].f = (*(Src10_ **) (t + 0x24))[i].d;
    }
}

void MenuText_Animate(u8 *t, f32 s) {
    u8 i;
    s32 dx;
    s32 dy;

    for (i = 0; i < t[0x18]; i++) {
        dx = (*(E0A7_ **)(t + 0x1C))[i].x2 - (*(E0A7_ **)(t + 0x1C))[i].x;
        dx *= s;
        dy = (*(E0A7_ **)(t + 0x1C))[i].y2 - (*(E0A7_ **)(t + 0x1C))[i].y;
        dy *= s;
        if (dx > 0) {
            (*(E0A7_ **)(t + 0x1C))[i].x += dx;
        } else {
            (*(E0A7_ **)(t + 0x1C))[i].x = (*(E0A7_ **)(t + 0x1C))[i].x2;
        }
        if (dy > 0) {
            (*(E0A7_ **)(t + 0x1C))[i].y += dy;
        } else {
            (*(E0A7_ **)(t + 0x1C))[i].y = (*(E0A7_ **)(t + 0x1C))[i].y2;
        }
    }
}

void MenuSprite_Animate(u8 *t, f32 s) {
    u8 i;
    s32 dx;
    s32 dy;

    for (i = 0; i < t[2]; i++) {
        dx = (*(E0A7_ **)(t + 4))[i].x2 - (*(E0A7_ **)(t + 4))[i].x;
        dx *= s;
        dy = (*(E0A7_ **)(t + 4))[i].y2 - (*(E0A7_ **)(t + 4))[i].y;
        dy *= s;
        if (dx > 0) {
            (*(E0A7_ **)(t + 4))[i].x += dx;
        } else {
            (*(E0A7_ **)(t + 4))[i].x = (*(E0A7_ **)(t + 4))[i].x2;
        }
        if (dy > 0) {
            (*(E0A7_ **)(t + 4))[i].y += dy;
        } else {
            (*(E0A7_ **)(t + 4))[i].y = (*(E0A7_ **)(t + 4))[i].y2;
        }
    }
}

void MenuButton_Animate(u8 *t, f32 s) {
    s32 i;
    s32 dx;
    s32 dy;

    for (i = 0; i < t[2]; i++) {
        dx = (*(E0A7_ **)(t + 4))[i].x2 - (*(E0A7_ **)(t + 4))[i].x;
        dx *= s;
        dy = (*(E0A7_ **)(t + 4))[i].y2 - (*(E0A7_ **)(t + 4))[i].y;
        dy *= s;
        if (dx > 0) {
            (*(E0A7_ **)(t + 4))[i].x += dx;
        } else {
            (*(E0A7_ **)(t + 4))[i].x = (*(E0A7_ **)(t + 4))[i].x2;
        }
        if (dy > 0) {
            (*(E0A7_ **)(t + 4))[i].y += dy;
        } else {
            (*(E0A7_ **)(t + 4))[i].y = (*(E0A7_ **)(t + 4))[i].y2;
        }
    }
}

typedef struct { f32 x, y, z; } V3mm_;
typedef struct { V3mm_ pos; V3mm_ targetPos; V3mm_ rot; V3mm_ targetRot; s16 target; s16 value; } MenuModel_;

void MenuModel_Animate(void *p, f32 k) {
    MenuModel_ *m = p;
    V3mm_ d;
    V3mm_ r;
    s32 diff;

    d.x = m->targetPos.x - m->pos.x;
    d.y = m->targetPos.y - m->pos.y;
    d.z = m->targetPos.z - m->pos.z;
    d.x *= k;
    d.y *= k;
    d.z *= k;
    m->pos.x += d.x;
    m->pos.y += d.y;
    m->pos.z += d.z;
    r.x = m->targetRot.x - m->rot.x;
    r.y = m->targetRot.y - m->rot.y;
    r.z = m->targetRot.z - m->rot.z;
    r.x *= k;
    r.y *= k;
    r.z *= k;
    m->rot.x += r.x;
    m->rot.y += r.y;
    m->rot.z += r.z;
    diff = m->target - m->value;
    diff = diff * k;
    m->value += diff;
}

void Menu_Animate(u8 *t, u8 i) {
    f32 dt;
    s32 now;
    u32 d;
    s32 k;

    if (gMenuAnimTime == NULL) {
        dt = 0.15f;
        gMenuAnimTime[i] = sysTimeGetMillis();
    } else {
        now = sysTimeGetMillis();
        d = now - gMenuAnimTime[i];
        if (d > 100) {
            dt = 0.1f;
        } else {
            dt = d / 100.0f;
        }
        gMenuAnimTime[i] = now;
    }
    for (k = 0; k < t[0]; k++) {
        MenuText_Animate(*(s32 *) (t + 4) + k * 0x2C, dt);
    }
    for (k = 0; k < t[8]; k++) {
        MenuSprite_Animate(*(s32 *) (t + 0xC) + k * 0x18, dt);
    }
    for (k = 0; k < t[0x10]; k++) {
        MenuButton_Animate(*(s32 *) (t + 0x14) + k * 0x18, dt);
    }
    for (k = 0; k < t[0x20]; k++) {
        MenuModel_Animate(*(s32 *) (t + 0x28) + k * 0x34, dt);
    }
}

void Menu_LoadModels(u8 *menu) {
    u8 i;

    for (i = 0; i < menu[0x20]; i++) {
        Menu_LoadModel(*(s32 *)(*(u8 **)(menu + 0x24) + i * 0x10));
    }
}

void Menu_FreeModels(void) {
    u8 i;

    for (i = 0; i < 32; i++) {
        sysWorldFree(i);
    }
    NameList_Clear();
}

void Menu_StartEnter(s32 arg0) {
    Menu_PrepareEnter();
    MenuModels_StartEnter(arg0);
}

void Menu_StartLeave(s32 arg0) {
    Menu_PrepareLeave();
    MenuModels_StartLeave(arg0);
}

void Menu_ResetTexts(T2C5_ *t) {
    u8 i;

    for (i = 0; i < t->n; i++) {
        MenuText_Layout((s32)&t->arr[i]);
        MenuText_ResetPos(&t->arr[i]);
    }
}


void Menu_LayoutTexts(u8 *t) {
    u8 i;

    for (i = 0; i < t[0]; i++) {
        MenuText_Layout(*(u8 **)(t + 4) + i * 0x2C);
    }
}

void Menu_ResetState(void) {
    u8 i;

    MenuFont_LoadAll();
    Menu_LayoutAll();
    Menu_ResetAllPos();
    for (i = 0; i < 33; i++) {
        gMenuAnimTime[i] = 0;
    }
}

void Menu_FreeFonts(void) {
    MenuFont_FreeAll();
}

/* Returns 1 when the two points are at most 10 apart on both axes. */
u8 Pos_IsNear(P16b_ a, P16b_ b) {
    if ((u32)(a.x - b.x + 10) >= 21 || (u32)(a.y - b.y + 10) >= 21) {
        return 0;
    }
    return 1;
}

s32 MenuText_IsSettled(u8 *t) {
    u8 i;

    for (i = 0; i < t[0x18]; i++) {
        if (!Pos_IsNear(*(P16b_ *)&(*(E0A5_ **)(t + 0x1C))[i].x, *(P16b_ *)&(*(E0A5_ **)(t + 0x1C))[i].x2)) {
            return 0;
        }
    }
    return 1;
}

s32 MenuSprite_IsSettled(u8 *t) {
    u8 i;

    for (i = 0; i < t[2]; i++) {
        if (!Pos_IsNear(*(P16b_ *)&(*(E0A5_ **)(t + 4))[i].x, *(P16b_ *)&(*(E0A5_ **)(t + 4))[i].x2)) {
            return 0;
        }
    }
    return 1;
}

s32 MenuButton_IsSettled(u8 *t) {
    u8 i;

    for (i = 0; i < t[2]; i++) {
        if (!Pos_IsNear(*(P16b_ *)&(*(E0A5_ **)(t + 4))[i].x, *(P16b_ *)&(*(E0A5_ **)(t + 4))[i].x2)) {
            return 0;
        }
    }
    return 1;
}

void Menu_Nop(s32 a) {
    s32 x[4];
}
