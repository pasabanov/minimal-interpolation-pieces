#include <stddef.h>

/* General second barycentric formula: p(x) = sum(w_i y_i/(x-x_i))/sum(w_i/(x-x_i)). */
double piece_barycentric(double x, const double *xv, const double *yv, const double *weights, size_t n)
{
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_BEGIN barycentric");
#endif

	double numerator = 0.0, denominator = 0.0;
	int exact = 0;
	size_t i;
	for (i = 0; i < n; ++i) {
		if (x == xv[i]) { numerator = yv[i]; denominator = 1.0; exact = 1; break; }
		const double q = weights[i] / (x - xv[i]);
		numerator += q * yv[i];
		denominator += q;
	}
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_END barycentric");
#endif
	return exact ? numerator : numerator / denominator;
}