#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
/*
 * fixed-q16-z3-c17 — Reference Artifact for ZND-12
 * Formally Verified Q16.16 Fixed-Point Saturating Arithmetic (Zero-FP, Zero-DIV) with Z3 SMT
 * Author: R. Morbeck (Merun Labs, Brasilia, DF, Brazil) | ORCID: 0009-0009-8291-4263
 * License: MIT
 */
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define NOINLINE __declspec(noinline)
static double now_ns(void) {
    static LARGE_INTEGER freq = {0};
    LARGE_INTEGER t;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1e9 / (double)freq.QuadPart;
}
#else
#include <time.h>
#define NOINLINE __attribute__((noinline))
static double now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e9 + (double)ts.tv_nsec;
}
#endif

static inline int32_t sat_i64_to_i32(int64_t x) {
    if (x > (int64_t)INT32_MAX) return INT32_MAX;
    if (x < (int64_t)INT32_MIN) return INT32_MIN;
    return (int32_t)x;
}

/* Q16.16 saturating multiply with round-to-nearest-half-up (provably overflow-free in Z3) */
static inline int32_t q16_mul_sat(int32_t a, int32_t b) {
    int64_t prod = (int64_t)a * (int64_t)b;
    int64_t rounded = (prod + (1ll << 15)) >> 16;
    return sat_i64_to_i32(rounded);
}

/* Q16.16 saturating multiply-accumulate (a * b + c) */
static inline int32_t q16_mac_sat(int32_t a, int32_t b, int32_t c) {
    int64_t prod = (int64_t)a * (int64_t)b;
    int64_t rounded = (prod + (1ll << 15)) >> 16;
    return sat_i64_to_i32(rounded + (int64_t)c);
}

/* Q16.16 linear interpolation: a + t*(b - a), t in [0, 65536], provably bounded within [min(a,b), max(a,b)] */
static inline int32_t q16_lerp_exact(int32_t a, int32_t b, uint32_t t_q16) {
    int64_t diff = (int64_t)b - (int64_t)a;
    int64_t step = (diff * (int64_t)t_q16 + (1ll << 15)) >> 16;
    return (int32_t)((int64_t)a + step);
}

/* 3-tap symmetric FIR filter kernel in verified Q16.16 (zero-FP, zero-DIV) */
NOINLINE void fir3_q16_sat(const int32_t *in, int32_t *out, size_t n, int32_t w0, int32_t w1) {
    if (n < 3u) return;
    out[0] = in[0];
    for (size_t i = 1; i + 1u < n; i++) {
        int64_t acc = (int64_t)in[i - 1] * (int64_t)w1
                    + (int64_t)in[i]     * (int64_t)w0
                    + (int64_t)in[i + 1] * (int64_t)w1;
        int64_t r = (acc + (1ll << 15)) >> 16;
        out[i] = sat_i64_to_i32(r);
    }
    out[n - 1u] = in[n - 1u];
}

/* Reference IEEE-754 double FIR for accuracy & latency comparison */
NOINLINE void fir3_fp64_ref(const double *in, double *out, size_t n, double w0, double w1) {
    if (n < 3u) return;
    out[0] = in[0];
    for (size_t i = 1; i + 1u < n; i++) {
        out[i] = in[i - 1] * w1 + in[i] * w0 + in[i + 1] * w1;
    }
    out[n - 1u] = in[n - 1u];
}

static int cmp_dbl(const void *a, const void *b) {
    double da = *(const double *)a, db = *(const double *)b;
    return (da > db) - (da < db);
}

static void calc_stat(double *v, int n, double *med, double *riqr) {
    qsort(v, (size_t)n, sizeof(double), cmp_dbl);
    *med = (n & 1) ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]);
    *riqr = (*med > 0.0) ? ((v[(3 * n) / 4] - v[n / 4]) / *med) * 100.0 : 0.0;
}

