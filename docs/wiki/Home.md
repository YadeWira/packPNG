# packPNG

packPNG recompresses PNG, APNG, JNG and MNG files losslessly: a `.png` becomes a `.ppg` about 54 % smaller
(45.7 % of the original size on 17 real-world PNGs), and the `.ppg` restores the byte-identical original file
(same SHA-256).

```bash
packPNG a image.png     # image.ppg
packPNG x image.ppg     # the exact original again
```

> **Maintenance only.** This repository only receives maintenance updates (bug and security fixes). Its successor is
> [PPA](https://github.com/YadeWira/PPA), more robust and more secure; new development happens there.

Pages: [Installing](https://github.com/YadeWira/packPNG/wiki/Installing) · [Using packPNG](https://github.com/YadeWira/packPNG/wiki/Using-packPNG) · [What packPNG handles](https://github.com/YadeWira/packPNG/wiki/What-packPNG-handles) ·
[Benchmarks](https://github.com/YadeWira/packPNG/wiki/Benchmarks) · [Safety and robustness](https://github.com/YadeWira/packPNG/wiki/Safety-and-robustness) · [Reporting bugs](https://github.com/YadeWira/packPNG/wiki/Reporting-bugs) ·
[Library](https://github.com/YadeWira/packPNG/wiki/Library) · [Platforms](https://github.com/YadeWira/packPNG/wiki/Platforms) · [Building](https://github.com/YadeWira/packPNG/wiki/Building) · [Source layout](https://github.com/YadeWira/packPNG/wiki/Source-layout) ·
[How it works](https://github.com/YadeWira/packPNG/wiki/How-it-works) · [Releases](https://github.com/YadeWira/packPNG/wiki/Releases) · [FAQ](https://github.com/YadeWira/packPNG/wiki/FAQ)
