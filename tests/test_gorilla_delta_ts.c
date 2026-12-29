#include "gorilla_delta_ts.h"
#include <limits.h>
#include <stdio.h>
#include <time.h>

#define BENCH_N 80000

static int64_t g_src[BENCH_N];
static int64_t g_dst[BENCH_N];
static uint8_t g_enc[BENCH_N * 9 + 32];

static int run_unit_tests(void) {
    /* 1. Empty & single-element edge cases. */
    uint8_t small_buf[128];
    int64_t small_out[16];
    size_t enc_len = 0;
    size_t dec_n = 0;

    if (gorilla_ts_encode(NULL, 0, small_buf, sizeof(small_buf), &enc_len) != 0 ||
        gorilla_ts_decode(small_buf, enc_len, small_out, 16, &dec_n) != 0 || dec_n != 0) {
        fprintf(stderr, "FAIL empty stream roundtrip\n");
        return 1;
    }

    const int64_t single[1] = {1735430400000LL};
    if (gorilla_ts_encode(single, 1, small_buf, sizeof(small_buf), &enc_len) != 0 ||
        gorilla_ts_decode(small_buf, enc_len, small_out, 16, &dec_n) != 0 ||
        dec_n != 1 || small_out[0] != single[0]) {
        fprintf(stderr, "FAIL single-element roundtrip\n");
        return 1;
    }

    /* 2. Multi-bucket DoD coverage: 0, +-10, +-150, +-1000, and 64-bit extremes. */
    const int64_t mixed[10] = {
        1000, 2000, 3000,          /* dod = 0 (1-bit) */
        4010,                      /* dod = +10 (9-bit) */
        4870,                      /* dod = -150 (12-bit) */
        6730,                      /* dod = +1000 (16-bit) */
        INT64_MAX - 10,            /* 68-bit extreme positive jump */
        INT64_MIN + 25,            /* 68-bit extreme wraparound jump */
        INT64_MIN + 1025,
        INT64_MIN + 2025
    };
    if (gorilla_ts_encode(mixed, 10, small_buf, sizeof(small_buf), &enc_len) != 0 ||
        gorilla_ts_decode(small_buf, enc_len, small_out, 16, &dec_n) != 0 ||
        dec_n != 10) {
        fprintf(stderr, "FAIL mixed-bucket roundtrip\n");
        return 1;
    }
    for (size_t i = 0; i < 10; ++i) {
        if (small_out[i] != mixed[i]) {
            fprintf(stderr, "FAIL mixed-bucket mismatch at %zu\n", i);
            return 1;
        }
    }

    /* 3. Buffer-overflow & truncation safety checks. */
    if (gorilla_ts_encode(mixed, 10, small_buf, 10, &enc_len) == 0) {
        fprintf(stderr, "FAIL expected encode capacity error\n");
        return 1;
    }
    if (gorilla_ts_decode(small_buf, 4, small_out, 16, &dec_n) == 0) {
        fprintf(stderr, "FAIL expected decode truncation error\n");
        return 1;
    }

    printf("UNIT_TEST_PASS mixed_bytes=%zu\n", enc_len);
    return 0;
}

static int run_80k_telemetry_benchmark(void) {
    uint64_t rng = 0x20261229E30ULL;
    int64_t t = 1735430400000LL; /* millisecond epoch baseline */

    for (size_t i = 0; i < BENCH_N; ++i) {
        rng = rng * 6364136223846793005ULL + 1442695040888963407ULL;
        int64_t jitter = (int64_t)((rng >> 61) % 7ULL) - 3; /* bounded [-3, +3] ms jitter */
        g_src[i] = t + jitter;
        t += 1000;
    }

    size_t enc_bytes = 0;
    size_t dec_n = 0;

    clock_t t0 = clock();
    if (gorilla_ts_encode(g_src, BENCH_N, g_enc, sizeof(g_enc), &enc_bytes) != 0) {
        fprintf(stderr, "FAIL 80k encode\n");
        return 1;
    }
    if (gorilla_ts_decode(g_enc, enc_bytes, g_dst, BENCH_N, &dec_n) != 0) {
        fprintf(stderr, "FAIL 80k decode\n");
        return 1;
    }
    double elapsed_s = (double)(clock() - t0) / (double)CLOCKS_PER_SEC;
    if (elapsed_s < 1e-6) {
        elapsed_s = 1e-6;
    }

    if (dec_n != BENCH_N) {
        fprintf(stderr, "FAIL decoded count=%zu expected=%d\n", dec_n, BENCH_N);
        return 1;
    }

    size_t exact_matches = 0;
    for (size_t i = 0; i < BENCH_N; ++i) {
        if (g_dst[i] == g_src[i]) {
            exact_matches += 1;
        }
    }

    size_t raw_bytes = (size_t)BENCH_N * sizeof(int64_t);
    double ratio = (double)raw_bytes / (double)enc_bytes;
    double saved_pct = 100.0 * (1.0 - (double)enc_bytes / (double)raw_bytes);

    printf("BENCH_80K_PASS points=%d raw_kb=%.2f enc_kb=%.2f ratio=%.2fx saved_pct=%.2f%% "
           "exact=%zu/%d elapsed_s=%.4f\n",
           BENCH_N, (double)raw_bytes / 1024.0, (double)enc_bytes / 1024.0,
           ratio, saved_pct, exact_matches, BENCH_N, elapsed_s);

    if (saved_pct <= 80.0 || exact_matches != BENCH_N) {
        fprintf(stderr, "FAIL 80k compression/lossless check saved_pct=%.2f exact=%zu\n",
                saved_pct, exact_matches);
        return 1;
    }
    return 0;
}

int main(void) {
    if (run_unit_tests() != 0) {
        return 1;
    }
    if (run_80k_telemetry_benchmark() != 0) {
        return 1;
    }
    return 0;
}
