# zstd 1.6.0 (Linux static library)

`lib/libzstd.a` and `include/` are built from upstream tag v1.6.0 (https://github.com/facebook/zstd):

```
make -C lib CFLAGS="-O3 -fPIC" libzstd.a
```

No `-march=native` (it must run on any x86-64). Same version and recipe as `../mingw-deps/lib/libzstd.a` and
`../mingw-deps-x86/lib/libzstd.a` (built with `CC=x86_64-w64-mingw32-gcc AR=x86_64-w64-mingw32-ar` /
`i686-...`). The Makefile puts this directory before the system one, so the Linux build no longer depends on the
distro's libzstd.
