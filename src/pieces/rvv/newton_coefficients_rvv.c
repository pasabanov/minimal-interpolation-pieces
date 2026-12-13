#include <stddef.h>
#include <riscv_vector.h>

/* Uniform-grid coefficients. Scale generation is scalar; elementwise division
 * is independent and is performed with RVV. */
void piece_newton_coefficients_rvv(const double *differences, double h,
                                   double *coefficients, double *scales, size_t n)
{
	double scale = 1.0;
	size_t i;
	for (i = 0; i < n; ++i) {
		if (i > 0) scale *= (double)i * h;
		scales[i] = scale;
	}
	for (i = 0; i < n; ) {
		const size_t vl = __riscv_vsetvl_e64m1(n - i);
		const vfloat64m1_t d = __riscv_vle64_v_f64m1(differences + i, vl);
		const vfloat64m1_t s = __riscv_vle64_v_f64m1(scales + i, vl);
		__riscv_vse64_v_f64m1(coefficients + i, __riscv_vfdiv_vv_f64m1(d, s, vl), vl);
		i += vl;
	}
}