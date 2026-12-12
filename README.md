# packPNG

packPNG recompresses PNG, APNG, JNG and MNG files losslessly: a `.png` becomes a `.ppg`
about **54 % smaller** (45.7 % of the original size on 17 real-world PNGs, 1.52 MB in total),
and the `.ppg` restores the **byte-identical original file**, same SHA-256. It undoes the
deflate stream exactly (preflate) and stores the image with WebP-lossless.

> **Maintenance only.** This repository only receives maintenance updates (bug and security
> fixes). Its successor is **[PPA](https://github.com/YadeWira/PPA)**, more robust and more
> secure; new development happens there.

**Platforms:** Linux x86-64 · Windows 7 SP1+ (x86 and x86-64)

[![Latest release](https://img.shields.io/github/v/release/YadeWira/packPNG)](https://github.com/YadeWira/packPNG/releases/latest)
**[Wiki](https://github.com/YadeWira/packPNG/wiki)**: usage in depth, backends, benchmarks, formats, library, building, FAQ.

## Quick use

```bash
packPNG a image.png        # image.ppg
packPNG x image.ppg        # the exact original file again
packPNG a -r -od out/ src/ # a whole folder, outputs into out/
```

`.ppg` is a storage format, not an image a viewer can open.

## The guarantee

`x` returns the original file byte for byte, with every chunk, metadata included. The one
exception is the opt-in `-d`, which strips text/time chunks and is then only pixel-exact.
**The `.ppg` format is frozen since 2.0:** every `2.0x` release decodes the output of any
other `2.0x` (the decoder also still reads older `.ppg` and `.ppgs` files).

## Install

Download the binary from the [latest release](https://github.com/YadeWira/packPNG/releases/latest):

| File | For |
|---|---|
| `packPNG_linux_x64` | Linux x86-64, fully static (no libraries needed) |
| `packPNG_win_x64.exe` / `packPNG_win_x86.exe` | Windows 7 SP1+, 64 / 32 bit, no DLLs to ship |

The Windows `.exe`s are not code-signed; some antivirus programs flag them by heuristic (false
positive). On Debian/Ubuntu x86-64 the release also ships a `.deb`.

## Usage

```
packPNG [a|x|mix|list|stats] [switches] file(s)
```

| Command | Does |
|---|---|
| `a` / `x` | compress / decompress |
| `mix` | compress or decompress each file, whichever applies (default) |
| `list`, `l` | inspect `.ppg` files without extracting |
| `stats` | info of a PNG/JNG/MNG without compressing |
| `--version` | print the version |

| Switch | |
|---|---|
| `-o` | overwrite existing output |
| `-od<dir>` | write output into `<dir>` |
| `-r`, `-fs` | recurse; keep the folder structure under `-od` |
| `-ver` | verify the round trip of each file |
| `-th<N>` | worker threads (`0` = auto) |
| `-np` | no pause at the end |
| `-dry` | do everything but write |
| `-module` | one-line `OK`/`ERROR` output for scripts |
| `-maxout<MB>` | cap on the size of a decoded packJPG stream (JNG), 1 to 4000 |
| `-p`, `-d` | proceed on non-fatal warnings; strip text chunks (**`-d` gives up byte-exactness**) |
| `-v<n>`, `-vp`, `--no-color` | verbosity, progress bar, no colors |

Backends (PNG/APNG; JNG and MNG are picked by format): default = preflate + WebP-lossless ·
`-fast` = much faster, weaker ratio · `-preflate-max` = archival · `-tpcl` = preflate + LZMA2.
Exit codes: `0` ok, `1` at least one file failed, `2` usage error. Details:
[Using packPNG](https://github.com/YadeWira/packPNG/wiki/Using-packPNG).

## Safe by design

`x` rejects a corrupt or truncated `.ppg` with a message and exit code 1; it does not crash.
Measured on v2.0m: 1200 random bit-flipped, truncated and overwritten `.ppg` files under
AddressSanitizer + UBSan, 0 crashes. The decoder does **not** repair damaged files and does not
authenticate them: a flipped bit that stays inside a valid range can still decode to different
pixels, because the format carries no checksum. Policy: [SECURITY.md](SECURITY.md).
More: [Safety and robustness](https://github.com/YadeWira/packPNG/wiki/Safety-and-robustness).

## Library

packPNG also builds as a static library, a `.so` or a Windows DLL with a C API
(`source/packpng.h`):

```c
#include "packpng.h"
packpng_compress_file("image.png", "image.ppg", PACKPNG_TCIP);
packpng_set_max_output_size(64 * 1024 * 1024);   /* untrusted input: cap the output first */
packpng_decompress_file("image.ppg", "out/");
```

See [Library](https://github.com/YadeWira/packPNG/wiki/Library).

## Reporting a bug or a vulnerability

Bugs: [issues](https://github.com/YadeWira/packPNG/issues), with the command, the version
(`packPNG --version`) and a small sample file. **Security problems: do not open a public
issue.** Use GitHub's private vulnerability reporting (Security tab, "Report a vulnerability").

## More

The [wiki](https://github.com/YadeWira/packPNG/wiki) has: Installing · Using packPNG · What
packPNG handles · Benchmarks (including precomp) · Safety and robustness · Library · Platforms ·
Building · Source layout · How it works · Releases · FAQ.

## Building

```bash
cd source
make            # Linux static binary + Windows x86-64 .exe (mingw-w64, posix threads)
make static     # Linux only
make win-x86    # Windows 32-bit
```

g++ with C++17. The dependencies (kanzi, preflate-rs, packJPG) are vendored under
`source/vendor/`; the preflate libraries are rebuilt from `source/vendor/preflate-rs/patches/`
(see its `BUILD.md`). Details: [Building](https://github.com/YadeWira/packPNG/wiki/Building).

## License

MIT, see [LICENSE](LICENSE). Version history: [Releases](https://github.com/YadeWira/packPNG/wiki/Releases).
Discussion: [encode.su thread](https://encode.su/threads/4492-packPNG-Lossless-PNG-APNG-recompressor).
