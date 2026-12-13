#include <stddef.h>

/* ALFI's NotAKnotStart quadratic spline recurrence.
 * Segment i: S_i(t)=a_i*t^2+b_i*t+y_i, t=x-x_i.
 * The first parabola passes through the first three samples; each next
 * segment preserves the first derivative at the shared knot. */
void piece_quadratic_spline_coefficients(const double *x, const double *y,
                                         double *coefficients, size_t n)
{
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_BEGIN quadratic_spline_coefficients");
#endif

	const double h0 = x[1] - x[0];
	const double h1 = x[2] - x[1];
	const double d0 = (y[1] - y[0]) / h0;
	const double d1 = (y[2] - y[1]) / h1;
	const double a0 = (d1 - d0) / (h0 + h1);
	double b = d0 + h0 * a0;
	double a_previous = a0;
	size_t i;
	coefficients[0] = a0;
	coefficients[1] = d0 - h0 * a0;
	coefficients[2] = y[0];
	coefficients[3] = a0;
	coefficients[4] = b;
	coefficients[5] = y[1];
	for (i = 2; i + 1 < n; ++i) {
		const double previous_h = x[i] - x[i - 1];
		const double h = x[i + 1] - x[i];
		const double d = (y[i + 1] - y[i]) / h;
		const double b_current = b + 2.0 * a_previous * previous_h;
		const double a = (d - b_current) / h;
		coefficients[3 * i] = a;
		coefficients[3 * i + 1] = b_current;
		coefficients[3 * i + 2] = y[i];
		b = b_current;
		a_previous = a;
	}
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_END quadratic_spline_coefficients");
#endif
}