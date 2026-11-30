// Kansi.cpp
// Kansi - draws on the Nokia 9500's cover display through CUILCD.LDD, the
// driver the cover UI (CUIWS) uses (see CuiLcd.h). Opens its own channel next
// to the cover UI's, logs what every step returns (on screen and to
// D:\Kansi\kansi.txt), shows test cards and spins a textured cube (Cube.cpp).
// WARNING: on a real 9500 the channel open in ConstructL reboots the phone (the
// cover UI's channel is already open, see CuiLcd.h).

#include <eikapp.h>
#include <eikdoc.h>
#include <eikappui.h>
#include <eikenv.h>
#include <coecntrl.h>
#include <eikon.hrh>
#include <gdi.h>
#include <fbs.h>
#include <f32file.h>

#include "CuiLcd.h"
#include "Cube.h"
#include "Kansi.hrh"
#include <Kansi.rsg>

const TUid KUidKansiApp = { 0x01000A27 };   // must match UID3 in Kansi.mmp
const TInt KW = KCuiLcdWidth;
const TInt KH = KCuiLcdHeight;
const TInt KLines = 11;

_LIT(KLogDirD, "D:\\Kansi\\");
_LIT(KLogDirC, "C:\\Kansi\\");
_LIT(KLogName, "kansi.txt");
_LIT(KMbmName, "kansi.mbm");

static TInt MsBetween(const TTime& aFrom, const TTime& aTo)
    {
    TInt64 us = aTo.MicroSecondsFrom(aFrom).Int64();
    us /= TInt64(1000);
    return (TInt)us.Low();
    }

static TInt MsSince(const TTime& aFrom)
    {
    TTime now;
    now.UniversalTime();
    return MsBetween(aFrom, now);
    }

// ===========================================================================
// CLogView - the last KLines log lines and a status line
// ===========================================================================
class CLogView : public CCoeControl
    {
public:
    void ConstructL(const TRect& aRect);
    void AddLine(const TDesC& aText);
    void SetStatus(const TDesC& aText);
private:
    void Draw(const TRect& aRect) const;
private:
    TBuf<120> iLine[KLines];
    TInt iCount;
    TBuf<120> iStatus;
    };

void CLogView::ConstructL(const TRect& aRect)
    {
    CreateWindowL();
    SetRect(aRect);
    ActivateL();
    }

void CLogView::AddLine(const TDesC& aText)
    {
    if (iCount == KLines)
        {
        for (TInt i = 1; i < KLines; i++)
            iLine[i - 1] = iLine[i];
        iCount--;
        }
    iLine[iCount++] = aText.Left(iLine[0].MaxLength());
    DrawNow();
    }

void CLogView::SetStatus(const TDesC& aText)
    {
    iStatus = aText.Left(iStatus.MaxLength());
    DrawNow();
    }

void CLogView::Draw(const TRect& /*aRect*/) const
    {
    CWindowGc& gc = SystemGc();
    gc.SetBrushColor(KRgbWhite);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.Clear(Rect());
    const CFont* font = CEikonEnv::Static()->DenseFont();
    gc.UseFont(font);
    gc.SetPenColor(KRgbBlack);
    const TInt step = font->HeightInPixels() + 2;
    TInt y = Rect().iTl.iY + font->AscentInPixels() + 3;
    for (TInt i = 0; i < iCount; i++, y += step)
        gc.DrawText(iLine[i], TPoint(Rect().iTl.iX + 6, y));
    gc.SetPenColor(KRgbDarkBlue);
    gc.DrawText(iStatus, TPoint(Rect().iTl.iX + 6, Rect().iBr.iY - font->DescentInPixels() - 3));
    gc.DiscardFont();
    }

