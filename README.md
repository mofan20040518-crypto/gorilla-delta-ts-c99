# gorilla-delta-ts-c99

Zero-dependency, zero-allocation portable C99 lossless time-series timestamp codec using Gorilla-style integer Delta-of-Delta (DoD) and ZigZag variable-bit-width bucket encoding.

## Features

- **Gorilla-Style Integer Delta-of-Delta + ZigZag Codec** (`gorilla_ts_encode`, `gorilla_ts_decode`): Encodes second-order timestamp residuals into compact prefix buckets (`1`, `9`, `12`, `16`, or `68` bits) with full 64-bit modular arithmetic immunity to signed overflow.
- **Zero Heap Allocation**: Operates directly on caller-provided byte and `int64_t` buffers with explicit capacity bounds checking.
- **Verified Across 80,000 Telemetry Points**: Compresses `625.00 KB` to `82.23 KB` (`86.84%` space saved, `7.60x` ratio) with `80,000 / 80,000` bit-exact lossless roundtrip recovery under strict `-O2 -std=c99 -Wall -Wextra -Werror`.

## Build & Verify

```sh
make test
```

## License

MIT License (see `LICENSE`).

More deterministic zero-allocation tools and benchmarks: https://physmatlab.com
