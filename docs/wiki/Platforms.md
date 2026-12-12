# Platforms

Linux x86-64 · Windows x86-64 · Windows x86 (32-bit), Windows 7 SP1 and up.

The Windows `.exe`s are **mingw-w64 cross-compiled, statically linked** binaries
without Authenticode signing. Some AVs may flag them as a generic heuristic
(e.g. `Trojan:Win32/Wacatac`) — **false positive**. Verify on
[VirusTotal](https://www.virustotal.com/) or build from source. If Defender
quarantines one, submit as false positive at
[Microsoft's portal](https://www.microsoft.com/en-us/wdsi/filesubmission).

> **Windows 7 note:** a modern Rust toolchain (used for the preflate backend)
> hard-imports a couple of Windows 8+-only functions by default, which would
> otherwise make packPNG fail to even start on Windows 7. Both the x86-64 and
> x86 Windows binaries include a small compatibility shim
> (`source/vendor/win7compat/`) that resolves this at link time — no extra
> runtime, no DLL to ship alongside the `.exe`. Verified byte-exact on a real
> Windows 7 SP1 install (both backends, both architectures).

There is no CI workflow in this repository beyond the one that builds the `.deb` after a release is published.
