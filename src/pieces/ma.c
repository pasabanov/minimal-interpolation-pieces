#include <stddef.h>

/* Trailing simple moving average: MA_t = (1/m) sum_{k=0}^{m-1} y_{t-k}. */
double piece_ma(const double *yv, size_t end, size_t window)
{
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_BEGIN ma");
#endif

	double sum = 0.0;
	size_t i;
	for (i = end + 1 - window; i <= end; ++i) sum += yv[i];
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_END ma");
#endif
	return sum / (double)window;
}