// ===========================================================================
// Cube textures from <dir>kansi.mbm: up to six bitmaps, one per face, a
// centred square of each scaled to 64x64. Without the file the dice stay.
// ===========================================================================
static TBool LoadTexturesL(CCube& aCube, const TDesC& aDir, TDes& aInfo)
    {
    TFileName name(aDir);
    name.Append(KMbmName);
    CFbsBitmap* bmp = new(ELeave) CFbsBitmap;
    CleanupStack::PushL(bmp);
    TInt n = 0;
    for (; n < 6; n++)
        {
        bmp->Reset();
        if (bmp->Load(name, n, EFalse) != KErrNone)
            break;
        const TSize size = bmp->SizeInPixels();
        const TInt side = Min(size.iWidth, size.iHeight);
        const TInt x0 = (size.iWidth - side) / 2;
        const TInt y0 = (size.iHeight - side) / 2;
        TUint16* tex = aCube.Texture(n);
        for (TInt y = 0; y < KCubeTex; y++)
            for (TInt x = 0; x < KCubeTex; x++)
                {
                TRgb rgb;
                bmp->GetPixel(rgb, TPoint(x0 + x * side / KCubeTex, y0 + y * side / KCubeTex));
                tex[y * KCubeTex + x] = (TUint16)(((rgb.Red() >> 4) << 8) |
                                                  ((rgb.Green() >> 4) << 4) | (rgb.Blue() >> 4));
                }
        }
    CleanupStack::PopAndDestroy(bmp);
    if (n == 0)
        return EFalse;
    for (TInt f = n; f < 6; f++)
        Mem::Copy(aCube.Texture(f), aCube.Texture(f % n), KCubeTex * KCubeTex * 2);
    aInfo.Format(_L("Kuutio: %d kuvaa, %S"), n, &name);
    return ETrue;
    }

// ===========================================================================
// App UI
// ===========================================================================
class CKansiAppUi;

// Waits for the channel's power request (request 0)
class CPowerWaiter : public CActive
    {
public:
    CPowerWaiter(CKansiAppUi& aUi) : CActive(EPriorityStandard), iUi(aUi)
        { CActiveScheduler::Add(this); }
    void Start(RCuiLcdChannel& aLcd, TBool aOn);
private:
    void RunL();
    void DoCancel();
private:
    CKansiAppUi& iUi;
    RCuiLcdChannel* iLcd;
    TBool iOn;
    };

class CKansiAppUi : public CEikAppUi
    {
public:
    void ConstructL();
    ~CKansiAppUi();
    void PowerDone(TBool aOn, TInt aResult);
private:
    void HandleCommandL(TInt aCommand);
    TKeyResponse HandleKeyEventL(const TKeyEvent& aKeyEvent, TEventCode aType);
    void Log(TRefByValue<const TDesC> aFmt, ...);
    void OpenLogFile();
    void OpenChannel();
    void CloseChannel();
    void ShowState();
    void Power(TBool aOn);
    void Toggle(RCuiLcdChannel::TControl aSet, TBool& aState, const TDesC& aName);
    TInt SetMode(TDisplayMode aMode);
    TInt Blit(const CFbsBitmap& aBitmap);
    void ShowCard(TBool a64K);
    void Benchmark();
    void StartCube();
    void StopCube();
    static TInt FrameCallBack(TAny* aThis);
    TInt Frame();
    static TInt PowerCheckCallBack(TAny* aThis);
private:
    CLogView* iView;
    RCuiLcdChannel iLcd;
    TBool iOpen;
    TBool iPowered;
    TBool iDisplayOn;
    TBool iPowerSave;
    TInt iLcdMode;              // display mode last set on our channel, ENone if not yet
    CPowerWaiter* iPower;
    CPeriodic* iPowerCheck;
    CFbsBitmap* iFrame;         // EColor4K, the cube and the 4K card
    CFbsBitmap* iCard64;        // EColor64K
    CCube* iCube;
    CIdle* iIdle;
    TTime iCubeStart;
    TTime iStatStart;
    TInt iFrames;
    TInt iRenderMs;
    TInt iBlitMs;
    RFs iFs;
    RFile iFile;
    TBool iFileOpen;
    };

