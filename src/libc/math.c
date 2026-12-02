/* KMC libc sin, cos and tan (-O1). The 64-bit conversions call __fixdfdi and __floatdidf in ll.s. */

/* atan(2^-i) * 2^60, i = 0..63 (only the first 52 are used). */
extern long long __sincos_atan[];

/* CORDIC in 2^60 fixed point: starts from (K, 0), K = 0.60725... the CORDIC gain. */

void __sincos(double x, double *sinp, double *cosp) {
    long long z, cx, sy, t;
    int i;

    cx = 0x09B74EDA8435E580LL;
    sy = 0;
    z = (long long)(x * 1152921504606846976.0);
    for (i = 0; i < 52; i++) {
        if (z >= 0) {
            t = cx - (sy >> i);
            sy += cx >> i;
            z -= __sincos_atan[i];
        } else {
            t = cx + (sy >> i);
            sy -= cx >> i;
            z += __sincos_atan[i];
        }
        cx = t;
    }
    *sinp = (double)sy / 1152921504606846976.0;
    *cosp = (double)cx / 1152921504606846976.0;
}

/* Reduces x to [-pi/2, pi/2]; tiny angles return x itself. */
double sin(double x) {
    double s, c;
    int n;

    n = (int)(x / 3.14159265358979312 + (x >= 0.0 ? 0.5 : -0.5));
    x -= n * 3.14159265358979312;
    if ((x < 1e-8) & (x > -1e-8)) {
        return x;
    }
    __sincos(x, &s, &c);
    return (n & 1) ? -s : s;
}

double cos(double x) {
    double s, c;
    int n;

    n = (int)(x / 3.14159265358979312 + (x >= 0.0 ? 0.5 : -0.5));
    x -= n * 3.14159265358979312;
    __sincos(x, &s, &c);
    return (n & 1) ? -c : c;
}

double tan(double x) {
    double s, c;
    int n;

    n = (int)(x / 3.14159265358979312 + (x >= 0.0 ? 0.5 : -0.5));
    x -= n * 3.14159265358979312;
    if ((x < 1e-8) & (x > -1e-8)) {
        return x;
    }
    __sincos(x, &s, &c);
    return s / c;
}
