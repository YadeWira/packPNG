# Releases

Newest first. "Format" says whether the `.ppg` bytes changed; none of the 2.0x releases changed it.

| Version | Date | What | Format |
|---|---|---|---|
| 2.0n | 2026-12-16 | vendored packJPG v5.0j: out-of-range accesses on crafted input in the JNG path (a progressive arithmetic-coded scan with Ss=0 and Se>0 overflowed the stack when decoding; a damaged Huffman table gave a DC category above 16) | same |
| 2.0m | 2026-12-12 | vendored zstd 1.5.7 to 1.6.0 (Linux build no longer uses the distro libzstd; output identical); vendored packJPG v5.0h (null-pointer write and out-of-range reads on a corrupt embedded JPEG, truncated `.pjg` rejected); preflate FFI no longer aborts on a corrupt `.ppg`; CLI: `--version`, `stats`, `-vp`, `-maxout`, `ERROR:` prefix, common summary line | same |
| 2.0l | 2026-08-25 | packJPG v5.0e to v5.0f: out-of-range table reads in the DC/AC decoder | same |
| 2.0k | 2026-08-22 | packJPG v4.0e to v5.0e: a hang in the JNG backend | same |
| 2.0j | 2026-08-18 | `l`: validate TVCP pixel-stream/IDAT sections too | same |
| 2.0i | 2026-08-18 | `l` no longer accepts truncated files the decoder would reject | same |
| 2.0h | 2026-08-11 | `l` recognizes current `.ppg` containers | same |
| 2.0g | 2026-08-11 | Windows builds use the posix mingw thread model (deadlock class) | same |
| 2.0f | 2026-08-10 | library: `packpng_get_max_output_size`, cap error detail kept | same |
| 2.0e | 2026-08-10 | library: `packpng_set_max_output_size` decompression-bomb guard | same |
| 2.0d | 2026-07-26 | library: packJPG symbols isolated (`ppng_pjg_`) | same |
| 2.0c | 2026-07-12 | cross-project CLI standard (`-p`, `-d`), new release naming | same |
| 2.0b | 2026-07-09 | Windows 7 x86/x86-64 support (win7compat shim) | same |
| 2.0a | 2026-06-13 | shared libraries, in-memory API, multithreading by default | same |
| 2.0 | 2026-06-13 | LTS: frozen format; TCIP/TVCP/TMCP/TPCL/TCIJ/TCIM backends | frozen |
| 1.9 | 2026-06-13 | preflate + WebP default, MNG support, v2 magic naming | changed (new magics) |

Older 1.x releases: see the [tags](https://github.com/YadeWira/packPNG/tags).
