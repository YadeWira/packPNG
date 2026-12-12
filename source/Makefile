CXX       ?= g++
ZSTD_LIN   ?= vendor/zstd-linux
CXXFLAGS   = -std=c++17 -O3 -Wall -Wextra \
             -funroll-loops -fomit-frame-pointer \
             -march=native \
             -I$(ZSTD_LIN)/include -L$(ZSTD_LIN)/lib
LIBS       = -lz -llzma
LIBS_LDF   = -lz -llzma -ldeflate
LIBS_ZSTD  = -lz -llzma -lzstd

# Third-party deps are vendored under source/vendor/ (sources + headers +
# prebuilt Linux static libs). Override any *_DIR via the environment to point
# at an external checkout instead.

# fast-lzma2 — upstream https://github.com/conor42/fast-lzma2
FL2_DIR   ?= vendor/fast-lzma2
LIBS_FL2   = -lz -llzma $(FL2_DIR)/libfast-lzma2.a -lpthread
INC_FL2    = -I$(FL2_DIR)

# kanzi-cpp — upstream https://github.com/flanglet/kanzi-cpp
# (we use $(KANZI_DIR)/build/libkanzi.a + headers under $(KANZI_DIR)/src).
# v1.8: kanzi target also links libzstd because the tovyCIP/TCIP IDAT
# passthrough and the new TCIJ (JNG) wrapper both call zstd_enc_long.
KANZI_DIR ?= vendor/kanzi-cpp
LIBS_KANZI = -lz -llzma -lzstd $(KANZI_DIR)/build/libkanzi.a -lpthread
INC_KANZI  = -I$(KANZI_DIR)/src

# packJPG — sources compiled in-tree for the kanzi-pjg (TCIJ v2 / JNG) target
PJG_DIR   ?= vendor/packJPG
PJG_SRCS   = $(PJG_DIR)/packjpg.cpp $(PJG_DIR)/aricoder.cpp $(PJG_DIR)/bitops.cpp

# preflate-rs (Rust) — powers the -preflate opt-in max-ratio mode (TCPF output).
# The static libs are large build artifacts (gitignored); (re)build them with
# `make preflate-libs PREFLATE_SRC=/path/to/preflate-rs` (needs the FFI patch in
# vendor/preflate-rs/src/ffi_oneshot.rs + dll crate-type "staticlib"). The Rust
# staticlib pulls these system libs: Linux -lpthread -ldl -lm; Windows
# -lws2_32 -luserenv -lbcrypt -lntdll (all ship with the OS → binary stays autonomous).
PREFLATE_DIR ?= vendor/preflate-rs
PREFLATE_LIB     = $(PREFLATE_DIR)/lib/linux/libpreflate_rs_0_7.a
PREFLATE_LIB_WIN = $(PREFLATE_DIR)/lib/win/libpreflate_rs_0_7.a

# TNCP — experimental neural/CM backend (opt-in -tncp). Rust staticlib built from ../TNCP.
TNCP_DIR ?= ../TNCP
TNCP_LIB  = $(TNCP_DIR)/target/release/libtncp.a
PREFLATE_RT      = -lpthread -ldl -lm
PREFLATE_RT_WIN  = -lws2_32 -luserenv -lbcrypt -lntdll
PREFLATE_SRC ?= /home/forum/git/Otros/preflate-rs

TARGET     = packPNG
SRC        = packpng.cpp

# ── Windows cross-compile (mingw-w64) ─────────────────────────────────────
# Prerequisites (run once):
#   sudo apt install libz-mingw-w64-dev
#   cd /tmp && curl -sL https://github.com/tukaani-project/xz/releases/download/v5.6.4/xz-5.6.4.tar.gz | tar xz
#   cd xz-5.6.4 && ./configure --host=x86_64-w64-mingw32 --prefix=/tmp/xz-win64 \
#     --enable-static --disable-shared --disable-xz --disable-xzdec \
#     --disable-lzmadec --disable-lzmainfo --disable-scripts --disable-doc \
#     CC=x86_64-w64-mingw32-gcc CXX=x86_64-w64-mingw32-g++ && make -j4 install

