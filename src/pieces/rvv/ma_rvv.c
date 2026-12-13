#include <stddef.h>
#include <riscv_vector.h>

/* RVV reduction for a trailing moving-average window. Requires FP64 vector support. */
double piece_ma_rvv(const double *yv, size_t end, size_t window)
{
	double sum = 0.0;
	size_t i = end + 1 - window;
	while (i <= end) {
		const size_t vl = __riscv_vsetvl_e64m1(end + 1 - i);
		const vfloat64m1_t values = __riscv_vle64_v_f64m1(yv + i, vl);
		const vfloat64m1_t reduced = __riscv_vfredusum_vs_f64m1_f64m1(values,
			__riscv_vfmv_v_f_f64m1(0.0, 1), vl);
		sum += __riscv_vfmv_f_s_f64m1_f64(reduced);
		i += vl;
	}
	return sum / (double)window;
}