void CPowerWaiter::Start(RCuiLcdChannel& aLcd, TBool aOn)
    {
    iLcd = &aLcd;
    iOn = aOn;
    aLcd.Power(iStatus, aOn);
    SetActive();
    }

void CPowerWaiter::RunL()
    {
    iUi.PowerDone(iOn, iStatus.Int());
    }

void CPowerWaiter::DoCancel()
    {
    iLcd->CancelPower();
    }

void CKansiAppUi::ConstructL()
    {
    BaseConstructL();
    iView = new(ELeave) CLogView;
    iView->ConstructL(ClientRect());
    OpenLogFile();
    Log(_L("---- Kansi: Nokia 9500:n kansin\x00e4ytt\x00f6 CUILCD.LDD:n kautta"));

    iFrame = new(ELeave) CFbsBitmap;
    User::LeaveIfError(iFrame->Create(TSize(KW, KH), EColor4K));
    iCard64 = new(ELeave) CFbsBitmap;
    User::LeaveIfError(iCard64->Create(TSize(KW, KH), EColor64K));
    iCube = CCube::NewL();
    TBuf<100> info(_L("Kuutio: noppa (ei kansi.mbm:aa)"));
    if (!LoadTexturesL(*iCube, KLogDirD, info))
        LoadTexturesL(*iCube, KLogDirC, info);
    Log(_L("%S"), &info);
    iIdle = CIdle::NewL(CActive::EPriorityIdle);
    iPower = new(ELeave) CPowerWaiter(*this);
    iPowerCheck = CPeriodic::NewL(CActive::EPriorityStandard);

    // The cover UI loaded the driver at boot, so KErrAlreadyExists (-11) is normal
    Log(_L("LoadLogicalDevice(CuiLcd): %d"), User::LoadLogicalDevice(KCuiLcdLdd));
    OpenChannel();
    }

CKansiAppUi::~CKansiAppUi()
    {
    if (iIdle)
        iIdle->Cancel();
    delete iIdle;
    delete iPowerCheck;
    // A power request that never completed can't be cancelled safely (the
    // emulator LDD's cancel is empty): leave the waiter rather than hang here
    if (iPower && !iPower->IsActive())
        delete iPower;
    if (iOpen)
        iLcd.Close();
    delete iCube;
    delete iFrame;
    delete iCard64;
    if (iFileOpen)
        iFile.Close();
    iFs.Close();
    delete iView;
    }

void CKansiAppUi::OpenLogFile()
    {
    if (iFs.Connect() != KErrNone)
        return;
    const TPtrC dirs[2] = { TPtrC(KLogDirD), TPtrC(KLogDirC) };
    for (TInt i = 0; i < 2 && !iFileOpen; i++)
        {
        TFileName name(dirs[i]);
        iFs.MkDirAll(name);
        name.Append(KLogName);
        TInt r = iFile.Open(iFs, name, EFileWrite | EFileShareAny);
        if (r == KErrNotFound)
            r = iFile.Create(iFs, name, EFileWrite | EFileShareAny);
        if (r == KErrNone)
            {
            TInt end = 0;
            iFile.Seek(ESeekEnd, end);
            iFileOpen = ETrue;
            }
        }
    }

void CKansiAppUi::Log(TRefByValue<const TDesC> aFmt, ...)
    {
    VA_LIST list;
    VA_START(list, aFmt);
    TBuf<120> line;
    line.FormatList(aFmt, list);
    iView->AddLine(line);
    if (iFileOpen)
        {
        TBuf8<124> line8;
        line8.Copy(line);
        line8.Append(_L8("\r\n"));
        iFile.Write(line8);
        iFile.Flush();
        }
    }

