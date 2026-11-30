// Cube.cpp
// Software drawing for the 130x130 cover display frame (see Cube.h).

#include <e32math.h>
#include "Cube.h"

const TInt KW = KFrameWidth;
const TInt KH = KFrameHeight;
const TInt KTexBits = KCubeTexBits;
const TInt KTex = KCubeTex;
const TInt KShades = 8;
const TInt KOne = 1 << 14;                  // fixed-point 1.0 for the rotation
const TInt KDist = 4 * KOne;                // cube centre's distance from the eye
const TInt KFocal = 132;                    // pixels: the nearest corners just fit

struct TVtx
    {
    TInt iX, iY;        // screen position, 16.16
    TInt iU, iV;        // texel position, 16.16
    };

// Corner i is (x, y, z) = (bit 0, bit 1, bit 2 set ? +1 : -1). Faces are listed
// so that their corners turn clockwise on the screen (y down) when the face
// looks at the eye.
static const TUint8 KFace[6][4] =
    {
    { 0, 1, 3, 2 },     // -z (faces the eye at rest)
    { 4, 6, 7, 5 },     // +z
    { 0, 2, 6, 4 },     // -x
    { 1, 5, 7, 3 },     // +x
    { 0, 4, 5, 1 },     // -y
    { 2, 3, 7, 6 }      // +y
    };
static const TInt KFaceAxis[6] = { 2, 2, 0, 0, 1, 1 };
static const TInt KFaceSign[6] = { -1, 1, -1, 1, -1, 1 };
static const TInt KFacePips[6] = { 1, 6, 2, 5, 3, 4 };       // opposite faces add up to 7
static const TUint16 KFaceColour[6] = { 0xD22, 0x2B3, 0x23D, 0xDB2, 0xB3C, 0x2BC };

CCube* CCube::NewL()
    {
    CCube* self = new(ELeave) CCube;
    CleanupStack::PushL(self);
    self->ConstructL();
    CleanupStack::Pop(self);
    return self;
    }

CCube::~CCube()
    {
    for (TInt i = 0; i < 6; i++)
        User::Free(iTex[i]);
    User::Free(iShade);
    User::Free(iBack);
    }

void CCube::ConstructL()
    {
    TInt i;
    for (i = 0; i < 1024; i++)
        {
        TReal s;
        Math::Sin(s, 2 * KPi * i / 1024);
        iSin[i] = (TInt)(s * KOne + (s < 0 ? -0.5 : 0.5));
        }
    for (i = 0; i < 6; i++)
        {
        iTex[i] = (TUint16*)User::AllocL(KTex * KTex * 2);
        MakeDiceTexture(iTex[i], KFacePips[i], KFaceColour[i]);
        }
    iShade = (TUint16*)User::AllocL(KShades * 4096 * 2);
    iBack = (TUint16*)User::AllocL(KW * KH * 2);

    // Shades run from 3/8 to full brightness
    for (TInt s = 0; s < KShades; s++)
        {
        const TInt f = 96 + 160 * s / (KShades - 1);
        TUint16* lut = iShade + s * 4096;
        for (TInt c = 0; c < 4096; c++)
            {
            const TInt r = (((c >> 8) & 15) * f) >> 8;
            const TInt g = (((c >> 4) & 15) * f) >> 8;
            const TInt b = ((c & 15) * f) >> 8;
            lut[c] = (TUint16)((r << 8) | (g << 4) | b);
            }
        }

    for (TInt y = 0; y < KH; y++)
        {
        const TUint16 c = (TUint16)(((y * 3 / KH) << 4) | (2 + y * 8 / KH));
        for (TInt x = 0; x < KW; x++)
            iBack[y * KW + x] = c;
        }
    }

