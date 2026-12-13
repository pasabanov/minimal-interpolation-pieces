/* Evaluate one natural-cubic segment using endpoint values and second derivatives.
 * S(x)=M0*(x1-x)^3/(6h)+M1*(x-x0)^3/(6h)
 * +(y0-M0*h^2/6)*(x1-x)/h +(y1-M1*h^2/6)*(x-x0)/h. */
double piece_natural_cubic_spline(double x, double x0, double h,
                                  double y0, double y1, double m0, double m1)
{
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_BEGIN natural_cubic_spline");
#endif

	const double t = (x - x0) / h;
	const double u = 1.0 - t;
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_END natural_cubic_spline");
#endif
	return m0 * u * u * u * h * h / 6.0
	     + m1 * t * t * t * h * h / 6.0
	     + (y0 - m0 * h * h / 6.0) * u
	     + (y1 - m1 * h * h / 6.0) * t;
}