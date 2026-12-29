#ifndef GORILLA_DELTA_TS_H
#define GORILLA_DELTA_TS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Upper-bound encoded buffer size in bytes for `n` int64_t timestamps.
 * Accounts for 24-byte header + worst-case 68 bits (9 bytes) per residual. */
size_t gorilla_ts_max_encoded_bytes(size_t n);

/* Map a signed 64-bit two's-complement residual to unsigned ZigZag representation. */
uint64_t gorilla_zigzag_encode(uint64_t signed_twos_comp);

/* Recover signed 64-bit two's-complement residual from ZigZag representation. */
uint64_t gorilla_zigzag_decode(uint64_t zz);

/* Losslessly compress `n` int64_t timestamps into `out_buf` (capacity `out_cap` bytes).
 * Writes compressed byte count to `*out_len`. Returns 0 on success, -1 on error/overflow. */
int gorilla_ts_encode(const int64_t *ts, size_t n,
                      uint8_t *out_buf, size_t out_cap, size_t *out_len);

/* Losslessly decompress `in_bytes` from `in_buf` into `out_ts` (capacity `out_cap` elements).
 * Writes decoded element count to `*out_n`. Returns 0 on success, -1 on error/truncation. */
int gorilla_ts_decode(const uint8_t *in_buf, size_t in_bytes,
                      int64_t *out_ts, size_t out_cap, size_t *out_n);

#ifdef __cplusplus
}
#endif

#endif
