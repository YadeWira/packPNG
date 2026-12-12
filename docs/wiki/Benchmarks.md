# Benchmarks

[precomp](https://github.com/schnaader/precomp-cpp) is the reference byte-exact PNG
recompressor (also preflate-based). It treats a PNG as a *deflate stream* and
re-compresses it with LZMA2; packPNG un-filters to *pixels* and uses a real image
codec. Both reproduce the original file **byte-for-byte** — same job, different ratio.

17 real-world PNGs (1.52 MB total), 56-core Xeon E5-2690 v4. Every row verified
byte-exact (17/17). Lower ratio = smaller = better.

| backend | what it does | ratio | encode | decode |
|---|---|---:|---:|---:|
| **TCIP** (default) | preflate + WebP-lossless | **45.7 %** | 2.38 s | 0.72 s |
| **TMCP** (`-preflate-max`) | preflate + kanzi-TPAQX (archival) | 47.6 % | 11.8 s | 11.5 s |
| **TPCL** (`-tpcl`) | preflate + multi-threaded LZMA2 | 64.3 % | 1.68 s | 0.58 s |
| **TVCP** (`-fast`) | kanzi BWT + zstd | 85.6 % | 0.39 s | 0.04 s |
| precomp 0.4.8 | preflate + LZMA2 | 75.3 % | 2.21 s | 0.98 s |

- **TCIP** (the default) is **39 % smaller** than precomp — modelling the image with
  WebP-lossless beats LZMA2-on-deflated-bytes.
- **TPCL** uses precomp's *exact* recipe (preflate + LZMA2) yet wins on **all three
  axes** — smaller (64 vs 75 %) and faster — thanks to a newer preflate + LZMA2.
- **TVCP** trades ratio for raw speed (~6× faster decode than precomp).
- precomp's `-intense` / `-brute` don't change PNG results (the IDAT is already found
  by default; those modes only help raw/embedded zlib in other container types).

> Speed methodology: packPNG times are `-th0` (parallel across files); precomp is
> per-file (it has no batch mode). For a *single* file precomp's encode/decode is
> competitive — it multi-threads LZMA2 internally — so packPNG's speed edge is in
> batch. Ratio is mode-independent.

Measured with the v2.0 line (default backend: preflate + WebP-lossless method 5). Re-measure before quoting a
number for a later release.