void CCube::MakeDiceTexture(TUint16* aTex, TInt aPips, TUint16 aColour)
    {
    // pip positions on a 3x3 grid (0, 1, 2 = 16, 32, 48 texels)
    static const TInt8 KPips[6][6][2] =
        {
        { { 1, 1 } },
        { { 0, 0 }, { 2, 2 } },
        { { 0, 0 }, { 1, 1 }, { 2, 2 } },
        { { 0, 0 }, { 2, 0 }, { 0, 2 }, { 2, 2 } },
        { { 0, 0 }, { 2, 0 }, { 1, 1 }, { 0, 2 }, { 2, 2 } },
        { { 0, 0 }, { 0, 1 }, { 0, 2 }, { 2, 0 }, { 2, 1 }, { 2, 2 } }
        };
    for (TInt y = 0; y < KTex; y++)
        for (TInt x = 0; x < KTex; x++)
            {
            TUint16 c = aColour;
            if (x < 2 || y < 2 || x >= KTex - 2 || y >= KTex - 2)
                c = 0x111;
            for (TInt p = 0; p < aPips; p++)
                {
                // distances in half texels from the texel centre
                const TInt dx = 2 * x + 1 - 2 * (16 + 16 * KPips[aPips - 1][p][0]);
                const TInt dy = 2 * y + 1 - 2 * (16 + 16 * KPips[aPips - 1][p][1]);
                const TInt d2 = dx * dx + dy * dy;
                if (d2 <= 4 * 36)
                    c = 0xFFF;
                else if (d2 <= 4 * 49 && c != 0xFFF)
                    c = 0xBBB;
                }
            aTex[y * KTex + x] = c;
            }
    }

static void MatMul(TInt aR[3][3], TInt aA[3][3], TInt aB[3][3])
    {
    for (TInt i = 0; i < 3; i++)
        for (TInt j = 0; j < 3; j++)
            aR[i][j] = (aA[i][0] * aB[0][j] + aA[i][1] * aB[1][j] + aA[i][2] * aB[2][j]) >> 14;
    }

static TInt ClampGradient(TReal32 aValue)
    {
    const TReal32 KMax = (TReal32)(1 << 22);        // 64 texels per pixel
    if (aValue > KMax)
        return 1 << 22;
    if (aValue < -KMax)
        return -(1 << 22);
    return (TInt)aValue;
    }

// Affine texture-mapped triangle, pixel centres at +0.5, clipped to the frame
static void DrawTriangle(TUint16* aFb, TInt aStride, const TVtx* a, const TVtx* b,
                         const TVtx* c, const TUint16* aTex, const TUint16* aLut)
    {
    const TVtx* t;
    if (b->iY < a->iY) { t = a; a = b; b = t; }
    if (c->iY < a->iY) { t = a; a = c; c = t; }
    if (c->iY < b->iY) { t = b; b = c; c = t; }
    TInt iy0 = (a->iY + 0x7FFF) >> 16;
    TInt iy1 = (b->iY + 0x7FFF) >> 16;
    TInt iy2 = (c->iY + 0x7FFF) >> 16;
    if (iy0 < 0)
        iy0 = 0;
    if (iy2 > KH)
        iy2 = KH;
    if (iy1 < iy0)
        iy1 = iy0;
    if (iy1 > iy2)
        iy1 = iy2;
    if (iy0 >= iy2)
        return;

    // u and v change by a constant amount per pixel across the whole triangle
    const TReal32 abx = (TReal32)(b->iX - a->iX), aby = (TReal32)(b->iY - a->iY);
    const TReal32 acx = (TReal32)(c->iX - a->iX), acy = (TReal32)(c->iY - a->iY);
    const TReal32 area = abx * acy - acx * aby;
    if (area == 0)
        return;
    const TReal32 inv = 65536.0f / area;
    const TInt dudx = ClampGradient(((TReal32)(b->iU - a->iU) * acy - (TReal32)(c->iU - a->iU) * aby) * inv);
    const TInt dvdx = ClampGradient(((TReal32)(b->iV - a->iV) * acy - (TReal32)(c->iV - a->iV) * aby) * inv);

    // the long edge a-c carries x, u and v; the short edges only x
    const TReal32 y0 = (TReal32)((iy0 << 16) + 0x8000 - a->iY);
    const TReal32 ls = acx / acy;
    const TReal32 lus = (TReal32)(c->iU - a->iU) / acy;
    const TReal32 lvs = (TReal32)(c->iV - a->iV) / acy;
    TInt lx = a->iX + (TInt)(ls * y0);
    TInt lu = a->iU + (TInt)(lus * y0);
    TInt lv = a->iV + (TInt)(lvs * y0);
    const TInt ldx = (TInt)(ls * 65536.0f);
    const TInt ldu = (TInt)(lus * 65536.0f);
    const TInt ldv = (TInt)(lvs * 65536.0f);

    for (TInt half = 0; half < 2; half++)
        {
        const TVtx* p = half ? b : a;
        const TVtx* q = half ? c : b;
        const TInt ys = half ? iy1 : iy0;
        const TInt ye = half ? iy2 : iy1;
        if (ys >= ye)
            continue;
        const TReal32 s = (TReal32)(q->iX - p->iX) / (TReal32)(q->iY - p->iY);
        TInt sx = p->iX + (TInt)(s * (TReal32)((ys << 16) + 0x8000 - p->iY));
        const TInt sdx = (TInt)(s * 65536.0f);
        for (TInt y = ys; y < ye; y++, lx += ldx, lu += ldu, lv += ldv, sx += sdx)
            {
            const TInt left = Min(lx, sx);
            const TInt right = Max(lx, sx);
            TInt x0 = (left + 0x7FFF) >> 16;
            TInt x1 = (right + 0x7FFF) >> 16;
            if (x0 < 0)
                x0 = 0;
            if (x1 > KW)
                x1 = KW;
            if (x0 >= x1)
                continue;
            const TInt dx = ((x0 << 16) + 0x8000 - lx) >> 8;
            TInt u = lu + dx * (dudx >> 8);
            TInt v = lv + dx * (dvdx >> 8);
            TUint16* d = aFb + y * aStride + x0;
            for (TInt n = x1 - x0; n > 0; n--)
                {
                *d++ = aLut[aTex[((v >> (16 - KTexBits)) & ((KTex - 1) << KTexBits)) |
                                 ((u >> 16) & (KTex - 1))]];
                u += dudx;
                v += dvdx;
                }
            }
        }
    }

