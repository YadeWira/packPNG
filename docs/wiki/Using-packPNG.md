# Using packPNG

```
packPNG [a|x|mix|list|stats] [switches] file(s)
packPNG --version
```

| Command | Does |
|---|---|
| `a` | compress only |
| `x` | decompress only |
| `mix` | compress or decompress each file, whichever applies (default) |
| `list`, `l` | inspect `.ppg` files without extracting |
| `stats` | info of a PNG/JNG/MNG (size, dimensions, depth, chunks) without compressing |
| `--version` | print the version, exit 0 |

## Common switches

| Switch | |
|---|---|
| `-o` | overwrite existing output |
| `-np` | no pause at the end |
| `-ver` | verify the round trip of each file |
| `-v0`, `-v1`, `-v2` | verbosity |
| `-r` | recurse into subdirectories |
| `-od<path>` | output folder (or a `.ppg` file name) |
| `-th<N>` | worker threads (`0` = auto) |
| `-dry` | do everything but write |
| `-p` | proceed past non-fatal warnings (for example a chunk with a bad CRC). The original bytes are stored and replayed verbatim either way, so this never risks byte-exactness |
| `-vp` | force the progress bar (also with one file) |
| `-fs` | keep the source folder structure under `-od` when `-r` expands a folder |
| `-module` | machine output (`OK`/`ERROR` and time) |
| `-maxout<MB>` | cap on the size of a decoded packJPG stream (JNG), 1 to 4000 |
| `-d` | strip tEXt/zTXt/iTXt/tIME before compressing. **The one opt-in exception to the byte-exact guarantee**: the round trip is then only pixel-exact, and `-ver` checks pixels instead of bytes. Never touches IHDR/PLTE/IDAT/IEND or the color-management, transparency and physical-size chunks |
| `--no-color` | no ANSI colors |

## Backends (PNG/APNG; JNG and MNG are picked by format)

| Switch | Magic | What |
|---|---|---|
| (default), `-tcip`, `-preflate` | TCIP | preflate + WebP-lossless: best ratio, fast decode |
| `-fast` | TVCP | kanzi + zstd: much faster encode and decode, weaker ratio |
| `-preflate-max` | TMCP | preflate + kanzi-TPAQX: archival, superseded by the default |
| `-tpcl` | TPCL | preflate + LZMA2 (precomp-style) |
| `-tncp` | TNCP | experimental context-mixing coder, needs a `make tncp` build |

## Legacy switches (still accepted)

`-m<1-9>` LZMA preset · `-me` LZMA extreme · `-deep` no brute-force early-out (about 2x slower, 6 % smaller) ·
`-ldf` libdeflate pixel-exact fallback · `-zstd` · `-fl2` · `-kanzi` · `-kpng` · `-kpng-max` · `-perfile` ·
`-zl=<1-22>` zstd level · `-sfth` parallel brute-force inside a file · `-nofsep=<N>` · `-fastdec`.

## Examples

```
packPNG a image.png              compress one PNG
packPNG a -r -od out/ src/       recurse, outputs into out/
packPNG a -ver clip.mng          compress an MNG and verify the round trip
packPNG x image.ppg              restore the exact original
packPNG stats image.png          info without compressing
```

## Exit codes

`0` everything ok · `1` at least one file failed (bad magic, corrupt, I/O error) · `2` usage error (unknown
switch, missing argument). Errors go to stderr and start with `ERROR:`; the last line is
`N file(s)  N ok  N error(s)  N warning(s)`.
