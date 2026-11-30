// CuiLcd.h
// RCuiLcdChannel - the user side of CUILCD.LDD, the Nokia 9500's cover display
// driver. It is in no SDK header. Worked out on 2026-11-10 by disassembling the
// Series 80 v2.0 SDK emulator's CUIWS.DLL (the cover UI's own window server,
// which drives the display through this channel), CUILCD.LDD and CUILCDPDD.PDD
// (epoc32\release\wins\udeb). Only EUSER is needed: no CUI*.DLL is linked.
//
// What the emulator binaries show:
// - The display controller is 130x130 pixels (CUIWS's screen rect is 0,0-130,130;
//   the phone's spec says 128x128 visible).
// - Pixels go in with a blit from a bitmap in EColor4K (the driver's default
//   mode), EColor64K, or EColor256 through the channel's 256-entry palette.
//   CUIWS blits straight from a CFbsBitmap's DataAddress(), with the heap locked.
// - Every channel has its own power, display and power-save state. A new channel
//   is off: the Set controls (except the palette), EClear, EBlit, EFlush and
//   ETestPattern return KErrNotReady (-18) until Power(ETrue) has completed.
// - Version must be 0.0.0. The LDD is loaded at boot by CUIWS, so
//   User::LoadLogicalDevice returns KErrAlreadyExists.
//
// On the phone (2026-11-10): opening a second channel next to CUIWS's REBOOTS the
// 9500. The kernel makes a new PDD object for every channel, and the hardware PDD
// doesn't survive a second one. So Open() is only safe where CUIWS isn't running.

#ifndef CUILCD_H
#define CUILCD_H

#include <e32std.h>

_LIT(KCuiLcdLdd, "CuiLcd");             // CUILCD.LDD; its PDD is "CuiLcdPdd"

const TInt KCuiLcdWidth = 130;
const TInt KCuiLcdHeight = 130;

class RCuiLcdChannel : public RBusLogicalChannel
    {
public:
    enum TControl
        {
        EGetPower = 0,          // a1: TInt*  <- this channel's power state
        ESetDisplay,            // a1: TBool  display on/off (off again after every power on)
        EGetDisplay,            // a1: TInt*
        ESetPowerSave,          // a1: TBool
        EGetPowerSave,          // a1: TInt*
        ESetDisplayMode,        // a1: EColor256, EColor64K or EColor4K, else KErrNotSupported
        EGetDisplayMode,        // a1: TInt*
        ESetPaletteEntry,       // a1: index 0-255, a2: TRgb::Value()
        EClear,                 // DoSvControl, no arguments: fills the display white
        EBlit,                  // DoSvControl, a1: TBlit*
        EFlush,                 // no arguments (empty in the emulator); CUIWS calls it
                                // before the first full frame after the display comes on
        EControl11,             // not used by CUIWS
        ETestPattern            // a1: 0/1 colour grids, 2 white, 3 black, 4 frame
        };

    // Blit parameters, 36 bytes, in the order CUIWS fills them
    struct TBlit
        {
        TInt iMode;             // TDisplayMode of the source data
        TInt iSrcX;             // top left of the source rectangle
        TInt iSrcY;
        TInt iWidth;            // size of the rectangle
        TInt iHeight;
        const TAny* iData;      // first source line (CFbsBitmap::DataAddress())
        TInt iStride;           // bytes per source line (CFbsBitmap::ScanLineLength())
        TInt iDstX;             // where the rectangle goes on the display
        TInt iDstY;
        };

public:
    inline TInt Open()
        { return DoCreate(KCuiLcdLdd, TVersion(0, 0, 0), NULL, KNullUnit, NULL, NULL); }
    // Request 0. Completes at once if the channel is already in that state.
    inline void Power(TRequestStatus& aStatus, TBool aOn)
        { DoRequest(0, aStatus, (TAny*)aOn); }
    // The emulator LDD's cancel is empty, so this may not complete the request
    inline void CancelPower()
        { DoCancel(1); }
    inline TInt Get(TControl aFunction, TInt& aValue)
        { return DoControl(aFunction, &aValue); }
    inline TInt Set(TControl aFunction, TInt aValue)
        { return DoControl(aFunction, (TAny*)aValue); }
    inline TInt SetPaletteEntry(TInt aIndex, TUint32 aRgbValue)
        { return DoControl(ESetPaletteEntry, (TAny*)aIndex, (TAny*)aRgbValue); }
    inline TInt Clear()
        { return DoSvControl(EClear); }
    inline TInt Blit(const TBlit& aBlit)
        { return DoSvControl(EBlit, (TAny*)&aBlit); }
    inline TInt Flush()
        { return DoControl(EFlush); }
    };

#endif
