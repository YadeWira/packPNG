/* Windows 7 compatibility shim.
 *
 * Rust's std (rustc >= ~1.78) hard-imports a handful of Windows 8+-only
 * functions on the *-pc-windows-gnu targets. preflate-rs (a Rust staticlib,
 * see ../preflate-rs/) pulls these in unconditionally, so any packPNG binary
 * that links it fails to even start on Windows 7 with
 * STATUS_ENTRYPOINT_NOT_FOUND (0xC0000139) — found empirically by testing the
 * v2.0a Windows release on a real Windows 7 SP1 VM (see CONEXION-IA-W7.md).
 *
 * Fix: provide our own definitions of the missing functions, compiled into
 * every Windows build (x86_64 and i686) and linked *before* the system
 * import libraries. The linker resolves the symbol locally instead of
 * generating a PE import-table entry for it, so the resulting binary never
 * references the missing DLL/export at all — no separate shim DLL to ship,
 * no pinned-old-rustc toolchain to maintain.
 *
 * Verified byte-exact (17/17 real PNGs, -th0 multithreaded, -ver round-trip)
 * on Windows 7 SP1 x64 build 6.1.7601.17514.
 *
 * On i686 there's a second wrinkle: WINAPI/WSAAPI expand to __stdcall, and
 * GNU tools decorate __stdcall symbols as `_Name@N` (encodes the argument
 * bytes) — but the PE import table (and the linker's undefined-reference
 * lookup for it) always uses the plain, undecorated name. Without a fix, the
 * linker happily "resolves" our _WaitOnAddress@16 as an unrelated symbol and
 * still emits the DLL import for plain "WaitOnAddress", defeating the whole
 * point. Fixed with GCC's asm-label extension (see the forward declarations
 * below): `asm("Name")` pins the emitted symbol to the exact string,
 * bypassing stdcall decoration entirely. Harmless no-op on x86_64 (no
 * decoration to begin with, so the name is already what we ask for).
 *
 * The 4 missing imports, found by testing every symbol in the link with
 * GetProcAddress on the actual Windows 7 VM (see BUILD.md):
 *   - WaitOnAddress / WakeByAddressSingle / WakeByAddressAll
 *       api-ms-win-core-synch-l1-2-0.dll, Windows 8+.
 *       Used by Rust std's Mutex/Condvar. Emulated with a coarse-grained
 *       global SRWLOCK + CONDITION_VARIABLE (both Vista+, no init call
 *       needed thanks to the static *_INIT initializers). Correct under
 *       concurrent wait/wake because both sides serialize through the same
 *       lock — see the reasoning in the function comments below.
 *   - ProcessPrng
 *       bcryptprimitives.dll, only exported starting some Windows 10
 *       revision — Windows 7's copy only has BCryptGenRandom. Used by Rust
 *       std as its primary RNG source. Delegated to BCryptGenRandom via
 *       bcrypt.dll (Vista+).
 *   - GetSystemTimePreciseAsFileTime
 *       KERNEL32.dll, Windows 8+. Delegated to the classic
 *       GetSystemTimeAsFileTime (lower resolution, ~15ms vs sub-microsecond
 *       — irrelevant for our use, just timekeeping).
 *   - GetHostNameW
 *       WS2_32.dll — the Unicode variant isn't in Windows 7's Winsock.
 *       Implemented via the classic ANSI gethostname() + MultiByteToWideChar.
 */

#include <winsock2.h>
#include <windows.h>
#include <bcrypt.h>

#ifndef BCRYPT_USE_SYSTEM_PREFERRED_RNG
#define BCRYPT_USE_SYSTEM_PREFERRED_RNG 0x00000002
#endif

/* This file is C, but the Makefile compiles it with the project's g++ (same
 * compiler as everything else, simplest build rule) — which compiles .c as
 * C++ and name-mangles anything not already declared extern "C" by a system
 * header. windows.h/winsock2.h wrap their own declarations in extern "C",
 * so WaitOnAddress/GetHostNameW/etc. inherit it automatically by matching a
 * prior declaration — but ProcessPrng is an undocumented API with no public
 * header declaration, so it wouldn't. Force it explicitly, for every
 * function here, so linkage is correct under gcc OR g++ either way. */
