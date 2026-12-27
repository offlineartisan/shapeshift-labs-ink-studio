/* SPDX-License-Identifier: MIT */
#ifndef SHAPESHIFT_LABS_INK_STUDIO_RATTLE_H
#define SHAPESHIFT_LABS_INK_STUDIO_RATTLE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Preconditions for all 4 entry points:
 * - data_ptr non-NULL, data_len == size * size * size * 3
 * - 2 <= size <= 256
 * - r + 1 < size, g + 1 < size, b + 1 < size
 * - out_ptr non-NULL, out_len >= 3, non-aliasing with data_ptr
 * - fx, fy, fz finite IEEE-754 binary64 values
 */

void shapeshift_lut_sample_tet_base(
    const double *data_ptr, size_t data_len,
    size_t size, size_t r, size_t g, size_t b,
    double fx, double fy, double fz,
    double *out_ptr, size_t out_len);

void shapeshift_lut_sample_tet_opt(
    const double *data_ptr, size_t data_len,
    size_t size, size_t r, size_t g, size_t b,
    double fx, double fy, double fz,
    double *out_ptr, size_t out_len);

void shapeshift_lut_sample_tri_base(
    const double *data_ptr, size_t data_len,
    size_t size, size_t r, size_t g, size_t b,
    double fx, double fy, double fz,
    double *out_ptr, size_t out_len);

void shapeshift_lut_sample_tri_opt(
    const double *data_ptr, size_t data_len,
    size_t size, size_t r, size_t g, size_t b,
    double fx, double fy, double fz,
    double *out_ptr, size_t out_len);

#ifdef __cplusplus
}
#endif

#endif /* SHAPESHIFT_LABS_INK_STUDIO_RATTLE_H */
