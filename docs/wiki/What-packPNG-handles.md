# What packPNG handles

Every output uses the `.ppg` extension; the decoder picks the path from the file's 4-byte magic, not its name.

| Output | Magic | Expansion | When you get it |
|---|---|---|---|
| **`.ppg`** | `TCIP` | **T**ovy **C**ompresor de **I**mágenes **P**NG | **PNG/APNG DEFAULT (preflate + WebP-lossless): max ratio + fast decode** |
| `.ppg`     | `TVCP` | **T**ovy **V**eloz **C**ompresor **P**NG | PNG/APNG `-fast` (kanzi+zstd): faster encode/decode, weaker ratio |
| **`.ppg`** | `TMCP` | **T**ovy **M**áximo **C**ompresor **P**NG | PNG/APNG `-preflate-max` (preflate + kanzi-TPAQX): extreme ratio |
| **`.ppg`** | `TPCL` | **T**ovy **P**re-**C**ompresor **L**egacy | PNG/APNG `-tpcl` (preflate + multi-threaded LZMA2): precomp-style |
| **`.ppg`** | `TCIJ` | **T**ovy **C**ompresor de **I**mágenes **J**NG | JNG → packJPG on the JPEG portion (v2); store-raw fallback so output never bloats |
| **`.ppg`** | `TCIM` | **T**ovy **C**ompresor de **I**mágenes **M**NG | MNG → preflate container — whole-file (Level A) or segmented-parallel (Level B); store-raw fallback |
| `.ppg`     | `TNCP` | **T**ovy **N**eural **C**ompresor **P**NG | PNG `-tncp` (experimental context-mixing; needs `make tncp`) — falls back to TCIP |
| `.ppg`     | `PPG1` | — | Per-file packPNG (legacy v1.0–v1.4 path; opt-in via `-perfile`) |
| `.ppgs`    | `PPGS` | — | Legacy multi-entry archive (v1.4–v1.5pre) — still decodable |

The decoder still accepts the historical per-file `.ppg` versions (v1 to v15) and the `.ppgs` archives. The v2
magic scheme dropped pre-2.0 compatibility for the solid backends: `TCIP` now means the preflate + WebP default
(old v1.x `.ppg`/`.tcip` used `TCIP` for the kanzi backend, which is now `TVCP`). **Version 2.0 froze the wire
format**: every `2.0x` release decodes any other `2.0x`'s output.

**Rejected:** files whose first bytes are not a PNG, JNG or MNG signature (exit 1, "bad magic"); a chunk with a bad
CRC unless you pass `-p`.

## TCIJ wire format (JNG inputs)

JNG inputs are split into head / image / tail. **v2** (current) routes the JPEG
datastream (JDAT/JDAA) through **packJPG** for a large additional win on the JPEG
portion, with a **store-raw fallback** so output never expands; the decoder also
still reads the original **v1** wrapper below, where the image run was simply
`zstd-19` compressed.

| Offset | Size | Field |
|---:|---:|---|
| 0  | 4  | `TCIJ` magic |
| 4  | 1  | version (= 1; v2 adds packJPG-coded JDAT/JDAA sections) |
| 5  | 1  | flags (reserved, 0) |
| 6  | 2  | filename_len (LE u16) |
| 8  | N  | filename (UTF-8, original `.jng` basename) |
| …  | 4 + 4 | head raw / comp size (LE u32) |
| …  | H  | head bytes (zstd) — JNG chunks before the first JDAT/IDAT/JDAA/JSEP |
| …  | 8 + 8 | image raw / comp size (LE u64) |
| …  | I  | image bytes (zstd-19 `--long=27`) — contiguous JDAT/IDAT/JDAA/JSEP run |
| …  | 4 + 4 | tail raw / comp size (LE u32) |
| …  | T  | tail bytes (zstd) — post-image chunks incl. `IEND` |

Reconstruction is `JNG_SIG (8 B) + head + image + tail`; original chunk
length / type / data / CRC bytes survive untouched, so byte-exact roundtrip
is guaranteed regardless of how the source JNG was encoded.

## TCIM (MNG inputs)

MNG (Multiple-image Network Graphics) is a container that embeds whole PNG,
JNG and Delta-PNG datastreams plus zlib-compressed ancillary chunks. Two levels:

- **Level A (ver 1)** treats the `.mng` as one opaque blob and runs it through the
  **preflate whole-file container** (same backend as `-preflate`): every embedded
  deflate/zlib stream is undone to plain bytes + byte-exact corrections, then the
  whole thing is recompressed. Used for small or highly cross-frame-redundant MNGs.
- **Level B (ver 2)** splits large MNGs (≥ 1 MB) into datastream-aligned byte
  segments — boundaries land right after each `IEND`, so a deflate stream is never
  cut — grouped to ≥ 512 KB, then **preflates each segment on parallel threads** and
  recreates them in parallel on decode. Byte-exact by construction. Measured:
  `abydos.mng` encode 35.3 s → 9.0 s (3.9×) at the same ratio.

The Level-A header is identical to `TCIP` apart from the magic:

| Offset | Size | Field |
|---:|---:|---|
| 0 | 4 | `TCIM` magic |
| 4 | 1 | version (1 = Level A whole-file, 2 = Level B segmented) |
| 5 | 1 | flags — bit0: payload is stored raw (no preflate) |
| 6 | 2 | filename_len (LE u16) |
| 8 | N | filename (UTF-8, original `.mng` basename) |
| … | 8 | original size (LE u64) |
| … | 8 | payload size (LE u64) |
| … | P | payload (preflate container, or raw original if flags bit0 set) |

If the preflate container fails or doesn't beat the original (e.g. an MNG that
is mostly already-compressed JPEG), the **store-raw fallback** kicks in
(flags bit0 = 1, payload = original bytes), so the output never bloats beyond
the ~31-byte header. Measured on real MNGs: `fire6.mng` 40.7 %, `abydos.mng`
71.8 %, `input.mng` 83.5 %, `EXAMPLE2.MNG` 94.3 % — all byte-exact round-trip.