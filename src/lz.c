#include "common.h"
#include "include_asm.h"
/* The original has no error path: on a corrupt stream it hangs (returning an error code
   would change the ROM). */
#define LZ_HANG() while (1)

typedef struct {
    /* 0x00 */ u32 size;
    /* 0x04 */ union {
        u16 windowBits;
        u8 bytes[2];
    } u;
    /* 0x06 */ u8 pad;
    /* 0x07 */ u8 lengthBits;
} LZHeader; /* size = 0x8 */

extern u16 gLzByteMask[];  /* 0xFF << n: the byte at bit offset n */
extern u16 gLzBitMask[];   /* (1 << n) - 1 */
extern u8 gLzBitPos;       /* bit offset of the read position in the current byte */

u8 *LZ_AdvanceBits(u8 n, u8 *p);

s32 LZ_Decompress(u8 *src, u8 *dst) {
    u16 length;
    u16 distance;
    u8 totalBits;
    u8 lengthBits;
    s32 unused2;
    u32 i;
    u32 j;
    u16 unused;
    u8 *in;
    u8 *out;
    u16 prefix;
    u8 flag;
    u16 value;
    LZHeader *hdr;

    hdr = (LZHeader *)src;
    in = src + 8;
    out = dst;
    unused = 0;
    gLzBitPos = 0;
    totalBits = hdr->lengthBits + hdr->u.bytes[1];
    lengthBits = hdr->lengthBits;
    prefix = (1 << hdr->u.windowBits) + 1;
    for (i = 0; i < prefix; i++) {
        *out++ = *in++;
    }
    gLzBitPos = 0;
    while ((u32)(out - dst) < hdr->size) {
        flag = *in & (1 << gLzBitPos);
        in = LZ_AdvanceBits(1, in);
        if (flag) {
            value = ((in[0] | ((in[1] << 8) | (in[2] << 16))) >> gLzBitPos) & gLzBitMask[totalBits];
            in = LZ_AdvanceBits(totalBits, in);
            distance = (value >> lengthBits) + 1;
            length = value << (16 - lengthBits);
            length = length >> (16 - lengthBits);
            length++;
            if (length == 0) {
                LZ_HANG(); /* corrupt stream: the length wrapped to 0 */
            }
            for (j = 0; j < length; j++) {
                *out++ = *(out - (distance + 1));
            }
        } else {
            *out++ = ((in[0] | (in[1] << 8)) & gLzByteMask[gLzBitPos]) >> gLzBitPos;
            in = LZ_AdvanceBits(8, in);
        }
    }
    return hdr->size;
}

u8 *LZ_AdvanceBits(register u8 n, register u8 *p) {
    gLzBitPos += n;
    while (gLzBitPos >= 8) {
        gLzBitPos -= 8;
        if (gLzBitPos >= 0x10) {
            LZ_HANG(); /* the original hangs here as well */
        }
        p++;
    }
    return p;
}
