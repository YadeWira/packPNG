# How it works

Every backend reconstructs the **byte-identical original file** (same SHA-256);
they differ only in how they model the image and what they cost.

### TCIP — the default (preflate + WebP-lossless)

1. **Parse** each PNG/APNG into frames.
2. **preflate** undoes each IDAT/fdAT deflate stream into the *plain* zlib data
   plus a small stream of byte-exact *corrections* — enough to recreate the exact
   original deflate bit-for-bit on decode (regardless of how the source was
   encoded). This replaces the older zlib parameter brute-force and catches the
   files that brute-force could not match.
3. **Re-store the pixels with WebP-lossless** (method 5) — a real 2-D image codec
   that beats a generic byte compressor on photographic and synthetic images alike.
4. **Decode** = WebP-decode the pixels → re-apply the PNG filters → preflate
   *recreates* the exact deflate stream → reassemble the original chunks. Decode is
   fast (~40–90 ms/file); encode scales with pixel count (~0.3–2.3 s/file).

This is what makes TCIP land **~39 % smaller than precomp** while decoding quickly.

### TVCP — `-fast` (kanzi BWT + zstd)

The original tovyCIP pipeline, kept for when speed matters most: inflate each IDAT
to raw pixels, brute-force zlib params (mode 0 = store pixels / mode 1 = store the
deflate stream / mode 2 = libdeflate repack with `-ldf`), separate the per-scanline
filter byte, sort entries biggest-first, then encode in two parallel kanzi streams
(`RLT + BWT + SRT + ZRLT / FPAQ`); the IDAT-passthrough goes through zstd-19 with a
128 MB long-range window. Decode spawns one thread per stream. Much faster
encode/decode, weaker ratio.

| transform | role (TVCP / `-fast` pipeline) |
|---|---|
| **RLT** | Run-Length Transform — collapses runs of repeated bytes |
| **BWT** | Burrows-Wheeler Transform — block-sort that clusters similar symbols |
| **SRT** | Sorted Rank Transform — post-BWT recoding (better than MTF on this stage) |
| **ZRLT** | Zero Run-Length Transform — collapses the long zero runs SRT produces |
| **FPAQ** | Fast PAQ — order-0 binary arithmetic coder, bit-adaptive |
| **zstd-19 long** | for IDAT-passthrough; high-entropy already-compressed deflate streams |

Other backends: **TMCP** (`-preflate-max`, preflate + kanzi-TPAQX, archival),
**TPCL** (`-tpcl`, preflate + multi-threaded LZMA2, precomp-style), **TCIJ** (JNG,
packJPG on the JPEG portion), **TCIM** (MNG container). See the
**[wiki → Backends](https://github.com/YadeWira/packPNG/wiki/Backends)**.
