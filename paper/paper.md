---
title: 'gorilla-delta-ts-c99: Lossless Gorilla Delta-of-Delta and ZigZag Time-Series Compression in Portable C99'
tags:
  - C99
  - time series
  - compression
  - database
  - IoT
  - zero-allocation
authors:
  - name: Mo Fan
    orcid: 0009-0008-3164-4761
    affiliation: 1
affiliations:
  - name: Independent Researcher, China
    index: 1
date: 29 December 2026
bibliography: paper.bib
---

# Summary

High-frequency observability pipelines, edge IoT loggers, and time-series databases ingest millions of 64-bit integer timestamps whose sampling intervals cluster tightly around regular periods. Storing raw `int64_t` values wastes memory and disk bandwidth, whereas general-purpose LZ compressors require block buffering and dynamic allocations. `gorilla-delta-ts-c99` implements a zero-allocation, strictly portable C99 Gorilla-style Delta-of-Delta (DoD) codec combined with unsigned ZigZag variable-bit-width bucket encoding [@pelkonen2015; @jensen2017; @blalock2018].

# Statement of Need

Second-order timestamp residuals $\Delta^2 t_k = (t_k - t_{k-1}) - (t_{k-1} - t_{k-2})$ under bounded clock jitter remain tightly centered around zero. Mapping modular two's-complement residuals through unsigned ZigZag encoding avoids signed-overflow undefined behavior across the entire `int64_t` domain while packing frequent small residuals into `1`, `9`, `12`, or `16` bits and falling back to a `68`-bit escape for arbitrary jumps.

# Architecture and Verification

The library exposes `gorilla_ts_encode`, `gorilla_ts_decode`, `gorilla_ts_max_encoded_bytes`, `gorilla_zigzag_encode`, and `gorilla_zigzag_decode` using only `<stddef.h>` and `<stdint.h>`. Across 80,000 jittered sensor timestamps (`[-3, +3]` ms clock jitter around a 1,000 ms period), the codec compresses `625.00 KB` down to `82.23 KB` (`86.84%` space reduction, `7.60x` compression ratio) with `80,000 / 80,000` bit-exact lossless roundtrip reconstruction and zero heap allocations.

# References