# POSIX thread model (not the Debian/mingw-w64 default of win32-threads) —
# mixing win32-threads and posix-threads objects in one Windows binary links
# fine but can deadlock or crash at runtime (libstdc++'s internal __gthread
# accounting silently diverges between TUs compiled under different models).
# Found via cross-project collaboration: packMP3 hit a real, reproducible
# hang decoding packJPG-embedded cover art (packJPG has been posix-only
# since its own v4.0e, for two independent prior bugs of the same class);
# packJPG independently reproduced the exact mechanism on real Windows
# (104ms round-trip under posix vs. dead at 90s under win32, 0.09s CPU used
# — the deadlock signature). Anyone consuming libpackpng-win(-x86).a must
# ALSO compile their own objects with the matching -posix driver; a posix
# .a silently absorbed into a win32-model host is indistinguishable from a
# correct build at link time (see wiki → Library, "Thread model" section).
MINGW_CXX   ?= x86_64-w64-mingw32-g++-posix
MINGW_FLAGS  = -std=c++17 -O3 -Wall -Wextra -funroll-loops -fomit-frame-pointer
XZ_WIN      ?= /tmp/xz-win64
MINGW_INC    = -I$(XZ_WIN)/include
MINGW_LIBS   = -static \
               -L$(XZ_WIN)/lib -llzma \
               -lz \
               -lstdc++ -lgcc -lgcc_eh -lws2_32
WIN_TARGET   = packPNG.exe

# ── Windows FULL build (mingw, tovyCIP: kanzi + zstd + packJPG, fully static) ──
# Produces a standalone .exe whose only imports are KERNEL32.dll + msvcrt.dll
# (both shipped with Windows) — no mingw runtime / VC++ redist needed.
# Prerequisites (cross-built once with the mingw toolchain):
#   - zstd + liblzma static libs + headers under $(MINGW_DEPS)/{lib,include}
#       zstd:  make -C lib CC=x86_64-w64-mingw32-gcc AR=x86_64-w64-mingw32-ar libzstd.a
#       xz:    ./configure --host=x86_64-w64-mingw32 --enable-static --disable-shared ...
#   - mingw libkanzi.a: `make -C vendor/kanzi-cpp/src CXX=x86_64-w64-mingw32-g++-posix
#       CC=x86_64-w64-mingw32-gcc-posix AR=x86_64-w64-mingw32-ar lib` — posix
#       driver required, see the MINGW_CXX comment above.
#   - zlib mingw from apt: sudo apt install libz-mingw-w64-dev
MINGW_DEPS    ?= vendor/mingw-deps
MINGW_KANZI   ?= $(KANZI_DIR)/build_win/libkanzi.a
WIN_FULL_TARGET = packPNG-windows-x86_64-full.exe

# win7compat — makes the Windows binaries start on Windows 7 (preflate-rs's
# Rust std hard-imports a few Windows 8+-only functions otherwise; see
# vendor/win7compat/BUILD.md for how the 4 missing imports were found).
# Linked into every Windows target (win-full, lib-win, and their i686
# counterparts) — resolves the symbols locally so the PE import table never
# references the missing DLL exports at all.
WIN7COMPAT_DIR ?= vendor/win7compat
WIN7COMPAT_SRC  = $(WIN7COMPAT_DIR)/synch_shim.c

