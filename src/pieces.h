#ifndef MINIMAL_INTERPOLATION_PIECES_H
#define MINIMAL_INTERPOLATION_PIECES_H

#include <stddef.h>

/* Scalar C kernels. Each declaration has a matching scalar source file. */
double piece_lagrange(double x, const double *nodes, const double *values, size_t n);
double piece_barycentric_general(double x, const double *nodes, const double *values, size_t n);
double piece_barycentric_chebyshev_1(double x, const double *nodes, const double *values, size_t n);
double piece_barycentric_chebyshev_2(double x, const double *nodes, const double *values, size_t n);
void piece_newton_differences(const double *values, double *work, double *differences, size_t n);
void piece_newton_coefficients(const double *differences, double h, double *coefficients, size_t n);
double piece_ma(const double *values, size_t end, size_t window);
double piece_ema(const double *values, size_t n, double alpha);
void piece_quadratic_spline_coefficients(const double *x, const double *y, double *coefficients, size_t n);
void piece_natural_cubic_spline_coefficients(const double *x, const double *y, double *second, double *upper, double *rhs, size_t n);
double piece_natural_cubic_spline(double x, double x0, double h, double y0, double y1, double m0, double m1);

#if defined(__riscv_vector)
double piece_ma_rvv(const double *values, size_t end, size_t window);
double piece_barycentric_rvv(double x, const double *nodes, const double *values, const double *weights, size_t n);
double piece_barycentric_cheb2_rvv(double x, const double *nodes, const double *values, size_t n);
void piece_newton_differences_rvv(const double *values, double *work, double *differences, size_t n);
void piece_newton_coefficients_rvv(const double *differences, double h, double *coefficients, double *scales, size_t n);
#endif

#endif