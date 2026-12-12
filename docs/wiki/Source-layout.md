# Source layout

| Path | What |
|---|---|
| `source/packpng.cpp` | the whole codec and CLI |
| `source/packpng.h`, `source/packpng.def` | C API and the Windows export list |
| `source/Makefile` | all build targets |
| `source/isolate_pjg_symbols.sh` | prefixes packJPG's symbols inside libpackPNG (`ppng_pjg_`) |
| `source/vendor/kanzi-cpp` | kanzi entropy/transform library (TVCP, TMCP) |
| `source/vendor/preflate-rs` | preflate static libraries, FFI shim and the patch they are built from |
| `source/vendor/packJPG` | packJPG v5.0h sources, for the JNG backend |
| `source/vendor/zstd-linux` | zstd 1.6.0 static library and headers for the Linux build (the Windows ones are in `mingw-deps*`) |
| `source/vendor/fast-lzma2`, `source/vendor/mingw-deps*` | LZMA2 and the mingw static dependencies |
| `source/vendor/win7compat` | link-time shim so the Rust runtime starts on Windows 7 |
| `source/bench/` | benchmark scripts and sample sets |
| `TNCP/` | experimental neural/context-mixing backend (Rust) |