# ── Windows x86 (32-bit) cross-compile (i686-w64-mingw32) ─────────────────
# Same idea as win-full/lib-win, targeting i686 instead of x86_64 — for
# Windows 7 x86 (and any 32-bit Windows). Deps built once with:
#   - zstd + liblzma: same recipe as MINGW_DEPS but CC/AR = i686-w64-mingw32-*
#       (copied into vendor/mingw-deps-x86/{lib,include})
#   - kanzi: `make -C vendor/kanzi-cpp/src CXX=i686-w64-mingw32-g++-posix
#       CC=i686-w64-mingw32-gcc-posix AR=i686-w64-mingw32-ar
#       KANZI_ARCH_FLAGS="-march=i686 -msse2 -mfpmath=sse" lib` (NOT
#       -march=native — this is the one dep whose upstream Makefile bakes
#       the arch flag unconditionally; native would encode the BUILD HOST's
#       CPU features (e.g. AVX2) into a binary meant for old 32-bit Windows
#       hardware, exactly the audience asking for Win7 x86 in the first
#       place. See the KANZI_ARCH_FLAGS comment in that Makefile.)
#   - preflate-rs: `cargo build --release --target i686-pc-windows-gnu
#       -p preflate_rs_0_7` (needs `rustup target add i686-pc-windows-gnu`;
#       CARGO_TARGET_I686_PC_WINDOWS_GNU_LINKER=i686-w64-mingw32-gcc if cargo
#       doesn't find it automatically) → vendor/preflate-rs/lib/win-x86/.
#   - zlib: from apt (libz-mingw-w64-dev already provides the i686 sysroot's
#       libz.a — no separate vendoring needed, -lz resolves automatically).
I686_CXX          ?= i686-w64-mingw32-g++-posix
MINGW_DEPS_X86    ?= vendor/mingw-deps-x86
I686_KANZI        ?= $(KANZI_DIR)/build_win_x86/libkanzi.a
PREFLATE_LIB_WIN_X86 = $(PREFLATE_DIR)/lib/win-x86/libpreflate_rs_0_7.a
WIN_X86_TARGET    = packPNG-windows-x86-full.exe

.PHONY: all minimal ldf zstd fl2 kanzi kanzi-pjg static tncp lib lib-win lib-win-x86 preflate-libs clean asan win win-full win-x86

# Default build: the self-contained / dependency-free binaries.
#   - Linux:   fully static (no shared libs)        → packPNG
#   - Windows: static mingw .exe (KERNEL32+msvcrt)  → packPNG-windows-x86_64-full.exe
# Both are full tovyCIP (kanzi + zstd + packJPG) using the vendored deps.
# The Windows half needs the mingw toolchain; if it's not installed, build just
# the Linux binary with `make static`. For the tiny LZMA-only dynamic build use
# `make minimal`.
all: static win-full

# Minimal LZMA-only build (smallest binary; links shared libz/liblzma at runtime).
minimal: $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $^ $(LIBS)

# Build with libdeflate support (-ldf flag, faster inflate + mode-2 repack)
ldf: $(SRC)
	$(CXX) $(CXXFLAGS) -DUSE_LIBDEFLATE -o $(TARGET) $^ $(LIBS_LDF)

# Build with Zstd support (-zstd flag, solid Zstd block instead of LZMA)
zstd: $(SRC)
	$(CXX) $(CXXFLAGS) -DUSE_ZSTD -o $(TARGET) $^ $(LIBS_ZSTD)

# Build with fast-lzma2 support (-fl2 flag, ~2-4x faster encode at +1-2% size)
fl2: $(SRC)
	$(CXX) $(CXXFLAGS) -DUSE_FL2 $(INC_FL2) -o $(TARGET) $^ $(LIBS_FL2)

# Build with kanzi + zstd support — this is the v1.7+/v1.8 production target.
# Kanzi powers the tovyCIP pixel stream; zstd powers the IDAT-passthrough and
# the new TCIJ (JNG) head/image/tail sections.
kanzi: $(SRC)
	$(CXX) $(CXXFLAGS) -DUSE_KANZI -DUSE_ZSTD $(INC_KANZI) -o $(TARGET) $^ $(LIBS_KANZI)

# kanzi + packJPG: enables TCIJ v2 (JNG Phase 2) — JDAT/JDAA routed through packJPG
kanzi-pjg: $(SRC)
	$(CXX) $(CXXFLAGS) -DBUILD_LIB -I$(PJG_DIR) -c $(PJG_DIR)/packjpg.cpp -o packjpg_lib.o
	$(CXX) $(CXXFLAGS) -c $(PJG_DIR)/aricoder.cpp -o aricoder_lib.o
	$(CXX) $(CXXFLAGS) -c $(PJG_DIR)/bitops.cpp   -o bitops_lib.o
	$(CXX) $(CXXFLAGS) -DUSE_KANZI -DUSE_ZSTD -DUSE_PACKJPG -I$(PJG_DIR) $(INC_KANZI) \
	    -o $(TARGET) $(SRC) packjpg_lib.o aricoder_lib.o bitops_lib.o $(LIBS_KANZI)