void CKansiAppUi::OpenChannel()
    {
    const TInt r = iLcd.Open();
    Log(_L("Kanavan avaus: %d"), r);
    if (r != KErrNone)
        {
        Log(_L("(-11/-14 = laite jo varattu, -1/-5 = ajuria ei l\x00f6ydy)"));
        return;
        }
    iOpen = ETrue;
    iPowered = EFalse;
    iDisplayOn = EFalse;
    iPowerSave = EFalse;
    iLcdMode = ENone;
    ShowState();
    Power(ETrue);
    }

void CKansiAppUi::CloseChannel()
    {
    StopCube();
    if (iPower->IsActive())
        {
        Log(_L("Virtapyynt\x00f6 kesken, ei suljeta"));
        return;
        }
    iLcd.Close();
    iOpen = EFalse;
    Log(_L("Kanava suljettu. N\x00e4kyyk\x00f6 kannen oma kuva yh\x00e4?"));
    }

void CKansiAppUi::ShowState()
    {
    TInt power = -99, display = -99, save = -99, mode = -99;
    const TInt r0 = iLcd.Get(RCuiLcdChannel::EGetPower, power);
    const TInt r2 = iLcd.Get(RCuiLcdChannel::EGetDisplay, display);
    const TInt r4 = iLcd.Get(RCuiLcdChannel::EGetPowerSave, save);
    const TInt r6 = iLcd.Get(RCuiLcdChannel::EGetDisplayMode, mode);
    Log(_L("Tila: virta %d n\x00e4ytt\x00f6 %d s\x00e4\x00e4st\x00f6 %d v\x00e4ritila %d  (%d %d %d %d)"),
        power, display, save, mode, r0, r2, r4, r6);
    }

void CKansiAppUi::Power(TBool aOn)
    {
    if (iPower->IsActive())
        {
        Log(_L("Virtapyynt\x00f6 on jo kesken"));
        return;
        }
    if (!aOn)
        StopCube();
    iPower->Start(iLcd, aOn);
    iPowerCheck->Cancel();
    iPowerCheck->Start(3000000, 3000000, TCallBack(PowerCheckCallBack, this));
    }

TInt CKansiAppUi::PowerCheckCallBack(TAny* aThis)
    {
    CKansiAppUi* self = (CKansiAppUi*)aThis;
    self->iPowerCheck->Cancel();
    if (self->iPower->IsActive())
        self->Log(_L("Virtapyynt\x00f6 ei ole valmistunut 3 sekunnissa"));
    return EFalse;
    }

void CKansiAppUi::PowerDone(TBool aOn, TInt aResult)
    {
    iPowerCheck->Cancel();
    Log(aOn ? _L("Virta p\x00e4\x00e4lle: %d") : _L("Virta pois: %d"), aResult);
    if (aResult != KErrNone)
        return;
    iPowered = aOn;
    if (!aOn)
        {
        iDisplayOn = EFalse;
        ShowState();
        return;
        }
    // Like CUIWS: a frame in, flush, then the display on (it is off after every power on)
    iLcdMode = ENone;
    ShowCard(EFalse);
    Log(_L("Flush: %d"), iLcd.Flush());
    const TInt r = iLcd.Set(RCuiLcdChannel::ESetDisplay, ETrue);
    Log(_L("N\x00e4ytt\x00f6 p\x00e4\x00e4lle: %d"), r);
    if (r == KErrNone)
        iDisplayOn = ETrue;
    ShowState();
    Benchmark();
    }

void CKansiAppUi::Toggle(RCuiLcdChannel::TControl aSet, TBool& aState, const TDesC& aName)
    {
    const TInt r = iLcd.Set(aSet, !aState);
    if (r == KErrNone)
        aState = !aState;
    Log(_L("%S %d: %d"), &aName, aState, r);
    }

TInt CKansiAppUi::SetMode(TDisplayMode aMode)
    {
    if (iLcdMode == aMode)
        return KErrNone;
    const TInt r = iLcd.Set(RCuiLcdChannel::ESetDisplayMode, aMode);
    Log(_L("V\x00e4ritila %d: %d"), aMode, r);
    if (r == KErrNone)
        iLcdMode = aMode;
    return r;
    }

