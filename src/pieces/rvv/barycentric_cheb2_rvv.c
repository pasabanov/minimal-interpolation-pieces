#include <stddef.h>
#include <riscv_vector.h>

/* Chebyshev-II weights are generated scalarly; independent barycentric terms
 * are evaluated in RVV lanes. VLA storage is intentionally explicit here. */
double piece_barycentric_cheb2_rvv(double x, const double *xv,
                                   const double *yv, size_t n)
{
	double weights[n];
	double numerator = 0.0, denominator = 0.0;
	size_t i;
	for (i = 0; i < n; ++i)
		if (x == xv[i]) return yv[i];
	for (i = 0; i < n; ++i)
		weights[i] = ((i & 1U) ? -1.0 : 1.0) * ((i == 0 || i == n - 1) ? 0.5 : 1.0);
	for (i = 0; i < n; ) {
		const size_t vl = __riscv_vsetvl_e64m1(n - i);
		const vfloat64m1_t dx = __riscv_vfsub_vf_f64m1(__riscv_vle64_v_f64m1(xv + i, vl), x, vl);
		const vfloat64m1_t w = __riscv_vle64_v_f64m1(weights + i, vl);
		const vfloat64m1_t y = __riscv_vle64_v_f64m1(yv + i, vl);
		const vfloat64m1_t q = __riscv_vfdiv_vv_f64m1(w, dx, vl);
		const vfloat64m1_t nq = __riscv_vfmul_vv_f64m1(q, y, vl);
		const vfloat64m1_t nr = __riscv_vfredusum_vs_f64m1_f64m1(nq,
			__riscv_vfmv_v_f_f64m1(0.0, 1), vl);
		const vfloat64m1_t dr = __riscv_vfredusum_vs_f64m1_f64m1(q,
			__riscv_vfmv_v_f_f64m1(0.0, 1), vl);
		numerator += __riscv_vfmv_f_s_f64m1_f64(nr);
		denominator += __riscv_vfmv_f_s_f64m1_f64(dr);
		i += vl;
	}
	return numerator / denominator;
}