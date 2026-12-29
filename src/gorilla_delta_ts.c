#include "gorilla_delta_ts.h"

typedef struct {
    uint8_t *buf;
    size_t cap;
    size_t byte_pos;
    uint8_t cur;
    int bit_fill;
} BitWriter;

typedef struct {
    const uint8_t *buf;
    size_t len;
    size_t byte_pos;
    uint8_t cur;
    int bit_rem;
} BitReader;

static int bw_write_bits(BitWriter *bw, uint64_t val, int nbits) {
    for (int i = nbits - 1; i >= 0; --i) {
        uint8_t bit = (uint8_t)((val >> i) & 1ULL);
        bw->cur = (uint8_t)((bw->cur << 1) | bit);
        bw->bit_fill += 1;
        if (bw->bit_fill == 8) {
            if (bw->byte_pos >= bw->cap) {
                return -1;
            }
            bw->buf[bw->byte_pos++] = bw->cur;
            bw->cur = 0;
            bw->bit_fill = 0;
        }
    }
    return 0;
}

static int bw_flush(BitWriter *bw) {
    if (bw->bit_fill > 0) {
        if (bw->byte_pos >= bw->cap) {
            return -1;
        }
        bw->buf[bw->byte_pos++] = (uint8_t)(bw->cur << (8 - bw->bit_fill));
        bw->cur = 0;
        bw->bit_fill = 0;
    }
    return 0;
}

static int br_read_bits(BitReader *br, int nbits, uint64_t *out) {
    uint64_t v = 0;
    for (int i = 0; i < nbits; ++i) {
        if (br->bit_rem == 0) {
            if (br->byte_pos >= br->len) {
                return -1;
            }
            br->cur = br->buf[br->byte_pos++];
            br->bit_rem = 8;
        }
        uint64_t bit = (uint64_t)((br->cur >> (br->bit_rem - 1)) & 1U);
        br->bit_rem -= 1;
        v = (v << 1) | bit;
    }
    *out = v;
    return 0;
}

size_t gorilla_ts_max_encoded_bytes(size_t n) {
    if (n == 0) {
        return 8;
    }
    if (n > (SIZE_MAX - 32) / 9) {
        return SIZE_MAX;
    }
    return 24 + n * 9;
}

uint64_t gorilla_zigzag_encode(uint64_t signed_twos_comp) {
    uint64_t sign_mask = (uint64_t)0 - (signed_twos_comp >> 63);
    return (signed_twos_comp << 1) ^ sign_mask;
}

uint64_t gorilla_zigzag_decode(uint64_t zz) {
    return (zz >> 1) ^ ((uint64_t)0 - (zz & 1ULL));
}

int gorilla_ts_encode(const int64_t *ts, size_t n,
                      uint8_t *out_buf, size_t out_cap, size_t *out_len) {
    if (!out_buf || !out_len || (n > 0 && !ts)) {
        return -1;
    }

    BitWriter bw = {out_buf, out_cap, 0, 0, 0};

    if (bw_write_bits(&bw, (uint64_t)n, 64) != 0) {
        return -1;
    }
    if (n == 0) {
        if (bw_flush(&bw) != 0) {
            return -1;
        }
        *out_len = bw.byte_pos;
        return 0;
    }

    uint64_t prev_t = (uint64_t)ts[0];
    if (bw_write_bits(&bw, prev_t, 64) != 0) {
        return -1;
    }
    if (n == 1) {
        if (bw_flush(&bw) != 0) {
            return -1;
        }
        *out_len = bw.byte_pos;
        return 0;
    }

    uint64_t t1 = (uint64_t)ts[1];
    uint64_t prev_d = t1 - prev_t;
    if (bw_write_bits(&bw, prev_d, 64) != 0) {
        return -1;
    }
    prev_t = t1;

    for (size_t i = 2; i < n; ++i) {
        uint64_t cur_t = (uint64_t)ts[i];
        uint64_t cur_d = cur_t - prev_t;
        uint64_t dod = cur_d - prev_d;
        uint64_t zz = gorilla_zigzag_encode(dod);

        if (zz == 0ULL) {
            if (bw_write_bits(&bw, 0ULL, 1) != 0) {
                return -1;
            }
        } else if (zz < 128ULL) {
            if (bw_write_bits(&bw, 2ULL, 2) != 0 || bw_write_bits(&bw, zz, 7) != 0) {
                return -1;
            }
        } else if (zz < 512ULL) {
            if (bw_write_bits(&bw, 6ULL, 3) != 0 || bw_write_bits(&bw, zz, 9) != 0) {
                return -1;
            }
        } else if (zz < 4096ULL) {
            if (bw_write_bits(&bw, 14ULL, 4) != 0 || bw_write_bits(&bw, zz, 12) != 0) {
                return -1;
            }
        } else {
            if (bw_write_bits(&bw, 15ULL, 4) != 0 || bw_write_bits(&bw, zz, 64) != 0) {
                return -1;
            }
        }

        prev_t = cur_t;
        prev_d = cur_d;
    }

    if (bw_flush(&bw) != 0) {
        return -1;
    }
    *out_len = bw.byte_pos;
    return 0;
}

int gorilla_ts_decode(const uint8_t *in_buf, size_t in_bytes,
                      int64_t *out_ts, size_t out_cap, size_t *out_n) {
    if (!in_buf || !out_n) {
        return -1;
    }

    BitReader br = {in_buf, in_bytes, 0, 0, 0};
    uint64_t count64 = 0;
    if (br_read_bits(&br, 64, &count64) != 0) {
        return -1;
    }
    if (count64 > (uint64_t)out_cap) {
        return -1;
    }
    size_t n = (size_t)count64;
    if (n == 0) {
        *out_n = 0;
        return 0;
    }
    if (!out_ts) {
        return -1;
    }

    uint64_t prev_t = 0;
    if (br_read_bits(&br, 64, &prev_t) != 0) {
        return -1;
    }
    out_ts[0] = (int64_t)prev_t;
    if (n == 1) {
        *out_n = 1;
        return 0;
    }

    uint64_t prev_d = 0;
    if (br_read_bits(&br, 64, &prev_d) != 0) {
        return -1;
    }
    prev_t += prev_d;
    out_ts[1] = (int64_t)prev_t;

    for (size_t i = 2; i < n; ++i) {
        uint64_t b = 0;
        uint64_t zz = 0;
        if (br_read_bits(&br, 1, &b) != 0) {
            return -1;
        }
        if (b == 0ULL) {
            zz = 0ULL;
        } else {
            if (br_read_bits(&br, 1, &b) != 0) {
                return -1;
            }
            if (b == 0ULL) {
                if (br_read_bits(&br, 7, &zz) != 0) {
                    return -1;
                }
            } else {
                if (br_read_bits(&br, 1, &b) != 0) {
                    return -1;
                }
                if (b == 0ULL) {
                    if (br_read_bits(&br, 9, &zz) != 0) {
                        return -1;
                    }
                } else {
                    if (br_read_bits(&br, 1, &b) != 0) {
                        return -1;
                    }
                    if (b == 0ULL) {
                        if (br_read_bits(&br, 12, &zz) != 0) {
                            return -1;
                        }
                    } else {
                        if (br_read_bits(&br, 64, &zz) != 0) {
                            return -1;
                        }
                    }
                }
            }
        }

        uint64_t dod = gorilla_zigzag_decode(zz);
        uint64_t cur_d = prev_d + dod;
        uint64_t cur_t = prev_t + cur_d;
        out_ts[i] = (int64_t)cur_t;
        prev_d = cur_d;
        prev_t = cur_t;
    }

    *out_n = n;
    return 0;
}
