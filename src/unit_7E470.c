#include "common.h"
#include "include_asm.h"



/* sinf.c statics: P[] polynomial, 1/pi, pi split in two, zero. */
extern const f64 sinf_P[5];
extern const f64 sinf_rpi;
extern const f64 sinf_pihi;
extern const f64 sinf_pilo;
extern const f32 sinf_zero;
extern const f32 __libm_qnan_f;
f32 sinf(f32 x) {
    f64 dx, xsq, poly;
    f64 dn;
    s32 n;
    f64 result;
    s32 ix, xpt;

    ix = *(s32 *)&x;
    xpt = (ix >> 22);
    xpt &= 0x1ff;
    if (xpt < 0xff) {
        dx = x;
        if (xpt >= 0xe6) {
            xsq = dx * dx;
            poly = ((sinf_P[4] * xsq + sinf_P[3]) * xsq + sinf_P[2]) * xsq + sinf_P[1];
            result = dx + (dx * xsq) * poly;
            return ((f32)result);
        }
        return (x);
    }
    if (xpt < 0x136) {
        dx = x;
        dn = dx * sinf_rpi;
        n = (s32)((dn >= 0.0) ? (dn + 0.5) : (dn - 0.5));
        dn = n;
        dx = dx - dn * sinf_pihi;
        dx = dx - dn * sinf_pilo;
        xsq = dx * dx;
        poly = ((sinf_P[4] * xsq + sinf_P[3]) * xsq + sinf_P[2]) * xsq + sinf_P[1];
        result = dx + (dx * xsq) * poly;
        if ((n & 1) == 0)
            return ((f32)result);
        return (-(f32)result);
    }
    if (x != x) {
        return (__libm_qnan_f);
    }
    return (sinf_zero);
}

