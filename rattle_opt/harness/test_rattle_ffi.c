/* SPDX-License-Identifier: MIT */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "shapeshift_labs_ink_studio_rattle.h"

static uint64_t as_u64(double x) {
    uint64_t u;
    memcpy(&u, &x, sizeof(u));
    return u;
}

static void ref_tet(const double *data, size_t size, size_t r, size_t g, size_t b,
                    double fx, double fy, double fz, double out[3]) {
    size_t sr = 3, sg = size * 3, sb = size * sg, corner = sr + sg + sb;
    size_t start = r * sr + g * sg + b * sb;
    size_t first = sr, second = sg;
    double t; size_t ts;
    if (fx < fy) { t = fx; fx = fy; fy = t; ts = first; first = second; second = ts; }
    if (fy < fz) { t = fy; fy = fz; fz = t; second = sb; }
    if (fx < fy) { t = fx; fx = fy; fy = t; ts = first; first = second; second = ts; }
    for (int c = 0; c < 3; c++) {
        size_t at = start + (size_t)c;
        out[c] = (1.0 - fx) * data[at] + (fx - fy) * data[at + first] +
                 (fy - fz) * data[at + first + second] + fz * data[at + corner];
    }
}

static double lerp(double a, double b, double t) { return a * (1.0 - t) + b * t; }

static void ref_tri(const double *data, size_t size, size_t r, size_t g, size_t b,
                    double fx, double fy, double fz, double out[3]) {
    size_t sr = 3, sg = size * 3, sb = size * sg, corner = sr + sg + sb;
    size_t start = r * sr + g * sg + b * sb;
    for (int c = 0; c < 3; c++) {
        size_t at = start + (size_t)c;
        double lo = lerp(lerp(data[at], data[at + sr], fx), lerp(data[at + sg], data[at + sr + sg], fx), fy);
        double hi = lerp(lerp(data[at + sb], data[at + sb + sr], fx), lerp(data[at + sb + sg], data[at + corner], fx), fy);
        out[c] = lerp(lo, hi, fz);
    }
}

int main(void) {
    const size_t size = 5;
    const size_t len = size * size * size * 3;
    double *data = (double *)malloc(len * sizeof(double));
    if (!data) return 2;
    size_t k = 0;
    for (size_t b = 0; b < size; b++) {
        for (size_t g = 0; g < size; g++) {
            for (size_t r = 0; r < size; r++) {
                double rn = (double)r / (double)(size - 1);
                double gn = (double)g / (double)(size - 1);
                double bn = (double)b / (double)(size - 1);
                data[k++] = rn * 0.7 + gn * 0.2 + bn * 0.1 + 0.15 * rn * gn * bn;
                data[k++] = gn * 0.65 + bn * 0.25 + rn * 0.1 - 0.1 * rn * bn;
                data[k++] = bn * 0.75 + rn * 0.15 + gn * 0.1 + 0.08 * gn * gn;
            }
        }
    }

    const double pts[][3] = {
        {0.11, 0.23, 0.46}, {0.11, 0.46, 0.23}, {0.23, 0.11, 0.46},
        {0.23, 0.46, 0.11}, {0.46, 0.11, 0.23}, {0.46, 0.23, 0.11},
        {0.0, 0.0, 0.0}, {1.0, 1.0, 1.0}, {0.5, 0.5, 0.5},
        {0.5, 0.5, 0.2}, {0.2, 0.5, 0.5}, {0.5, 0.2, 0.5},
        {0.0, 0.75, 0.75}, {0.99, 0.01, 0.5},
    };
    const size_t npts = sizeof(pts) / sizeof(pts[0]);

    size_t checks = 0;
    for (size_t b = 0; b + 1 < size; b++) {
        for (size_t g = 0; g + 1 < size; g++) {
            for (size_t r = 0; r + 1 < size; r++) {
                for (size_t p = 0; p < npts; p++) {
                    double fx = pts[p][0], fy = pts[p][1], fz = pts[p][2];
                    double rt[3], bt[3], ot[3];
                    double rl[3], bl[3], ol[3];
                    ref_tet(data, size, r, g, b, fx, fy, fz, rt);
                    shapeshift_lut_sample_tet_base(data, len, size, r, g, b, fx, fy, fz, bt, 3);
                    shapeshift_lut_sample_tet_opt(data, len, size, r, g, b, fx, fy, fz, ot, 3);
                    ref_tri(data, size, r, g, b, fx, fy, fz, rl);
                    shapeshift_lut_sample_tri_base(data, len, size, r, g, b, fx, fy, fz, bl, 3);
                    shapeshift_lut_sample_tri_opt(data, len, size, r, g, b, fx, fy, fz, ol, 3);
                    for (int c = 0; c < 3; c++) {
                        if (as_u64(rt[c]) != as_u64(bt[c]) || as_u64(bt[c]) != as_u64(ot[c])) {
                            fprintf(stderr, "TET MISMATCH r=%zu g=%zu b=%zu p=%zu c=%d\n", r, g, b, p, c);
                            free(data);
                            return 1;
                        }
                        if (as_u64(rl[c]) != as_u64(bl[c]) || as_u64(bl[c]) != as_u64(ol[c])) {
                            fprintf(stderr, "TRI MISMATCH r=%zu g=%zu b=%zu p=%zu c=%d\n", r, g, b, p, c);
                            free(data);
                            return 1;
                        }
                        checks++;
                    }
                }
            }
        }
    }
    free(data);
    printf("FFI parity PASS: %zu cell/point/channel checks, 0-ULP exact (ref == base == opt)\n", checks);
    return 0;
}