#ifdef __cplusplus
extern "C" {
#endif

/* Forward declarations pinning the exact linker symbol name (see the
 * i686/__stdcall note above) — must come before each definition.
 *
 * Not all 6 symbols are referenced the same way even within the SAME
 * preflate-rs .a: WaitOnAddress/WakeByAddress{Single,All}/ProcessPrng are
 * referenced plain-undecorated on every arch (confirmed via `nm -u` on the
 * .a: `U __imp_WaitOnAddress`, no stdcall decoration even on i686 — some
 * Rust FFI binding paths deliberately generate "raw-dylib" style
 * undecorated names regardless of arch). GetSystemTimePreciseAsFileTime and
 * GetHostNameW go through a DIFFERENT binding path that, on i686, DOES use
 * the classic stdcall-decorated name — confirmed the same way:
 * `nm -u libpreflate_rs_0_7.a` shows `U _GetHostNameW@8`, not the plain
 * name. Provide whichever one is actually referenced, per arch. */
BOOL WINAPI WaitOnAddress(volatile VOID *Address, PVOID CompareAddress, SIZE_T AddressSize, DWORD dwMilliseconds) asm("WaitOnAddress");
VOID WINAPI WakeByAddressSingle(PVOID Address) asm("WakeByAddressSingle");
VOID WINAPI WakeByAddressAll(PVOID Address) asm("WakeByAddressAll");
BOOL WINAPI ProcessPrng(PBYTE pbData, SIZE_T cbData) asm("ProcessPrng");
#if defined(__i386__)
VOID WINAPI GetSystemTimePreciseAsFileTime(LPFILETIME lpSystemTimeAsFileTime) asm("_GetSystemTimePreciseAsFileTime@4");
INT WSAAPI GetHostNameW(PWSTR name, int namelen) asm("_GetHostNameW@8");
#else
VOID WINAPI GetSystemTimePreciseAsFileTime(LPFILETIME lpSystemTimeAsFileTime) asm("GetSystemTimePreciseAsFileTime");
INT WSAAPI GetHostNameW(PWSTR name, int namelen) asm("GetHostNameW");
#endif

/* ── WaitOnAddress family ──────────────────────────────────────────────
 * Single global lock+condvar (not per-address) — simple, always correct,
 * plenty fast for this project's thread counts (worker pools sized to
 * hardware_concurrency, not thousands of contending addresses).
 *
 * Race-freedom: WaitOnAddress holds g_lock across "check value" through
 * "atomically release lock + start waiting" (that's what
 * SleepConditionVariableSRW does). WakeByAddress{Single,All} also take
 * g_lock before signaling. So a waiter is always either (a) already past
 * its check (sees the new value, returns immediately — no wake needed) or
 * (b) already fully registered as waiting by the time a wake can run,
 * because the waker's Acquire can't succeed until the waiter has released
 * the lock, which only happens once it's safely parked on the condvar.
 * No lost-wakeup window either way.
 */
static SRWLOCK g_lock = SRWLOCK_INIT;
static CONDITION_VARIABLE g_cv = CONDITION_VARIABLE_INIT;

static BOOL addr_matches(const volatile VOID *Address, const VOID *CompareAddress, SIZE_T AddressSize) {
    switch (AddressSize) {
    case 1: return *(const volatile unsigned char     *)Address == *(const unsigned char     *)CompareAddress;
    case 2: return *(const volatile unsigned short    *)Address == *(const unsigned short    *)CompareAddress;
    case 4: return *(const volatile unsigned int      *)Address == *(const unsigned int      *)CompareAddress;
    case 8: return *(const volatile unsigned long long*)Address == *(const unsigned long long*)CompareAddress;
    default: return TRUE;
    }
}

BOOL WINAPI WaitOnAddress(volatile VOID *Address, PVOID CompareAddress, SIZE_T AddressSize, DWORD dwMilliseconds) {
    ULONGLONG deadline = (dwMilliseconds == INFINITE) ? 0 : (GetTickCount64() + dwMilliseconds);
    AcquireSRWLockExclusive(&g_lock);
    for (;;) {
        if (!addr_matches(Address, CompareAddress, AddressSize)) {
            ReleaseSRWLockExclusive(&g_lock);
            return TRUE;
        }
        DWORD wait_ms = dwMilliseconds;
        if (dwMilliseconds != INFINITE) {
            ULONGLONG now = GetTickCount64();
            if (now >= deadline) { ReleaseSRWLockExclusive(&g_lock); SetLastError(ERROR_TIMEOUT); return FALSE; }
            wait_ms = (DWORD)(deadline - now);
        }
        if (!SleepConditionVariableSRW(&g_cv, &g_lock, wait_ms, 0)) {
            ReleaseSRWLockExclusive(&g_lock);
            SetLastError(ERROR_TIMEOUT);
            return FALSE;
        }
        /* woke (maybe spuriously) -> loop and recheck the address */
    }
}

VOID WINAPI WakeByAddressSingle(PVOID Address) {
    (void)Address;
    AcquireSRWLockExclusive(&g_lock);
    WakeConditionVariable(&g_cv);
    ReleaseSRWLockExclusive(&g_lock);
}

VOID WINAPI WakeByAddressAll(PVOID Address) {
    (void)Address;
    AcquireSRWLockExclusive(&g_lock);
    WakeAllConditionVariable(&g_cv);
    ReleaseSRWLockExclusive(&g_lock);
}

/* ── RNG ── */
BOOL WINAPI ProcessPrng(PBYTE pbData, SIZE_T cbData) {
    return BCryptGenRandom(NULL, pbData, (ULONG)cbData, BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0;
}

/* ── Time ── */
VOID WINAPI GetSystemTimePreciseAsFileTime(LPFILETIME lpSystemTimeAsFileTime) {
    GetSystemTimeAsFileTime(lpSystemTimeAsFileTime);
}

/* ── Winsock ── */
INT WSAAPI GetHostNameW(PWSTR name, int namelen) {
    char buf[256];
    if (gethostname(buf, sizeof(buf)) != 0) return SOCKET_ERROR;
    int n = MultiByteToWideChar(CP_ACP, 0, buf, -1, name, namelen);
    if (n == 0) { WSASetLastError(WSAEFAULT); return SOCKET_ERROR; }
    return 0;
}

/* ── __imp_* pointers ──────────────────────────────────────────────────
 * A direct call to the plain symbol above is enough for a caller that
 * references these the way Rust's raw-dylib-style FFI bindings do. But
 * __declspec(dllimport) callers (anything going through the normal
 * <windows.h> declaration, and — empirically, on i686 — Rust's own std too
 * for the WaitOnAddress family) instead load a function pointer through a
 * linker symbol named `__imp_<name>` and call *that* indirectly; providing
 * only the plain symbol leaves that pointer unresolved, so mingw's own
 * import library still gets pulled in to supply it — reintroducing the
 * exact DLL dependency we're trying to remove. Two different decorations
 * are needed depending on who generated the reference (found by compiling
 * a trivial caller of each and inspecting its undefined symbols — asm-name
 * guessing here would be a coin flip and was wrong at least once while
 * building this):
 *   - x86_64: always `__imp_<name>` (no decoration — there's no stdcall
 *     byte-count suffix on this ABI).
 *   - i686, Rust's raw-dylib-style bindings (WaitOnAddress family,
 *     ProcessPrng): `__imp_<name>` too — Rust generates its own import
 *     stubs and deliberately sidesteps classic stdcall decoration.
 *   - i686, normal mingw header callers (GetSystemTimePreciseAsFileTime,
 *     GetHostNameW): the classic `__imp__<name>@N` (extra underscore, plus
 *     the stdcall argument-byte-count suffix).
 * Harmless to define both forms unconditionally on every architecture —
 * an unreferenced data symbol costs a few bytes, nothing more.
 */
/* asm() renames here aren't about stdcall decoration (these are data
 * symbols, no calling convention involved) — they're because plain C
 * globals get an extra automatic leading underscore on i686 (the classic
 * 32-bit x86 C symbol convention; x86_64 dropped it). Without asm(), this
 * identifier would end up as `___imp_GetHostNameW` (3 underscores) on
 * i686, one more than what's actually referenced. */
void *__imp_WaitOnAddress asm("__imp_WaitOnAddress") = (void*)WaitOnAddress;
void *__imp_WakeByAddressSingle asm("__imp_WakeByAddressSingle") = (void*)WakeByAddressSingle;
void *__imp_WakeByAddressAll asm("__imp_WakeByAddressAll") = (void*)WakeByAddressAll;
void *__imp_ProcessPrng asm("__imp_ProcessPrng") = (void*)ProcessPrng;
void *__imp_GetSystemTimePreciseAsFileTime asm("__imp_GetSystemTimePreciseAsFileTime") = (void*)GetSystemTimePreciseAsFileTime;
void *__imp_GetHostNameW asm("__imp_GetHostNameW") = (void*)GetHostNameW;

/* i686-only classic stdcall-decorated forms (harmless to also define on
 * x86_64 under a different, unreferenced name — but keep them arch-gated
 * since "@N" argument-byte-counts are an x86-only concept). */
#if defined(__i386__)
void *__imp__GetSystemTimePreciseAsFileTime_at4 asm("__imp__GetSystemTimePreciseAsFileTime@4") = (void*)GetSystemTimePreciseAsFileTime;
void *__imp__GetHostNameW_at8 asm("__imp__GetHostNameW@8") = (void*)GetHostNameW;
#endif

#ifdef __cplusplus
}
#endif