// Call with the bitmap's heap locked and SetMode() done. Logs nothing: the
// window server may need the same lock to draw the log's text.
TInt CKansiAppUi::Blit(const CFbsBitmap& aBitmap)
    {
    const TDisplayMode mode = aBitmap.DisplayMode();
    RCuiLcdChannel::TBlit blit;
    blit.iMode = mode;
    blit.iSrcX = 0;
    blit.iSrcY = 0;
    blit.iWidth = KW;
    blit.iHeight = KH;
    blit.iData = aBitmap.DataAddress();
    blit.iStride = CFbsBitmap::ScanLineLength(KW, mode);
    blit.iDstX = 0;
    blit.iDstY = 0;
    return iLcd.Blit(blit);
    }

void CKansiAppUi::ShowCard(TBool a64K)
    {
    StopCube();
    if (!iOpen)
        {
        Log(_L("Kanava ei ole auki"));
        return;
        }
    CFbsBitmap& bmp = a64K ? *iCard64 : *iFrame;
    TInt r = SetMode(bmp.DisplayMode());
    if (r == KErrNone)
        {
        bmp.LockHeap();
        TUint16* fb = (TUint16*)bmp.DataAddress();
        const TInt stride = CFbsBitmap::ScanLineLength(KW, bmp.DisplayMode()) / 2;
        if (a64K)
            DrawCard64K(fb, stride);
        else
            DrawCard4K(fb, stride);
        r = Blit(bmp);
        bmp.UnlockHeap();
        }
    Log(a64K ? _L("64K-testikuva: %d") : _L("4K-testikuva: %d"), r);
    }

// Sends whatever iFrame holds (the 4K card after power on) KCount times
void CKansiAppUi::Benchmark()
    {
    const TInt KCount = 20;
    TInt r = SetMode(EColor4K);
    TTime start;
    start.UniversalTime();
    iFrame->LockHeap();
    for (TInt i = 0; i < KCount && r == KErrNone; i++)
        r = Blit(*iFrame);
    iFrame->UnlockHeap();
    const TInt ms = MsSince(start);
    Log(_L("%d kokoruudun siirtoa: %d ms (%d ms/ruutu), tulos %d"), KCount, ms, ms / KCount, r);
    }

void CKansiAppUi::StartCube()
    {
    if (iIdle->IsActive())
        return;
    if (!iOpen || !iPowered)
        {
        Log(_L("Kanava ei ole auki tai virta ei ole p\x00e4\x00e4ll\x00e4"));
        return;
        }
    if (SetMode(EColor4K) != KErrNone)
        return;
    iCubeStart.UniversalTime();
    iStatStart = iCubeStart;
    iFrames = 0;
    iRenderMs = 0;
    iBlitMs = 0;
    iIdle->Start(TCallBack(FrameCallBack, this));
    Log(_L("Kuutio py\x00f6rii"));
    }

void CKansiAppUi::StopCube()
    {
    if (iIdle && iIdle->IsActive())
        {
        iIdle->Cancel();
        Log(_L("Kuutio pys\x00e4ytetty"));
        }
    }

TInt CKansiAppUi::FrameCallBack(TAny* aThis)
    {
    return ((CKansiAppUi*)aThis)->Frame();
    }

