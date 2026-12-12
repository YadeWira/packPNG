# FAQ

**Is it lossless?** Yes: `x` restores the original file byte for byte (same SHA-256). The only exception is the
opt-in `-d`, which strips text/time chunks.

**Do different versions read each other's files?** Every `2.0x` release decodes any other `2.0x`'s output. The
decoder also reads older `.ppg`/`.ppgs`, but files from before the v2 magic scheme (v1.x solid backends) are not
decodable by 2.0 for the `TCIP` magic.

**Can a viewer open a `.ppg`?** No. It is a storage format; run `packPNG x` first.

**Is it cross-platform?** Yes. A `.ppg` made on Linux restores the same PNG on Windows and the other way round
(the `TMCP` output is not bit-identical across platforms, but the recovered PNG is).

**What about damaged files?** The decoder rejects corrupt or truncated `.ppg` with exit code 1. It cannot repair them
and the format has no checksum; see [Safety and robustness](Safety-and-robustness).

**Threads?** `-th0` uses all cores across files; `-sfth` parallelizes the brute-force inside one file.

**Which backend should I use?** The default. `-fast` if you need speed over size; `-preflate-max` is only for
archival edge cases.

**Is there a successor?** Yes, [PPA](https://github.com/YadeWira/PPA). This repository only gets bug and security fixes.

**How do I report a bug?** See [Reporting bugs](Reporting-bugs).
