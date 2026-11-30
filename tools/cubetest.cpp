// cubetest.cpp - builds Cube.cpp on the PC: renders frames and both test cards
// to raw RGB files (tools\out\*.rgb, 130x130, 24-bit) and checks that rendering
// never writes outside the frame.
//
//   sh tools/cubetest.sh            (build + run + PNG contact sheet)

#include <stdio.h>
#include <time.h>
#include "Cube.h"

static const TInt KW = KFrameWidth;
static const TInt KH = KFrameHeight;
static const TInt KStride = KW;             // the phone's EColor4K bitmap: 260 bytes per line
static const TInt KGuard = 4096;

static void WriteRgb(const char* aName, const TUint16* aFb, bool a565)
    {
    FILE* f = fopen(aName, "wb");
    if (!f)
        {
        printf("cannot write %s\n", aName);
        exit(1);
        }
    for (TInt i = 0; i < KW * KH; i++)
        {
        const TUint c = aFb[i];
        unsigned char rgb[3];
        if (a565)
            {
            rgb[0] = (unsigned char)(((c >> 11) & 31) * 255 / 31);
            rgb[1] = (unsigned char)(((c >> 5) & 63) * 255 / 63);
            rgb[2] = (unsigned char)((c & 31) * 255 / 31);
            }
        else
            {
            rgb[0] = (unsigned char)(((c >> 8) & 15) * 17);
            rgb[1] = (unsigned char)(((c >> 4) & 15) * 17);
            rgb[2] = (unsigned char)((c & 15) * 17);
            }
        fwrite(rgb, 1, 3, f);
        }
    fclose(f);
    }

int main(int argc, char** argv)
    {
    const char* dir = argc > 1 ? argv[1] : ".";
    static TUint16 buf[KGuard + KW * KH + KGuard];
    TUint16* fb = buf + KGuard;
    for (TInt i = 0; i < (TInt)(sizeof(buf) / 2); i++)
        buf[i] = 0xA5A5;
    CCube* cube = CCube::NewL();

    char name[256];
    static const TInt KTimes[8] = { 0, 300, 800, 1400, 2100, 2900, 3800, 6400 };
    for (TInt t = 0; t < 8; t++)
        {
        cube->Render(fb, KStride, KTimes[t]);
        sprintf(name, "%s/cube%d.rgb", dir, t);
        WriteRgb(name, fb, false);
        }
    DrawCard4K(fb, KStride);
    sprintf(name, "%s/card4k.rgb", dir);
    WriteRgb(name, fb, false);
    DrawCard64K(fb, KStride);
    sprintf(name, "%s/card64k.rgb", dir);
    WriteRgb(name, fb, true);

    // every 3 ms over two minutes: all angles the cube goes through, many times
    const clock_t start = clock();
    TInt frames = 0;
    for (TInt ms = 0; ms < 120000; ms += 3, frames++)
        cube->Render(fb, KStride, ms);
    const double secs = (double)(clock() - start) / CLOCKS_PER_SEC;
    printf("%d frames, %.3f ms per frame on this PC\n", frames, secs * 1000 / frames);

    TInt bad = 0;
    for (TInt i = 0; i < KGuard; i++)
        if (buf[i] != 0xA5A5 || buf[KGuard + KW * KH + i] != 0xA5A5)
            bad++;
    printf(bad ? "FAIL: %d guard words overwritten\n" : "guards intact\n", bad);
    delete cube;
    return bad ? 1 : 0;
    }
