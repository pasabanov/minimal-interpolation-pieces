#include <stddef.h>

/**
 * @file barycentric_general.c
 * @brief Second barycentric formula for arbitrary distinct interpolation nodes.
 *
 * The weights are calculated directly from the nodes:
 *
 *   w_i = 1 / product_{j != i} (x_i - x_j).
 *
 * The interpolant is
 *
 *   P(x) = sum_i(w_i y_i / (x - x_i)) / sum_i(w_i / (x - x_i)).
 *
 * No weight array is constructed. Consequently, each evaluation costs O(n^2)
 * operations instead of O(n) when weights have been precomputed.
 */
double piece_barycentric_general(double x, const double *nodes,
                                 const double *values, size_t n)
{
	double numerator = 0.0;
	double denominator = 0.0;
	size_t i, j;

	for (i = 0; i < n; ++i) {
		if (x == nodes[i])
			return values[i];
	}

	for (i = 0; i < n; ++i) {
		double weight = 1.0;
		for (j = 0; j < n; ++j) {
			if (i != j)
				weight /= nodes[i] - nodes[j];
		}
		double term = weight / (x - nodes[i]);
		numerator += term * values[i];
		denominator += term;
	}

	return numerator / denominator;
}