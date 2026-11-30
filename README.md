# Kansi9500

An experiment in drawing on the **Nokia 9500 Communicator's cover display** (the small outer screen) from a native Series 80 v2.0 app. "Kansi" is Finnish for "cover".

> [!WARNING]
> **Kansi reboots the Nokia 9500 as soon as you start it.** That's how the code is now, and it's kept that way on purpose, as a record of what happened. Don't install it on a phone you need, and save anything open before you try it.
>
> The reboot comes from the one call that opens the cover driver, `OpenChannel()` at the end of `CKansiAppUi::ConstructL()` in `Kansi.cpp`. Take that call out before you build on this code. The reason is under [What happened on the phone](#what-happened-on-the-phone).

![Kansi's cube and test cards, rendered on a PC by tools/cubetest.sh](tools/out/sheet.png)

## What's here

- **`CuiLcd.h`**: `RCuiLcdChannel`, the user side of `CUILCD.LDD`, the cover display's kernel driver. It isn't in any SDK header. It was worked out from the Series 80 v2.0 SDK emulator's binaries (`CUILCD.LDD`, `CUILCDPDD.PDD` and the cover UI's window server `CUIWS.DLL`), not from Nokia documentation. It covers power, display on/off, power save, display mode (4K, 64K, 256 with palette), clear, blit, flush and the driver's test patterns. The controller is 130x130 pixels. Only EUSER is needed.
- **`Cube.cpp` / `Cube.h`**: a small software renderer for a 130x130 EColor4K frame. It draws a spinning, shaded, texture-mapped cube (dice faces, or your own pictures from `kansi.mbm`) and two test cards with colour bars, ramps and edge marks. It uses EUSER only and builds on a PC too.
- **`Kansi.cpp`**: the app. It logs every return code to the screen and to `D:\Kansi\kansi.txt`, flushing after each line, which is what showed where the phone went down. It drives the channel, shows the test cards, times blits and runs the cube.
- **`tools/cubetest.sh`**: builds `Cube.cpp` with a host GCC, renders the frames above into `tools/out/sheet.png`, and checks that the renderer never writes outside the frame.

`readme.txt` has the full driver notes and the key list.

## What happened on the phone

On a real 9500, Kansi opens its own channel to the cover driver next to the one the cover UI already holds. On the first run, on 10 November 2026, the phone rebooted at that call.

For every channel, the kernel creates a new object for the driver's hardware part. The phone's hardware part doesn't survive a second one. The emulator's version would only return an error, but on the phone the whole kernel goes down. So the driver interface in `CuiLcd.h` is still untested on real hardware. It can only be used where the cover UI's window server isn't running.

The cover's own apps (the clock, notes) don't open the driver. They draw through the cover UI's window server. That route isn't worked out in this project. If you know how it's done, or you have code that draws on the 9300/9500 cover, please open an issue.

## Building

You need the Series 80 v2.0 SDK (Symbian OS 7.0s). On the build machine, in this folder:

```
bldmake bldfiles
abld build armi urel
makesis Kansi.pkg
```

`Kansi.pkg` is UTF-16LE with a BOM, as makesis wants it. Edit `Kansi.pkg.txt` and regenerate it with the command at the top of that file.

`tools/cubetest.sh` expects a MinGW g++ at a path from the author's setup. Change `GXX` in the script to your own g++.

## Credits and licence

The code was written by Claude (Anthropic's AI) for Sami Vuori, who built it and ran it on a 9500. UID3 0x01000A27 is from Sami's own UID range: change it if you build something of your own on top of this.

MIT licence, see `LICENSE.txt`. Nokia, Series 80 and Symbian are trademarks of their owners. This project isn't affiliated with them.