# Fully static Linux build (full tovyCIP). Produces a single self-contained
# binary with NO shared-library dependencies (`ldd` → "not a dynamic executable")
# — portable across distros. Needs the static system libs: the .a files from
# zlib1g-dev, liblzma-dev, libzstd-dev plus libc.a (libc6-dev) and libstdc++.a.
static: $(SRC)
	$(CXX) $(CXXFLAGS) -DBUILD_LIB -I$(PJG_DIR) -c $(PJG_DIR)/packjpg.cpp -o packjpg_lib.o
	$(CXX) $(CXXFLAGS) -c $(PJG_DIR)/aricoder.cpp -o aricoder_lib.o
	$(CXX) $(CXXFLAGS) -c $(PJG_DIR)/bitops.cpp   -o bitops_lib.o
	$(CXX) $(CXXFLAGS) -static -DUSE_KANZI -DUSE_ZSTD -DUSE_PACKJPG -DUSE_PREFLATE -I$(PJG_DIR) $(INC_KANZI) \
	    -o $(TARGET) $(SRC) packjpg_lib.o aricoder_lib.o bitops_lib.o \
	    -lzstd -llzma -lz $(KANZI_DIR)/build/libkanzi.a $(PREFLATE_LIB) -lpthread $(PREFLATE_RT)

# libpackPNG — static + shared library + C API (packpng.h). Self-contained fat
# archives (packpng + packjpg + kanzi + preflate merged); consumers link only the
# system libs. Objects are -fPIC so they serve both the .a and the .so. Linux:
lib: $(SRC) packpng.h
	$(CXX) $(CXXFLAGS) -fPIC -DBUILD_LIB -I$(PJG_DIR) -c $(PJG_DIR)/packjpg.cpp -o packjpg_lib.o
	$(CXX) $(CXXFLAGS) -fPIC -c $(PJG_DIR)/aricoder.cpp -o aricoder_lib.o
	$(CXX) $(CXXFLAGS) -fPIC -c $(PJG_DIR)/bitops.cpp   -o bitops_lib.o
	$(CXX) $(CXXFLAGS) -fPIC -DBUILD_LIB -DUSE_KANZI -DUSE_ZSTD -DUSE_PACKJPG -DUSE_PREFLATE \
	    -I$(PJG_DIR) $(INC_KANZI) -c $(SRC) -o packpng_lib.o
	./isolate_pjg_symbols.sh nm objcopy packjpg_lib.o aricoder_lib.o bitops_lib.o -- \
	    packjpg_lib.o aricoder_lib.o bitops_lib.o packpng_lib.o
	rm -f libpackpng.a
	printf 'create libpackpng.a\naddmod packpng_lib.o packjpg_lib.o aricoder_lib.o bitops_lib.o\naddlib $(KANZI_DIR)/build/libkanzi.a\naddlib $(PREFLATE_LIB)\nsave\nend\n' | ar -M
	$(CXX) -shared -o libpackpng.so packpng_lib.o packjpg_lib.o aricoder_lib.o bitops_lib.o \
	    $(KANZI_DIR)/build/libkanzi.a $(PREFLATE_LIB) -lzstd -llzma -lz -lpthread -ldl -lm
	-strip libpackpng.so
	@echo "built libpackpng.a + libpackpng.so + packpng.h (packJPG symbols isolated, ppng_pjg_ prefix)"

