# win7compat

A tiny, self-contained C shim (`synch_shim.c`) that makes packPNG's Windows
binaries start on Windows 7. No source to fetch, no build step beyond
compiling the one file with the same mingw compiler used for the rest of the
Windows build — it's linked in alongside `packjpg_win.o`/etc.

## Why this exists

`preflate-rs` (`../preflate-rs/`) is a Rust staticlib. Rust's std, starting
around rustc 1.78, hard-imports a few Windows 8+-only functions on the
`*-pc-windows-gnu` targets. Any binary linking it fails to start on Windows 7
with `STATUS_ENTRYPOINT_NOT_FOUND` (0xC0000139) — confirmed by testing the
v2.0a Windows release on a real Windows 7 SP1 VM. See the comment at the top
of `synch_shim.c` for the exact 4 missing imports and how each is emulated.

Rejected alternative: pinning an old rustc (pre-1.78) to sidestep the std
change. Doesn't work — the vendored preflate-rs (Microsoft's crate, pulled
from upstream) declares `edition = "2024"` and `rust-version = "1.89"` at the
workspace level, so no rustc old enough to predate the Windows 7 break can
even parse the manifest. The shim avoids the conflict entirely: keep the
modern rustc, provide the 4 missing Win32 entry points ourselves.

## How the 4 missing imports were found

Not guessed — measured. Method, reusable if a future Rust/toolchain bump
introduces a new one:

1. Build the target binary normally (modern rustc, no shim).
2. `objdump -x <exe> | grep -i '\.dll'` — list every imported DLL.
3. Copy the binary to a real (or VM) Windows 7 machine, run it, capture the
   exit code precisely (a single `cmd` line with `&` does NOT work — `%var%`
   expands at parse time, before earlier commands on the same line execute;
   use a two-line `.bat` file instead). `-1073741511` is
   `STATUS_ENTRYPOINT_NOT_FOUND` (0xC0000139) — an import DLL loaded but a
   specific export it needs isn't there. The Windows Application event log
   does **not** get an entry for this (it's a loader failure before the
   process is considered "running"), so don't bother checking it.
4. Extract every (DLL, symbol) pair from the import table (`objdump -x`) and
   compile a tiny probe (`LoadLibraryA` + `GetProcAddress` per pair, print
   `MISSING <dll> <symbol>` on failure) — cross-compiled and run **on the
   Windows 7 machine itself**. This is the reliable way to find the exact
   culprit(s); guessing from memory of "which Win32 API shipped in which
   Windows version" is error-prone and was wrong more than once while
   building this shim.
5. Add a definition for each `MISSING` symbol to `synch_shim.c`, rebuild,
   relink, re-run the probe/binary. Repeat until the real binary exits 0 and
   the probe reports nothing missing (took 4 rounds: the `WaitOnAddress`
   trio, then `ProcessPrng`, then `GetSystemTimePreciseAsFileTime`, then
   `GetHostNameW` — each only became visible after fixing the one before it
   let the loader continue past it).
6. Round-trip a real PNG corpus on the Windows 7 machine with `-th0` (forces
   real multi-threaded contention through the `WaitOnAddress` emulation) and
   `-ver`, and diff SHA-256 against the Linux-produced output.

## Linking

The compiled object must be placed on the link line so the linker resolves
`WaitOnAddress`/`ProcessPrng`/etc. from it directly, before it would otherwise
need to reach for the (missing-on-Win7) DLL import. In practice this "just
works" with mingw's default link order as long as the object is passed
alongside the other `.o`/`.a` inputs — GNU `ld` resolves undefined symbols
from whatever object/archive provides them, wherever it appears on the
command line; there's no special ordering requirement beyond "before the
final link", unlike e.g. `ar -M` archive ordering. See `Makefile` targets
`win-full`/`win-x86`/`lib-win`/`lib-win-x86`.

Applies equally to i686 and x86_64 — same source file, no arch-specific code
(SRWLOCK/CONDITION_VARIABLE/BCryptGenRandom/GetSystemTimeAsFileTime/
gethostname are all portable Win32 API, present on both since Vista).
