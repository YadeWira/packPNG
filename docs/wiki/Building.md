# Building

```bash
cd source
make            # Linux static binary + Windows x86-64 mingw .exe (the autonomous releases)
make static     # Linux static binary only
make win-full   # Windows x86-64 .exe only
make win-x86    # Windows x86 (32-bit) .exe, needs the i686 deps
make minimal    # LZMA-only build (no kanzi/zstd/preflate)
make tncp       # experimental TNCP backend (builds the TNCP Rust lib)
make lib / lib-win / lib-win-x86   # libpackPNG
```

Toolchain: g++ with C++17; mingw-w64 with the **posix** thread model for Windows; a Rust toolchain only to rebuild
the preflate libraries. The dependencies are vendored under `source/vendor/` (kanzi, preflate-rs, packJPG,
fast-lzma2, mingw-deps, zstd-linux, win7compat). zstd is v1.6.0 for all three targets. The vendored `.a` files are built locally and not committed; the preflate
libraries are rebuilt from upstream tag v0.7.6 plus `source/vendor/preflate-rs/patches/preflate-rs-v0.7.6-packpng.patch`
(see `source/vendor/preflate-rs/BUILD.md`) with `make preflate-libs PREFLATE_SRC=<checkout>`.

The default binaries are self-contained: the Linux one is `ldd`-clean, the Windows ones depend only on OS DLLs.

Tests: `packPNG a -ver <files>` round-trips each file; `source/bench/run.sh` runs the bench set.
