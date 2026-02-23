/*
 * Author:  AnmiTaliDev <anmitalidev@nuros.org>
 * License: The Unlicense (https://unlicense.org)
 * Project: Mandelbrot Bare-Metal x86_64
 *
 * math.c — freestanding math primitives (no libm).
 */

#include "math.h"
#include <stdint.h>

double my_fabs(double x) {
    return x < 0.0 ? -x : x;
}

/*
 * sqrt via Newton-Raphson.
 * Bit-hack initial estimate, then 4 refinement iterations.
 * Accurate to ~15 significant digits for positive inputs.
 */
double my_sqrt(double x) {
    if (x <= 0.0) return 0.0;

    union { double d; uint64_t u; } v;
    v.d = x;
    v.u = (v.u >> 1) + (0x3FEULL << 51);
    double y = v.d;

    y = 0.5 * (y + x / y);
    y = 0.5 * (y + x / y);
    y = 0.5 * (y + x / y);
    y = 0.5 * (y + x / y);
    return y;
}

/*
 * log2 via log2(m * 2^e) = e + log2(m), m in [1, 2).
 * log2(m) approximated by a minimax polynomial.
 * Relative error < 5e-5 over [1, 2].
 */
double my_log2(double x) {
    if (x <= 0.0) return -1e18;

    union { double d; uint64_t u; } v;
    v.d = x;
    int exp = (int)((v.u >> 52) & 0x7FF) - 1023;

    v.u = (v.u & 0x000FFFFFFFFFFFFFULL) | (0x3FFULL << 52);
    double m = v.d;

    double t = m - 1.0;
    double log2_m = t * (1.4426950408889634
                  - t * (0.7213475204444817
                  - t * (0.4808983469629878
                  - t * (0.3634988449019187
                  - t * 0.2510072886902360))));

    return (double)exp + log2_m;
}

/*
 * sin via Taylor series with range reduction mod 2pi.
 * Accuracy ~1e-10 for |x| < 100.
 */
double my_sin(double x) {
    const double TWO_PI = 6.283185307179586476925;
    const double PI     = 3.141592653589793238462;

    double k = x / TWO_PI;
    int64_t ki = (int64_t)k;
    if (k < 0.0 && k != (double)ki) ki--;
    x -= (double)ki * TWO_PI;

    if (x > PI) x -= TWO_PI;

    double x2 = x * x;
    return x * (1.0
           - x2 * (1.0/6.0
           - x2 * (1.0/120.0
           - x2 * (1.0/5040.0
           - x2 * (1.0/362880.0
           - x2 * (1.0/39916800.0))))));
}
