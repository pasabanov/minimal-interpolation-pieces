#include <math.h>
#include <stddef.h>

/**
 * @file barycentric_chebyshev_1.c
 * @brief Second barycentric formula at roots of the Chebyshev T_n polynomial.
 *
 * Nodes are x_i = cos((2i + 1) pi / (2n)), i = 0,...,n-1.
 * Barycentric weights are proportional to
 *
 *   w_i = (-1)^i sin((2i + 1) pi / (2n)).
 *
 * A common scale factor cancels in the barycentric quotient. The weights are
 * evaluated in the loop; no auxiliary weight array is required.
 */
double piece_barycentric_chebyshev_1(double x, const double *nodes,
                                     const double *values, size_t n)
{
	const double pi = 3.14159265358979323846264338327950288;
	double numerator = 0.0;
	double denominator = 0.0;
	size_t i;

	for (i = 0; i < n; ++i) {
		if (x == nodes[i])
			return values[i];
	}

	for (i = 0; i < n; ++i) {
		double angle = ((2.0 * (double)i + 1.0) * pi) / (2.0 * (double)n);
		double weight = (i & 1U) ? -sin(angle) : sin(angle);
		double term = weight / (x - nodes[i]);
		numerator += term * values[i];
		denominator += term;
	}

	return numerator / denominator;
}
