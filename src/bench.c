#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include "pieces.h"

#define NODE_COUNT 8UL
#define WARMUP_ROUNDS 2UL
#define MEASURE_ROUNDS 7UL

static volatile double benchmark_sink;

static double seconds(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (double)ts.tv_sec + (double)ts.tv_nsec * 1.0e-9;
}

#define RUN_CASE(case_name, expression) do { \
	double elapsed = 0.0; \
	unsigned long round; \
	for (round = 0; round < WARMUP_ROUNDS; ++round) { \
		double sum = 0.0; \
		for (i = 0; i < iterations; ++i) { \
			double x = (double)(i % 1009UL) / 1009.0; \
			(void)x; \
			sum += (expression); \
		} \
		benchmark_sink = sum; \
	} \
	for (round = 0; round < MEASURE_ROUNDS; ++round) { \
		double sum = 0.0; \
		double begin = seconds(); \
		for (i = 0; i < iterations; ++i) { \
			double x = (double)(i % 1009UL) / 1009.0; \
			(void)x; \
			sum += (expression); \
		} \
		elapsed += seconds() - begin; \
		benchmark_sink = sum; \
	} \
	printf("%-30s %10.3f ns/call checksum=% .9e\n", case_name, \
		elapsed * 1.0e9 / ((double)iterations * MEASURE_ROUNDS), benchmark_sink); \
} while (0)

#define RUN_CASE_VOID(case_name, expression, output, count) do { \
	double elapsed = 0.0; \
	unsigned long round; \
	for (round = 0; round < WARMUP_ROUNDS; ++round) \
		for (i = 0; i < iterations; ++i) { expression; } \
	for (round = 0; round < MEASURE_ROUNDS; ++round) { \
		double begin = seconds(); \
		for (i = 0; i < iterations; ++i) { expression; } \
		elapsed += seconds() - begin; \
	} \
	double sum = 0.0; \
	for (i = 0; i < (count); ++i) sum += (output)[i]; \
	benchmark_sink = sum; \
	printf("%-30s %10.3f ns/call checksum=% .9e\n", case_name, \
		elapsed * 1.0e9 / ((double)iterations * MEASURE_ROUNDS), benchmark_sink); \
} while (0)

int main(int argc, char **argv)
{
	unsigned long iterations = 100000UL, i;
	double nodes[NODE_COUNT], values[NODE_COUNT];
	double cheb1_nodes[NODE_COUNT], cheb2_nodes[NODE_COUNT];
	double cheb1_values[NODE_COUNT], cheb2_values[NODE_COUNT];
	double work[NODE_COUNT], differences[NODE_COUNT], newton_coeffs[NODE_COUNT];
	double quadratic_coeffs[3 * (NODE_COUNT - 1UL)];
	double second[NODE_COUNT], upper[NODE_COUNT], rhs[NODE_COUNT];
#if defined(__riscv_vector)
	double weights[NODE_COUNT];
#endif
	const double alpha = 2.0 / 5.0;
	const double h = 1.0 / (double)(NODE_COUNT - 1UL);

	if (argc > 1) {
		char *end = NULL;
		unsigned long parsed = strtoul(argv[1], &end, 10);
		if (end == argv[1] || *end != '\0' || parsed == 0) {
			fprintf(stderr, "usage: %s [positive-iterations]\n", argv[0]);
			return 2;
		}
		iterations = parsed;
	}

	for (i = 0; i < NODE_COUNT; ++i) {
		nodes[i] = (double)i * h;
		values[i] = nodes[i] * nodes[i] * nodes[i] - 2.0 * nodes[i] + 1.0;
		cheb1_nodes[i] = cos(((2.0 * (double)i + 1.0) * 3.14159265358979323846) / (2.0 * (double)NODE_COUNT));
		cheb2_nodes[i] = cos((double)i * 3.14159265358979323846 / (double)(NODE_COUNT - 1UL));
		cheb1_values[i] = cheb1_nodes[i] * cheb1_nodes[i] * cheb1_nodes[i] - 2.0 * cheb1_nodes[i] + 1.0;
		cheb2_values[i] = cheb2_nodes[i] * cheb2_nodes[i] * cheb2_nodes[i] - 2.0 * cheb2_nodes[i] + 1.0;
#if defined(__riscv_vector)
		weights[i] = ((i & 1UL) ? -1.0 : 1.0) * ((i == 0 || i == NODE_COUNT - 1) ? 0.5 : 1.0);
#endif
	}
	piece_newton_differences(values, work, differences, NODE_COUNT);

	printf("iterations: %lu; warm-up rounds: %lu; measured rounds: %lu\n",
		iterations, WARMUP_ROUNDS, MEASURE_ROUNDS);

	RUN_CASE("lagrange", piece_lagrange(x, nodes, values, NODE_COUNT));
	RUN_CASE("barycentric_general", piece_barycentric_general(x, nodes, values, NODE_COUNT));
	RUN_CASE("barycentric_chebyshev_1", piece_barycentric_chebyshev_1(x, cheb1_nodes, cheb1_values, NODE_COUNT));
	RUN_CASE("barycentric_chebyshev_2", piece_barycentric_chebyshev_2(x, cheb2_nodes, cheb2_values, NODE_COUNT));
	RUN_CASE_VOID("newton_differences",
		piece_newton_differences(values, work, differences, NODE_COUNT), differences, NODE_COUNT);
	RUN_CASE_VOID("newton_coefficients",
		piece_newton_coefficients(differences, h, newton_coeffs, NODE_COUNT), newton_coeffs, NODE_COUNT);
	RUN_CASE("moving_average", piece_ma(values, NODE_COUNT - 1UL, 4UL));
	RUN_CASE("exponential_moving_average", piece_ema(values, NODE_COUNT, alpha));
	RUN_CASE_VOID("quadratic_spline_coefficients",
		piece_quadratic_spline_coefficients(nodes, values, quadratic_coeffs, NODE_COUNT),
		quadratic_coeffs, 3UL * (NODE_COUNT - 1UL));
	RUN_CASE_VOID("natural_cubic_spline_coefficients",
		piece_natural_cubic_spline_coefficients(nodes, values, second, upper, rhs, NODE_COUNT),
		second, NODE_COUNT);
	RUN_CASE("natural_cubic_spline_evaluation",
		piece_natural_cubic_spline(x, nodes[0], h, values[0], values[1], second[0], second[1]));

#if defined(__riscv_vector)
	double rvv_scales[NODE_COUNT];
	RUN_CASE("rvv_moving_average", piece_ma_rvv(values, NODE_COUNT - 1UL, 4UL));
	RUN_CASE("rvv_barycentric_cheb2", piece_barycentric_cheb2_rvv(x, cheb2_nodes, cheb2_values, NODE_COUNT));
	RUN_CASE("rvv_barycentric_weighted",
		piece_barycentric_rvv(x, cheb2_nodes, cheb2_values, weights, NODE_COUNT));
	RUN_CASE_VOID("rvv_newton_differences",
		piece_newton_differences_rvv(values, work, differences, NODE_COUNT), differences, NODE_COUNT);
	RUN_CASE_VOID("rvv_newton_coefficients",
		piece_newton_coefficients_rvv(differences, h, newton_coeffs, rvv_scales, NODE_COUNT),
		newton_coeffs, NODE_COUNT);
#endif

	return 0;
}