void CCube::Render(TUint16* aFb, TInt aStride, TInt aMs) const
    {
    TInt i;
    for (i = 0; i < KH; i++)
        Mem::Copy(aFb + i * aStride, iBack + i * KW, KW * 2);

    // one turn per 5 s around y, 7 s around x, 11 s around z
    const TInt ay = (aMs % 5000) * 1024 / 5000;
    const TInt ax = (aMs % 7000) * 1024 / 7000;
    const TInt az = (aMs % 11000) * 1024 / 11000;
    const TInt sy = iSin[ay], cy = iSin[(ay + 256) & 1023];
    const TInt sx = iSin[ax], cx = iSin[(ax + 256) & 1023];
    const TInt sz = iSin[az], cz = iSin[(az + 256) & 1023];
    TInt ry[3][3] = { { cy, 0, sy }, { 0, KOne, 0 }, { -sy, 0, cy } };
    TInt rx[3][3] = { { KOne, 0, 0 }, { 0, cx, -sx }, { 0, sx, cx } };
    TInt rz[3][3] = { { cz, -sz, 0 }, { sz, cz, 0 }, { 0, 0, KOne } };
    TInt t[3][3], m[3][3];
    MatMul(t, rx, ry);
    MatMul(m, rz, t);

    TInt px[8], py[8];
    for (i = 0; i < 8; i++)
        {
        const TInt vx = (i & 1) ? 1 : -1;
        const TInt vy = (i & 2) ? 1 : -1;
        const TInt vz = (i & 4) ? 1 : -1;
        const TInt x = m[0][0] * vx + m[0][1] * vy + m[0][2] * vz;
        const TInt y = m[1][0] * vx + m[1][1] * vy + m[1][2] * vz;
        const TInt z = (m[2][0] * vx + m[2][1] * vy + m[2][2] * vz + KDist) >> 8;
        // x * focal / z in 1/1024 pixels, then 16.16
        px[i] = (KW << 15) + x * (KFocal * 4) / z * 64;
        py[i] = (KH << 15) + y * (KFocal * 4) / z * 64;
        }

    const TInt KT = (KTex << 16) - 1;
    for (TInt f = 0; f < 6; f++)
        {
        const TUint8* c = KFace[f];
        const TInt area = ((px[c[1]] - px[c[0]]) >> 10) * ((py[c[2]] - py[c[0]]) >> 10)
                        - ((px[c[2]] - px[c[0]]) >> 10) * ((py[c[1]] - py[c[0]]) >> 10);
        if (area <= 0)
            continue;
        // brightness from how straight the face looks at the eye
        const TInt nz = -m[2][KFaceAxis[f]] * KFaceSign[f];
        TInt shade = nz * KShades >> 14;
        if (shade < 0)
            shade = 0;
        if (shade >= KShades)
            shade = KShades - 1;
        TVtx v[4];
        for (i = 0; i < 4; i++)
            {
            v[i].iX = px[c[i]];
            v[i].iY = py[c[i]];
            }
        v[0].iU = 0;  v[0].iV = 0;
        v[1].iU = KT; v[1].iV = 0;
        v[2].iU = KT; v[2].iV = KT;
        v[3].iU = 0;  v[3].iV = KT;
        const TUint16* lut = iShade + shade * 4096;
        DrawTriangle(aFb, aStride, &v[0], &v[1], &v[2], iTex[f], lut);
        DrawTriangle(aFb, aStride, &v[0], &v[2], &v[3], iTex[f], lut);
        }
    }

