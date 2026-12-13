#include <stddef.h>

/* EMA_0 = y_0; EMA_i = alpha*y_i + (1-alpha)*EMA_{i-1}. */
double piece_ema(const double *yv, size_t n, double alpha)
{
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_BEGIN ema");
#endif

	double value = yv[0];
	size_t i;
	for (i = 1; i < n; ++i) value = alpha * yv[i] + (1.0 - alpha) * value;
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_END ema");
#endif
	return value;
}