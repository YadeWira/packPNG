# Installing

Download from the [latest release](https://github.com/YadeWira/packPNG/releases/latest):

| File | For |
|---|---|
| `packPNG_linux_x64` | Linux x86-64, fully static (`ldd` finds no libraries) |
| `packPNG_win_x64.exe` | Windows 7 SP1+, 64 bit |
| `packPNG_win_x86.exe` | Windows 7 SP1+, 32 bit |
| `.deb` | Debian/Ubuntu x86-64, attached to each release (also served by the shared pack-apt repository) |

Check the install with `packPNG --version`, then try `packPNG a -ver some.png`.

The Windows `.exe`s are mingw-w64 cross-compiled, statically linked and **not Authenticode-signed**. Some antivirus
programs flag them by heuristic (for example `Trojan:Win32/Wacatac`): a false positive. Verify on
[VirusTotal](https://www.virustotal.com/), build from source, or submit the file to
[Microsoft's portal](https://www.microsoft.com/en-us/wdsi/filesubmission) if Defender quarantines it.
