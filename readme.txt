Kansi - draws on the Nokia 9500's cover display (Series 80 v2.0)
UID3 0x01000A27, app name "Kansi".

*** WARNING ***
KANSI REBOOTS THE NOKIA 9500 THE MOMENT IT STARTS. Don't install it on a phone
you need, and save anything open before you try it. The reboot comes from
OpenChannel() at the end of CKansiAppUi::ConstructL() in Kansi.cpp: take that
call out before you build on this code. See FIRST RUN below. It is published
as a starting point, not as an app to install.

THE API
The cover display has no public API. The cover UI is a separate system ("CUI")
with its own window server, Z:\System\Programs\CUIWS.DLL, which loads the cover
apps (z:\system\CuiApps\coverui\coverui.dll, cuinotes.dll) and pushes their
frames to the display through a kernel driver: logical device "CuiLcd"
(CUILCD.LDD) with physical device "CuiLcdPdd". Worked out on 2026-11-10 by
disassembling the S80 v2.0 SDK emulator's copies of these
(epoc32\release\wins\udeb\CUILCD.LDD, CUILCDPDD.PDD, z\system\programs\CUIWS.DLL).
The emulator can't show the cover: its PDD needs cuiemu.dll, which the SDK
doesn't ship.

CuiLcd.h is the channel class (RCuiLcdChannel : RBusLogicalChannel). Opening it
needs only EUSER: DoCreate("CuiLcd", TVersion(0,0,0), NULL, KNullUnit, NULL, NULL).
  request 0       power the channel on/off (a1 = TBool). Completes when done.
  control 0/2/4/6 get power / display / power save / display mode (a1 = TInt*)
  control 1       display on/off          (off again after every power on)
  control 3       power save on/off
  control 5       display mode: EColor4K (default), EColor64K or EColor256
  control 7       palette entry (a1 = index, a2 = TRgb::Value()), for EColor256
  sv-control 8    clear to white
  sv-control 9    blit (TBlit: mode, source x/y/w/h, data address, bytes per
                  line, destination x/y) - CUIWS blits from CFbsBitmap::DataAddress()
  control 10      flush (empty in the emulator; CUIWS calls it before the first
                  frame after the display comes on)
  control 12      driver test patterns 0-4
The controller is 130x130 pixels; the glass is said to show 128x128.
Every channel keeps its own power/display state, so a new channel must be
powered on before anything else works (else KErrNotReady, -18).

WHAT KANSI DOES
On start it opens its own channel next to the cover UI's, powers it on, sends a
4K test card, turns the display on, and times 20 full-frame blits. Every step's
return code goes on the screen and to D:\Kansi\kansi.txt (C:\Kansi\ if there is
no card). Then:

  Kuutio (space)  spinning cube on/off; frame rate, draw and blit times on
                  the bottom line every 2 s
  Testikuva (T)   4K test card: colour bars, 16-step grey/red/green/blue ramps,
                  and rows/columns 0,1,2 from every edge in red, green, blue
  Irrota (O)      close the channel / open it again
  Sulje (Esc)     exit
  M               64K test card (32/64/32/32 steps: smoother than the 4K card's
                  ramps if the glass really shows 16-bit colour)
  1-5             the driver's own test patterns 0-4
  C               clear (white)
  D / S / P       display, power save, channel power on/off
  B               blit timing again
  I               channel state

The cube's faces are dice. Put up to six pictures in D:\Kansi\kansi.mbm (or
C:\Kansi\) to use them instead, one per face (the first one for all if there is
only one); a centred square of each is scaled to 64x64, e.g.
  bmconv /c16 kansi.mbm face1.bmp face2.bmp

FIRST RUN (2026-11-10, Nokia 9500)
The phone rebooted. kansi.txt ended at "LoadLogicalDevice(CuiLcd): -11" (normal):
the next line, "Kanavan avaus", never got written, although the log is flushed
after every line. So the reboot comes from Kansi's own DoCreate. Creating a
channel makes the kernel create a new PDD object, the cover UI already has one,
and the phone's PDD doesn't survive a second. The emulator's PDD would only
return an error; on the phone the whole kernel goes down.

So none of the test card, timing or cube questions could be answered. The
channel can only be opened where the cover UI's window server isn't running.
The cover's own apps don't open the driver: they draw through that window
server. That route is not worked out here.

FILES
  CuiLcd.h          RCuiLcdChannel - the driver's interface (EUSER only)
  Cube.h/.cpp       cube renderer and test cards (EUSER only)
  Kansi.cpp         log view, channel handling, app
  tools\cubetest.sh renders Cube.cpp's frames on the PC (host GCC) into
                    tools\out\sheet.png and checks it never draws outside the frame

BUILD (on the Win2000 VM, with the Series 80 v2.0 SDK)
  bldmake bldfiles
  abld build armi urel
  makesis Kansi.pkg
