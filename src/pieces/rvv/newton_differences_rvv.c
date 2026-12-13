#include <stddef.h>
#include <riscv_vector.h>

/* Compute all Delta^k y_0. Each order is updated left-to-right in work;
 * vector lanes process independent entries of that order. */
void piece_newton_differences_rvv(const double *y, double *work,
                                  double *differences, size_t n)
{
	size_t i, order;
	for (i = 0; i < n; ++i) work[i] = y[i];
	differences[0] = work[0];
	for (order = 1; order < n; ++order) {
		for (i = 0; i < n - order; ) {
			const size_t vl = __riscv_vsetvl_e64m1(n - order - i);
			const vfloat64m1_t right = __riscv_vle64_v_f64m1(work + i + 1, vl);
			const vfloat64m1_t left = __riscv_vle64_v_f64m1(work + i, vl);
			__riscv_vse64_v_f64m1(work + i, __riscv_vfsub_vv_f64m1(right, left, vl), vl);
			i += vl;
		}
		differences[order] = work[0];
	}
}