# libpackPNG for Windows (mingw): static .a + DLL (+ import lib via packpng.def).
# The .a also bundles the win7compat shim so any consumer gets Windows 7
# compatibility "for free" — it's inert (never referenced) on Windows 8+.
lib-win: $(SRC) packpng.h packpng.def
	$(MINGW_CXX) $(MINGW_FLAGS) -DBUILD_LIB -I$(PJG_DIR) -c $(PJG_DIR)/packjpg.cpp -o packjpg_win.o
	$(MINGW_CXX) $(MINGW_FLAGS) -c $(PJG_DIR)/aricoder.cpp -o aricoder_win.o
	$(MINGW_CXX) $(MINGW_FLAGS) -c $(PJG_DIR)/bitops.cpp   -o bitops_win.o
	$(MINGW_CXX) $(MINGW_FLAGS) -c $(WIN7COMPAT_SRC) -o win7compat_win.o
	$(MINGW_CXX) $(MINGW_FLAGS) -DBUILD_LIB -DLZMA_API_STATIC -DUSE_KANZI -DUSE_ZSTD -DUSE_PACKJPG -DUSE_PREFLATE \
	    -I$(PJG_DIR) $(INC_KANZI) -I$(MINGW_DEPS)/include -c $(SRC) -o packpng_win.o
	./isolate_pjg_symbols.sh x86_64-w64-mingw32-nm x86_64-w64-mingw32-objcopy \
	    packjpg_win.o aricoder_win.o bitops_win.o -- \
	    packjpg_win.o aricoder_win.o bitops_win.o packpng_win.o
	rm -f libpackpng-win.a
	printf 'create libpackpng-win.a\naddmod packpng_win.o packjpg_win.o aricoder_win.o bitops_win.o win7compat_win.o\naddlib $(MINGW_KANZI)\naddlib $(PREFLATE_LIB_WIN)\nsave\nend\n' | x86_64-w64-mingw32-ar -M
	$(MINGW_CXX) -shared -static -static-libgcc -static-libstdc++ -o packpng.dll \
	    packpng_win.o packjpg_win.o aricoder_win.o bitops_win.o win7compat_win.o \
	    $(MINGW_KANZI) $(PREFLATE_LIB_WIN) -L$(MINGW_DEPS)/lib -lzstd -llzma -lz \
	    -lws2_32 -luserenv -lbcrypt -lntdll -Wl,--out-implib,libpackpng.dll.a packpng.def
	-x86_64-w64-mingw32-strip packpng.dll
	@echo "built libpackpng-win.a + packpng.dll + libpackpng.dll.a + packpng.h (packJPG symbols isolated)"

# Same as lib-win, targeting 32-bit Windows (i686). Reuses packpng.def
# unchanged — same C API, only the target architecture differs.
# --allow-multiple-definition: preflate-rs's i686 import stubs for the
# win7compat-shimmed symbols define the SAME plain names we do (that's the
# whole point — see win7compat/synch_shim.c) which ld otherwise treats as a
# hard error. win7compat_win_x86.o is listed before the preflate .a below,
# so ours wins. Only needed on i686 — x86_64 doesn't hit this.
lib-win-x86: $(SRC) packpng.h packpng.def
	$(I686_CXX) $(MINGW_FLAGS) -DBUILD_LIB -I$(PJG_DIR) -c $(PJG_DIR)/packjpg.cpp -o packjpg_win_x86.o
	$(I686_CXX) $(MINGW_FLAGS) -c $(PJG_DIR)/aricoder.cpp -o aricoder_win_x86.o
	$(I686_CXX) $(MINGW_FLAGS) -c $(PJG_DIR)/bitops.cpp   -o bitops_win_x86.o
	$(I686_CXX) $(MINGW_FLAGS) -c $(WIN7COMPAT_SRC) -o win7compat_win_x86.o
	$(I686_CXX) $(MINGW_FLAGS) -DBUILD_LIB -DLZMA_API_STATIC -DUSE_KANZI -DUSE_ZSTD -DUSE_PACKJPG -DUSE_PREFLATE \
	    -I$(PJG_DIR) $(INC_KANZI) -I$(MINGW_DEPS_X86)/include -c $(SRC) -o packpng_win_x86.o
	./isolate_pjg_symbols.sh i686-w64-mingw32-nm i686-w64-mingw32-objcopy \
	    packjpg_win_x86.o aricoder_win_x86.o bitops_win_x86.o -- \
	    packjpg_win_x86.o aricoder_win_x86.o bitops_win_x86.o packpng_win_x86.o
	rm -f libpackpng-win-x86.a
	printf 'create libpackpng-win-x86.a\naddmod packpng_win_x86.o packjpg_win_x86.o aricoder_win_x86.o bitops_win_x86.o win7compat_win_x86.o\naddlib $(I686_KANZI)\naddlib $(PREFLATE_LIB_WIN_X86)\nsave\nend\n' | i686-w64-mingw32-ar -M
	$(I686_CXX) -shared -static -static-libgcc -static-libstdc++ -o packpng-x86.dll \
	    packpng_win_x86.o packjpg_win_x86.o aricoder_win_x86.o bitops_win_x86.o win7compat_win_x86.o \
	    $(I686_KANZI) $(PREFLATE_LIB_WIN_X86) -L$(MINGW_DEPS_X86)/lib -lzstd -llzma -lz \
	    -lws2_32 -luserenv -lbcrypt -lntdll -Wl,--out-implib,libpackpng-x86.dll.a packpng.def \
	    -Wl,--allow-multiple-definition
	-i686-w64-mingw32-strip packpng-x86.dll
	@echo "built libpackpng-win-x86.a + packpng-x86.dll + libpackpng-x86.dll.a + packpng.h (packJPG symbols isolated)"

