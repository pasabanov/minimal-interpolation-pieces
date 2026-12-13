#include <stddef.h>

/* Forward-difference coefficients: differences[k] = Delta^k y_0.
 * `work` is the in-place difference row; it is updated left-to-right so that
 * work[i+1] still belongs to the previous order when work[i] is written. */
void piece_newton_differences(const double *yv, double *work,
                              double *differences, size_t n)
{
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_BEGIN newton_differences");
#endif

	size_t i, order;
	for (i = 0; i < n; ++i) work[i] = yv[i];
	differences[0] = work[0];
	for (order = 1; order < n; ++order) {
		for (i = 0; i < n - order; ++i)
			work[i] = work[i + 1] - work[i];
		differences[order] = work[0];
	}
#if defined(__GNUC__) || defined(__clang__)
	__asm__("# PIECE_END newton_differences");
#endif
}