TInt CKansiAppUi::Frame()
    {
    TTime t0;
    t0.UniversalTime();
    iFrame->LockHeap();
    TUint16* fb = (TUint16*)iFrame->DataAddress();
    iCube->Render(fb, CFbsBitmap::ScanLineLength(KW, EColor4K) / 2, MsSince(iCubeStart));
    TTime t1;
    t1.UniversalTime();
    const TInt r = Blit(*iFrame);
    iFrame->UnlockHeap();
    TTime t2;
    t2.UniversalTime();
    // the clock may only tick every 1/64 s, so these are averages of coarse steps
    iRenderMs += MsBetween(t0, t1);
    iBlitMs += MsBetween(t1, t2);
    iFrames++;
    if (r != KErrNone)
        {
        Log(_L("Ruudun siirto ep\x00e4onnistui: %d"), r);
        return EFalse;
        }
    const TInt ms = MsSince(iStatStart);
    if (ms >= 2000)
        {
        TBuf<100> s;
        s.Format(_L("%d.%d ruutua/s, piirto %d ms, siirto %d ms (keskim.)"),
            iFrames * 1000 / ms, (iFrames * 10000 / ms) % 10, iRenderMs / iFrames, iBlitMs / iFrames);
        iView->SetStatus(s);
        iStatStart = t2;
        iFrames = 0;
        iRenderMs = 0;
        iBlitMs = 0;
        }
    return ETrue;
    }

void CKansiAppUi::HandleCommandL(TInt aCommand)
    {
    switch (aCommand)
        {
    case EKansiCmdCube:
        if (iIdle->IsActive())
            StopCube();
        else
            StartCube();
        break;
    case EKansiCmdCard:
        ShowCard(EFalse);
        break;
    case EKansiCmdChannel:
        if (iOpen)
            CloseChannel();
        else
            OpenChannel();
        break;
    case EEikCmdExit:
        Exit();
        break;
    default:
        break;
        }
    }

TKeyResponse CKansiAppUi::HandleKeyEventL(const TKeyEvent& aKeyEvent, TEventCode aType)
    {
    if (aType != EEventKey)
        return EKeyWasNotConsumed;
    const TUint code = aKeyEvent.iCode;
    if (code == EKeyEscape)
        {
        HandleCommandL(EEikCmdExit);
        return EKeyWasConsumed;
        }
    if (code == ' ')
        {
        HandleCommandL(EKansiCmdCube);
        return EKeyWasConsumed;
        }
    if (!iOpen)
        {
        if ((code | 0x20) == 'o')
            OpenChannel();
        return EKeyWasConsumed;
        }
    if (code >= '1' && code <= '5')
        {
        StopCube();
        const TInt n = code - '1';
        Log(_L("Ajurin testikuvio %d: %d"), n, iLcd.Set(RCuiLcdChannel::ETestPattern, n));
        return EKeyWasConsumed;
        }
    switch (code | 0x20)
        {
    case 't':
        ShowCard(EFalse);
        break;
    case 'm':
        ShowCard(ETrue);
        break;
    case 'c':
        StopCube();
        Log(_L("Tyhjennys: %d"), iLcd.Clear());
        break;
    case 'd':
        Toggle(RCuiLcdChannel::ESetDisplay, iDisplayOn, _L("N\x00e4ytt\x00f6"));
        break;
    case 's':
        Toggle(RCuiLcdChannel::ESetPowerSave, iPowerSave, _L("Virrans\x00e4\x00e4st\x00f6"));
        break;
    case 'p':
        Power(!iPowered);
        break;
    case 'b':
        StopCube();
        Benchmark();
        break;
    case 'i':
        ShowState();
        break;
    case 'o':
        CloseChannel();
        break;
    default:
        return EKeyWasNotConsumed;
        }
    return EKeyWasConsumed;
    }

// ===========================================================================
// Document, application
// ===========================================================================
class CKansiDocument : public CEikDocument
    {
public:
    CKansiDocument(CEikApplication& aApp) : CEikDocument(aApp) {}
private:
    CEikAppUi* CreateAppUiL() { return new(ELeave) CKansiAppUi; }
    };

class CKansiApplication : public CEikApplication
    {
private:
    TUid AppDllUid() const { return KUidKansiApp; }
    CApaDocument* CreateDocumentL() { return new(ELeave) CKansiDocument(*this); }
    };

// Polymorphic DLL entry points

EXPORT_C CApaApplication* NewApplication()
    {
    return new CKansiApplication;
    }

GLDEF_C TInt E32Dll(TDllReason /*aReason*/)
    {
    return KErrNone;
    }
