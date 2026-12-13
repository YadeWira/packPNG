# Safety and robustness

What the decoder does with bad input:

- A corrupt or truncated `.ppg` is rejected with a message and exit code 1, never a crash or a hang.
- A size field that claims more than the output cap is refused (library: `packpng_set_max_output_size`; JNG
  streams: `-maxout<MB>`).

## What was measured

- 162/162 PngSuite valid PNGs round-trip byte-exact (per-file + tovyCIP archive).
- 14/14 PngSuite intentionally-corrupt PNGs handled gracefully — no crashes, no hangs.
- 1,500+ fuzz trials of bit-flipped / truncated / appended / fully-random tovyCIP archive inputs — zero AddressSanitizer errors.
- Encode is deterministic (5× same input → identical SHA-256), and 3 concurrent encoders produce identical output (race-free).
- v2.0m (2026-12): 1200 random bit-flipped, truncated and overwritten `.ppg` files decoded with a binary built
  with AddressSanitizer + UBSan, three seeds: 0 crashes, 0 sanitizer reports. Before that run, 7 of 300 such files
  aborted the process through a Rust panic inside preflate; the FFI shim now catches panics and returns an error.
- The vendored packJPG (JNG backend) follows its security releases: v5.0e fixed a hang, v5.0f out-of-range table
  reads, v5.0g a null-pointer write and more out-of-range reads on a corrupt embedded JPEG, v5.0h an out-of-range read in the JPEG-LS path, v5.0j a stack overflow on a crafted progressive arithmetic-coded scan and an oversized DC category.

## What it does not do

- It does not repair damaged files and does not authenticate them. The format carries no checksum, so a flipped
  bit that lands inside a valid range can still decode to different pixels (measured on JNG: 3 of 300
  single-bit flips were not detected). Keep a checksum of the original next to the `.ppg` if you need one.
- `-d` discards metadata and gives up byte-exactness, by design.

Policy and reporting: [SECURITY.md](https://github.com/YadeWira/packPNG/blob/master/SECURITY.md).
