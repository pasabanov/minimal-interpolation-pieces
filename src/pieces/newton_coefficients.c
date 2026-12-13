#include <stddef.h>

/* Uniform-grid Newton coefficients: c_k = Delta^k y_0 / (k! h^k).
 * The polynomial is P(x)=sum_k c_k product_{
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_BEGIN newton_coefficients");
#endif
j<k}(x-x_j).
 * `differences` is the first column of the forward-difference table. */
void piece_newton_coefficients(const double *differences, double h,
                               double *coefficients, size_t n)
{
	double scale = 1.0;
	size_t k;
	for (k = 0; k < n; ++k) {
		if (k > 0) scale *= (double)k * h;
		coefficients[k] = differences[k] / scale;
	}
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_END newton_coefficients");
#endif
}