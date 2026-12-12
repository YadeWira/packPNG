# Library (libpackPNG)

packPNG is also a **library** — static (`.a`) and shared (`.so` / `.dll`) — with a
small C API (`source/packpng.h`) so archivers and asset pipelines can embed the
codec. **Multithreading is on by default.**

The library bundles a compiled copy of packJPG (for the JNG backend) whose
internal symbols are automatically prefix-isolated at build time
(`source/isolate_pjg_symbols.sh`) — safe to link alongside a *separate*,
standalone packJPG library in the same binary without symbol collisions.

```bash
make lib          # Linux:          libpackpng.a + libpackpng.so + packpng.h
make lib-win      # Windows x86-64: libpackpng-win.a + packpng.dll + libpackpng.dll.a + packpng.def
make lib-win-x86  # Windows x86:    libpackpng-win-x86.a + packpng-x86.dll + libpackpng-x86.dll.a
```

```c
#include "packpng.h"

/* File → file */
packpng_compress_file("image.png", "image.ppg", PACKPNG_TCIP);
packpng_decompress_file("image.ppg", "out/");   /* → out/image.png, byte-exact */

/* In-memory (buffer → buffer) — for embedding */
unsigned char* out; size_t out_len;
packpng_compress_mem(png, png_len, "image.png", &out, &out_len, PACKPNG_TCIP);
/* ... use out/out_len ... */  packpng_free(out);

/* Decompressing untrusted/embedded input? Cap the output size first. */
packpng_set_max_output_size(64 * 1024 * 1024);   /* reject anything claiming >64MB */
packpng_decompress_mem(in, in_len, &out, &out_len);
```

Prebuilt SDK bundles (static + shared + header) are attached to every
[release](https://github.com/YadeWira/packPNG/releases). Full API and link lines:
**[wiki → Library](https://github.com/YadeWira/packPNG/wiki/Library)**.
