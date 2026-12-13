#include <stddef.h>

/* ALFI Chebyshev-II weights: alternating +/-1, endpoint magnitudes 1/2.
 * Compute once per node set; evaluation then uses piece_barycentric(). */
void piece_barycentric_weights_cheb2(double *weights, size_t n)
{
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_BEGIN barycentric_weights_cheb2");
#endif

	size_t j;
	for (j = 0; j < n; ++j) {
		weights[j] = (j & 1U ? -1.0 : 1.0);
		if (j == 0 || j == n - 1) weights[j] *= 0.5;
	}
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_END barycentric_weights_cheb2");
#endif
}