# Experimental TNCP backend (opt-in -tncp). Builds the TNCP Rust staticlib first.
# Separate target (not in `all`) — it links an extra 21 MB staticlib and the
# backend does not beat the TCIP default; it is an experiment / archival corner.
tncp: $(SRC)
	cd $(TNCP_DIR) && cargo build --release
	$(CXX) $(CXXFLAGS) -DBUILD_LIB -I$(PJG_DIR) -c $(PJG_DIR)/packjpg.cpp -o packjpg_lib.o
	$(CXX) $(CXXFLAGS) -c $(PJG_DIR)/aricoder.cpp -o aricoder_lib.o
	$(CXX) $(CXXFLAGS) -c $(PJG_DIR)/bitops.cpp   -o bitops_lib.o
	$(CXX) $(CXXFLAGS) -static -DUSE_KANZI -DUSE_ZSTD -DUSE_PACKJPG -DUSE_PREFLATE -DUSE_TNCP -I$(PJG_DIR) $(INC_KANZI) \
	    -o $(TARGET) $(SRC) packjpg_lib.o aricoder_lib.o bitops_lib.o \
	    -lzstd -llzma -lz $(KANZI_DIR)/build/libkanzi.a $(PREFLATE_LIB) $(TNCP_LIB) -lpthread $(PREFLATE_RT)

# (Re)build the preflate-rs static libs (Linux + windows-gnu, both arches)
# from PREFLATE_SRC, then strip + copy into vendor/preflate-rs/lib/. Run once
# before `make`/`static`/`win-full`/`win-x86`. Needs: cargo, `rustup target
# add x86_64-pc-windows-gnu i686-pc-windows-gnu`, and the FFI patch
# (vendor/preflate-rs/src/ffi_oneshot.rs added to the dll crate, crate-type
# "staticlib"). No rustc pinning needed — see vendor/win7compat/BUILD.md for
# why a modern rustc is fine despite Windows 7 support.
preflate-libs:
	cd $(PREFLATE_SRC) && cargo build --release -p preflate_rs_0_7
	cd $(PREFLATE_SRC) && cargo build --release --target x86_64-pc-windows-gnu -p preflate_rs_0_7
	cd $(PREFLATE_SRC) && cargo build --release --target i686-pc-windows-gnu -p preflate_rs_0_7
	mkdir -p $(PREFLATE_DIR)/lib/linux $(PREFLATE_DIR)/lib/win $(PREFLATE_DIR)/lib/win-x86
	cp $(PREFLATE_SRC)/target/release/libpreflate_rs_0_7.a $(PREFLATE_DIR)/lib/linux/
	cp $(PREFLATE_SRC)/target/x86_64-pc-windows-gnu/release/libpreflate_rs_0_7.a $(PREFLATE_DIR)/lib/win/
	cp $(PREFLATE_SRC)/target/i686-pc-windows-gnu/release/libpreflate_rs_0_7.a $(PREFLATE_DIR)/lib/win-x86/
	strip --strip-debug $(PREFLATE_DIR)/lib/linux/libpreflate_rs_0_7.a || true

asan: $(SRC)
	$(CXX) $(CXXFLAGS) -fsanitize=address,undefined -g -o $(TARGET)_asan $^ $(LIBS)

win: $(SRC)
	$(MINGW_CXX) $(MINGW_FLAGS) $(MINGW_INC) -o $(WIN_TARGET) $^ $(MINGW_LIBS)