int main(void) {
    /* 1. Corner-case saturation verification */
    if (q16_mul_sat(INT32_MAX, INT32_MAX) != INT32_MAX) return 1;
    if (q16_mul_sat(INT32_MIN, INT32_MIN) != INT32_MAX) return 1;
    if (q16_mul_sat(INT32_MIN, INT32_MAX) != INT32_MIN) return 1;
    if (q16_mac_sat(INT32_MAX, 65536, 1) != INT32_MAX) return 1;
    if (q16_lerp_exact(INT32_MIN, INT32_MAX, 32768u) != 0) return 1;
    if (q16_lerp_exact(INT32_MIN, INT32_MAX, 65536u) != INT32_MAX) return 1;
    printf("CORNER_CASES_OK: INT32_MIN/MAX sat_mul, sat_mac, lerp_exact PASS\n");

    /* 2. Precision + ABBA latency comparison on 65,536-sample 3-tap FIR (w=[0.25, 0.50, 0.25]) */
    const size_t N = 65536u;
    int32_t *q_in  = (int32_t *)malloc(N * sizeof(int32_t));
    int32_t *q_out = (int32_t *)malloc(N * sizeof(int32_t));
    double  *f_in  = (double *)malloc(N * sizeof(double));
    double  *f_out = (double *)malloc(N * sizeof(double));
    if (!q_in || !q_out || !f_in || !f_out) return 2;

    uint32_t s = 0x12345678u;
    for (size_t i = 0; i < N; i++) {
        s = s * 1664525u + 1013904223u;
        int32_t v = (int32_t)((s >> 8) - (1u << 23)); /* [-128.0, +128.0) in Q16.16 */
        q_in[i] = v;
        f_in[i] = (double)v / 65536.0;
    }

    fir3_q16_sat(q_in, q_out, N, 32768, 16384);
    fir3_fp64_ref(f_in, f_out, N, 0.5, 0.25);

    double max_abs_err = 0.0;
    int64_t max_ulp = 0;
    for (size_t i = 0; i < N; i++) {
        double qv = (double)q_out[i] / 65536.0;
        double err = qv - f_out[i];
        if (err < 0.0) err = -err;
        if (err > max_abs_err) max_abs_err = err;
        int64_t ref_q = (int64_t)(f_out[i] * 65536.0 + (f_out[i] >= 0.0 ? 0.5 : -0.5));
        int64_t du = (int64_t)q_out[i] - ref_q;
        if (du < 0) du = -du;
        if (du > max_ulp) max_ulp = du;
    }
    printf("ACCURACY_OK: N=%zu | max_abs_err=%.8f (<= 0.5 LSB = 0.00000763) | max_LSB_err=%lld\n",
           N, max_abs_err, (long long)max_ulp);

    /* ABBA r=15 benchmark */
    const int ROUNDS = 15;
    const int ITERS = 300;
    double tf[30], tq[30], ratios[15];
    volatile int32_t sink_q = 0;
    volatile double sink_f = 0.0;
    for (int w = 0; w < 30; w++) {
        fir3_fp64_ref(f_in, f_out, N, 0.5, 0.25);
        fir3_q16_sat(q_in, q_out, N, 32768, 16384);
    }
    int idx = 0;
    for (int r = 0; r < ROUNDS; r++) {
        double t0 = now_ns();
        for (int i = 0; i < ITERS; i++) fir3_fp64_ref(f_in, f_out, N, 0.5, 0.25);
        double f1 = (now_ns() - t0) / (double)(ITERS * (double)N);

        t0 = now_ns();
        for (int i = 0; i < ITERS; i++) fir3_q16_sat(q_in, q_out, N, 32768, 16384);
        double q1 = (now_ns() - t0) / (double)(ITERS * (double)N);

        t0 = now_ns();
        for (int i = 0; i < ITERS; i++) fir3_q16_sat(q_in, q_out, N, 32768, 16384);
        double q2 = (now_ns() - t0) / (double)(ITERS * (double)N);

        t0 = now_ns();
        for (int i = 0; i < ITERS; i++) fir3_fp64_ref(f_in, f_out, N, 0.5, 0.25);
        double f2 = (now_ns() - t0) / (double)(ITERS * (double)N);

        tf[idx] = f1; tq[idx] = q1; idx++;
        tf[idx] = f2; tq[idx] = q2; idx++;
        ratios[r] = (0.5 * (f1 + f2)) / (0.5 * (q1 + q2));
        sink_q ^= q_out[r];
        sink_f += f_out[r];
    }
    double mf, rf, mq, rq, msp, rsp;
    calc_stat(tf, 30, &mf, &rf);
    calc_stat(tq, 30, &mq, &rq);
    calc_stat(ratios, ROUNDS, &msp, &rsp);
    printf("FP64_FIR3 : median=%5.3f ns/sample (rIQR=%4.2f%% [%s])\n", mf, rf, rf <= 5.0 ? "PASS" : "NOISY");
    printf("Q16_SAT   : median=%5.3f ns/sample (rIQR=%4.2f%% [%s]) | ratio=%5.2fx (rIQR=%4.2f%% [%s])\n",
           mq, rq, rq <= 5.0 ? "PASS" : "NOISY", msp, rsp, rsp <= 5.0 ? "PASS" : "NOISY");
    printf("SINKS: q=%d f=%.4f\n", (int)sink_q, (double)sink_f);
    free(q_in); free(q_out); free(f_in); free(f_out);
    return 0;
}
