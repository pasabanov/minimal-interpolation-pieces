#include <stddef.h>

/* L(x) = sum_i y_i prod_{j != i} (x-x_j)/(x_i-x_j). */
double piece_lagrange(double x, const double *xv, const double *yv, size_t n)
{
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_BEGIN lagrange");
#endif
	double result = 0.0;
	size_t i, j;
	int exact = 0;
	for (i = 0; i < n; ++i) {
		if (x == xv[i]) {
			result = yv[i];
			exact = 1;
			break;
		}
	}
	if (!exact) {
		for (i = 0; i < n; ++i) {
			double term = yv[i];
			for (j = 0; j < n; ++j)
				if (j != i) term *= (x - xv[j]) / (xv[i] - xv[j]);
			result += term;
		}
	}
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_END lagrange");
#endif
	return result;
}