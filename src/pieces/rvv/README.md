# RISC-V Vector Extension (RVV) candidates

These experimental kernels require RVV 1.0 and FP64 vector support, e.g.
`-march=rv64gcv -mabi=lp64d`. They are compiled separately and are not part of
the default host build.

| File | Vectorized work | Notes |
|---|---|---|
| `ma_rvv.c` | Load window values and reduce their sum | One vector reduction per chunk |
| `barycentric_rvv.c` | Form weighted terms and reduce numerator/denominator | Weights are precomputed, as in the scalar interface |
| `barycentric_cheb2_rvv.c` | Same evaluation with Chebyshev-II weights | Weight generation is scalar; term arithmetic/reductions use RVV |
| `newton_differences_rvv.c` | Difference of adjacent array elements | Each order is sequential, indices within an order are independent |
| `newton_coefficients_rvv.c` | Elementwise scale/division of finite differences | Scale generation remains scalar; division is vectorized |

The EMA recurrence and the forward/backward passes of the natural-cubic
tridiagonal solver have loop-carried dependencies. The selected quadratic spline
coefficient recurrence also depends on the previous segment. A single-point
spline evaluation has too little work to amortize vector setup. Lagrange's inner
loop is a product reduction, for which the standard RVV floating-point reduction
operations do not provide a direct product reduction. These are not forced into
artificial scalar wrappers around vector intrinsics; useful experiments would
instead batch independent time series, interpolation queries, or curves.

The RVV files use separate `piece_*_rvv` entry points. They are not included in
`src/pieces.h`, because that header describes the portable scalar C kernels.