# Full-featured Windows build with tovyCIP (kanzi + zstd + packJPG). Statically
# linked — verify with: x86_64-w64-mingw32-objdump -x $(WIN_FULL_TARGET) | grep -i '\.dll'
# (expect KERNEL32/msvcrt/ntdll/USERENV/WS2_32/bcrypt — all present since
# Windows Vista). Verified byte-exact round-trip on Windows 10 AND Windows 7
# SP1 (17/17 real PNGs, -th0 multithreaded, -ver), bit-identical .ppg output
# to the Linux build. The vendor/win7compat shim (linked in below) is what
# makes Windows 7 work — see its BUILD.md.
win-full: $(SRC)
	$(MINGW_CXX) $(MINGW_FLAGS) -DBUILD_LIB -I$(PJG_DIR) -c $(PJG_DIR)/packjpg.cpp -o packjpg_win.o
	$(MINGW_CXX) $(MINGW_FLAGS) -c $(PJG_DIR)/aricoder.cpp -o aricoder_win.o
	$(MINGW_CXX) $(MINGW_FLAGS) -c $(PJG_DIR)/bitops.cpp   -o bitops_win.o
	$(MINGW_CXX) $(MINGW_FLAGS) -c $(WIN7COMPAT_SRC) -o win7compat_win.o
	$(MINGW_CXX) $(MINGW_FLAGS) -static -static-libgcc -static-libstdc++ \
	    -DLZMA_API_STATIC -DUSE_KANZI -DUSE_ZSTD -DUSE_PACKJPG -DUSE_PREFLATE \
	    -I$(PJG_DIR) $(INC_KANZI) -I$(MINGW_DEPS)/include \
	    -o $(WIN_FULL_TARGET) $(SRC) packjpg_win.o aricoder_win.o bitops_win.o win7compat_win.o \
	    -L$(MINGW_DEPS)/lib -lzstd -llzma -lz $(MINGW_KANZI) $(PREFLATE_LIB_WIN) -lws2_32 $(PREFLATE_RT_WIN)

# Same as win-full, targeting 32-bit Windows (i686) — for Windows 7 x86 and
# any other 32-bit Windows. Verify: i686-w64-mingw32-objdump -x
# $(WIN_X86_TARGET) | grep -i '\.dll' (expect the same 6 Win7-safe DLLs as
# win-full). Verified byte-exact round-trip on Windows 7 SP1 the same way.
# --allow-multiple-definition: see the comment on lib-win-x86 above — same
# reason, same fix, only needed on i686.
win-x86: $(SRC)
	$(I686_CXX) $(MINGW_FLAGS) -DBUILD_LIB -I$(PJG_DIR) -c $(PJG_DIR)/packjpg.cpp -o packjpg_win_x86.o
	$(I686_CXX) $(MINGW_FLAGS) -c $(PJG_DIR)/aricoder.cpp -o aricoder_win_x86.o
	$(I686_CXX) $(MINGW_FLAGS) -c $(PJG_DIR)/bitops.cpp   -o bitops_win_x86.o
	$(I686_CXX) $(MINGW_FLAGS) -c $(WIN7COMPAT_SRC) -o win7compat_win_x86.o
	$(I686_CXX) $(MINGW_FLAGS) -static -static-libgcc -static-libstdc++ \
	    -DLZMA_API_STATIC -DUSE_KANZI -DUSE_ZSTD -DUSE_PACKJPG -DUSE_PREFLATE \
	    -I$(PJG_DIR) $(INC_KANZI) -I$(MINGW_DEPS_X86)/include \
	    -o $(WIN_X86_TARGET) $(SRC) packjpg_win_x86.o aricoder_win_x86.o bitops_win_x86.o win7compat_win_x86.o \
	    -L$(MINGW_DEPS_X86)/lib -lzstd -llzma -lz $(I686_KANZI) $(PREFLATE_LIB_WIN_X86) -lws2_32 $(PREFLATE_RT_WIN) \
	    -Wl,--allow-multiple-definition

clean:
	rm -f $(TARGET) $(TARGET)_asan $(WIN_TARGET) $(WIN_FULL_TARGET) *.o
