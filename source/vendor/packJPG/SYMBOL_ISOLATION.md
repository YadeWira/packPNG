# packJPG symbol isolation in libpackPNG

libpackPNG bundles a compiled copy of this vendored packJPG (used for the JNG
backend) into its fat archive (`libpackpng.a`/`.so`/`.dll`). Without isolation,
linking libpackpng into the same binary as a *separate*, standalone packJPG
library caused "multiple definition" errors at link time — or worse, silent
duplicate weak/COMDAT symbol resolution, where the linker picks either copy
with no error, which can produce runtime corruption that looks like a codec
bug rather than a link bug (two different packJPG versions/compilers producing
non-identical code under the same symbol name).

Found via cross-project collaboration with **packMP3** (same author, sibling
project — thanks to PMP3 for the detailed procedure and the two gotchas below).

## Current fix (2.0d+): isolated automatically, no action needed

`source/isolate_pjg_symbols.sh` runs as part of `make lib`/`lib-win`/
`lib-win-x86` — a post-compile, pre-archive step, zero changes to this
vendored packJPG source or to packpng.cpp:

1. Extract every **global** symbol (`nm --defined-only`, uppercase type letter
   — lowercase is file-local and can't collide) from the compiled
   packjpg/aricoder/bitops objects.
2. Exclude `DW.ref.*` (compiler-generated exception-handling personality/
   typeinfo references — renaming those breaks unwinding, and they aren't
   meaningfully "packJPG symbols" anyway).
3. Build a rename map: every remaining symbol → `ppng_pjg_<symbol>`.
4. Apply `objcopy --redefine-syms=map.txt` to those 3 objects (renaming their
   **definitions**) *and* to packpng's own compiled object (renaming the
   matching **undefined references** — i.e. the call sites — so caller and
   callee stay in sync).

Verified (2.0d): `nm -D` / `objdump -T` on all three built libraries
(`libpackpng.so`, `packpng.dll`, `packpng-x86.dll`) show **zero** of the
original packJPG symbol names exported — only the `ppng_pjg_`-prefixed ones.
Byte-exact round-trip confirmed on 13 real JNG samples + PNG, on Linux native
and Windows x86-64/x86 (via wine).

If you're on **2.0d or later, there is nothing to do** — libpackPNG already
never exposes a colliding symbol. The rest of this document is historical
reference for anyone still vendoring **2.0c or earlier**.

## Historical workaround (pre-2.0d, downstream / consumer-side)

Before 2.0d, a consumer linking libpackpng.a alongside their own packJPG had
to do this renaming themselves, on the **already-built** `libpackpng.a`:

```bash
# 1. Pull the global symbols from BOTH sides
nm --defined-only your_objects.o | awk '$2 ~ /^[A-Z]$/ {print $3}' | sort -u > mine.txt
nm --defined-only libpackpng.a   | awk '$2 ~ /^[A-Z]$/ {print $3}' | sort -u > theirs.txt
# 2. The intersection is the actual collision risk
comm -12 mine.txt theirs.txt > collide.txt
# 3. Build the map and apply it
awk '{print $1, "yourprefix_" $1}' collide.txt > redefine_map.txt
objcopy --redefine-syms=redefine_map.txt libpackpng.a libpackpng_renamed.a
```

Two gotchas that cost real debugging time (packMP3's exact numbers: 262
Linux / 296 win64 / 285 win32 map entries):

- **Filter by any global symbol type, not just `T`/`W` (code).** An
  code-only filter misses **data** symbols — e.g. this project's own
  `segm_tables`, `pbitlen_0_1024`, `pbitlen_n2048_2047` are tables, not
  functions, and collide just as hard. Use `$2 ~ /^[A-Z]$/` (any uppercase
  type letter), not `$2 == "T" || $2 == "W"`.
- **Re-archive with `*.o *.obj`, not just `*.o` — and this one is
  platform-specific.** If you re-archive the renamed objects with `ar rcs
  new.a *.o`, any `.obj`-suffixed member gets silently dropped, and the link
  fails later with an unrelated-looking `undefined reference` — no warning
  at the `ar` step itself. This specifically bit packMP3's **win64** build,
  because the Rust-compiled objects (kanzi) in that particular archive use
  `.obj`. It did **not** appear on Linux or win32 builds of the same
  library (0 `.obj` members there) — so if you only test on one platform,
  you can ship this bug for a while before it surfaces.

If you can't upgrade past 2.0c yet, this procedure still works — just budget
for updating it once you do, since it becomes unnecessary overhead from 2.0d
onward.
