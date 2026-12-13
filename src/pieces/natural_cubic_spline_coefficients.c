#include <stddef.h>

/* Natural cubic spline: solve the tridiagonal system for M_i=S''(x_i).
 * M_0=M_{n-1}=0 and
 * h[i-1] M[i-1] + 2(h[i-1]+h[i]) M[i] + h[i] M[i+1]
 * = 6(delta[i]-delta[i-1]). Thomas algorithm, O(n). */
void piece_natural_cubic_spline_coefficients(const double *x, const double *y,
                                             double *second, double *upper,
                                             double *rhs, size_t n)
{
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_BEGIN natural_cubic_spline_coefficients");
#endif

	size_t i;
	second[0] = 0.0;
	second[n - 1] = 0.0;
	upper[0] = 0.0;
	rhs[0] = 0.0;
	for (i = 1; i + 1 < n; ++i) {
		const double h0 = x[i] - x[i - 1];
		const double h1 = x[i + 1] - x[i];
		const double lower = h0;
		const double diagonal = 2.0 * (h0 + h1);
		const double u = h1;
		const double r = 6.0 * ((y[i + 1] - y[i]) / h1 - (y[i] - y[i - 1]) / h0);
		const double pivot = diagonal - lower * upper[i - 1];
		upper[i] = u / pivot;
		rhs[i] = (r - lower * rhs[i - 1]) / pivot;
	}
	for (i = n - 2; i > 0; --i)
		second[i] = rhs[i] - upper[i] * second[i + 1];
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_END natural_cubic_spline_coefficients");
#endif
}