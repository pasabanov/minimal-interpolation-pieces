extern double sin(double);
#include <stddef.h>

/* ALFI Chebyshev-I weights for roots of T_n:
 * w_j = (-1)^j sin((2j+1)pi/(2n)). Compute once per node set. */
void piece_barycentric_weights_cheb1(double *weights, size_t n)
{
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_BEGIN barycentric_weights_cheb1");
#endif

	const double pi = 3.14159265358979323846264338327950288;
	size_t j;
	for (j = 0; j < n; ++j) {
		const double theta = (2.0 * (double)j + 1.0) * pi / (2.0 * (double)n);
		weights[j] = (j & 1U ? -1.0 : 1.0) * sin(theta);
	}
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_END barycentric_weights_cheb1");
#endif
}