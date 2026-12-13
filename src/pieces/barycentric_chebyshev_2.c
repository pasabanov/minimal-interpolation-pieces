#include <stddef.h>

/**
 * @file barycentric_chebyshev_2.c
 * @brief Second barycentric formula at extrema of the Chebyshev T_{n-1} polynomial.
 *
 * Nodes are x_i = cos(i pi / (n - 1)), i = 0,...,n-1.
 * Barycentric weights are proportional to
 *
 *   w_i = (-1)^i delta_i,  delta_0 = delta_{n-1} = 1/2,
 *                              delta_i = 1 otherwise.
 *
 * A common scale factor cancels in the quotient. The weights are calculated
 * directly from the index and are not stored in an auxiliary array.
 */
double piece_barycentric_chebyshev_2(double x, const double *nodes,
                                     const double *values, size_t n)
{
	double numerator = 0.0;
	double denominator = 0.0;
	size_t i;

	for (i = 0; i < n; ++i) {
		if (x == nodes[i])
			return values[i];
	}

	for (i = 0; i < n; ++i) {
		double weight = (i & 1U) ? -1.0 : 1.0;
		if (i == 0 || i == n - 1)
			weight *= 0.5;
		double term = weight / (x - nodes[i]);
		numerator += term * values[i];
		denominator += term;
	}

	return numerator / denominator;
}