// ===========================================================================
// Test cards
// ===========================================================================
static void Fill(TUint16* aFb, TInt aStride, TInt aX0, TInt aY0, TInt aX1, TInt aY1, TUint16 aColour)
    {
    for (TInt y = aY0; y < aY1; y++)
        for (TInt x = aX0; x < aX1; x++)
            aFb[y * aStride + x] = aColour;
    }

// Rows/columns 0, 1, 2 from each edge in red, green, blue: shows which of the
// 130x130 controller pixels the glass actually shows
static void EdgeMarks(TUint16* aFb, TInt aStride, const TUint16 aRgb[3])
    {
    for (TInt i = 0; i < 3; i++)
        {
        Fill(aFb, aStride, 0, i, KW, i + 1, aRgb[i]);
        Fill(aFb, aStride, 0, KH - 1 - i, KW, KH - i, aRgb[i]);
        Fill(aFb, aStride, i, 3, i + 1, KH - 3, aRgb[i]);
        Fill(aFb, aStride, KW - 1 - i, 3, KW - i, KH - 3, aRgb[i]);
        }
    }

void DrawCard4K(TUint16* aFb, TInt aStride)
    {
    static const TUint16 KBars[8] = { 0xFFF, 0xFF0, 0x0FF, 0x0F0, 0xF0F, 0xF00, 0x00F, 0x000 };
    static const TUint16 KEdge[3] = { 0xF00, 0x0F0, 0x00F };
    Fill(aFb, aStride, 0, 0, KW, KH, 0x333);
    TInt i;
    for (i = 0; i < 8; i++)
        Fill(aFb, aStride, 3 + i * 124 / 8, 8, 3 + (i + 1) * 124 / 8, 52, KBars[i]);
    for (i = 0; i < 16; i++)
        {
        const TInt x0 = 3 + i * 124 / 16, x1 = 3 + (i + 1) * 124 / 16;
        Fill(aFb, aStride, x0, 56, x1, 74, (TUint16)(0x111 * i));
        Fill(aFb, aStride, x0, 78, x1, 90, (TUint16)(i << 8));
        Fill(aFb, aStride, x0, 92, x1, 104, (TUint16)(i << 4));
        Fill(aFb, aStride, x0, 106, x1, 118, (TUint16)i);
        }
    EdgeMarks(aFb, aStride, KEdge);
    }

// 32 red, 64 green, 32 blue and 32 grey steps: smoother than the 4K card's 16
// if the glass really shows 16-bit colour
void DrawCard64K(TUint16* aFb, TInt aStride)
    {
    static const TUint16 KEdge[3] = { 0xF800, 0x07E0, 0x001F };
    Fill(aFb, aStride, 0, 0, KW, KH, 0x3186);
    TInt i;
    for (i = 0; i < 32; i++)
        {
        const TInt x0 = 3 + i * 124 / 32, x1 = 3 + (i + 1) * 124 / 32;
        Fill(aFb, aStride, x0, 8, x1, 34, (TUint16)(i << 11));
        Fill(aFb, aStride, x0, 64, x1, 90, (TUint16)i);
        Fill(aFb, aStride, x0, 94, x1, 120, (TUint16)((i << 11) | (i << 6) | i));
        }
    for (i = 0; i < 64; i++)
        Fill(aFb, aStride, 3 + i * 124 / 64, 38, 3 + (i + 1) * 124 / 64, 60, (TUint16)(i << 5));
    EdgeMarks(aFb, aStride, KEdge);
    }
