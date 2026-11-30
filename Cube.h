// Cube.h
// Software drawing for the 130x130 cover display frame: a textured, shaded,
// spinning cube and two test cards. EUSER only (no UI), so tools\cubetest.cpp
// can build it on the PC.

#ifndef CUBE_H
#define CUBE_H

#include <e32base.h>

const TInt KFrameWidth = 130;
const TInt KFrameHeight = 130;
const TInt KCubeTexBits = 6;
const TInt KCubeTex = 1 << KCubeTexBits;    // textures are 64x64 EColor4K

class CCube : public CBase
    {
public:
    static CCube* NewL();
    ~CCube();
    // 64x64 EColor4K texels of a face (0-5: -z +z -x +x -y +y); dice faces at first
    TUint16* Texture(TInt aFace) { return iTex[aFace]; }
    // Draws the cube as it is aMs milliseconds after the start into an EColor4K
    // frame with aStride pixels per line
    void Render(TUint16* aFb, TInt aStride, TInt aMs) const;
private:
    void ConstructL();
    void MakeDiceTexture(TUint16* aTex, TInt aPips, TUint16 aColour);
private:
    TUint16* iTex[6];
    TUint16* iShade;    // KShades tables of 4096 EColor4K values
    TUint16* iBack;     // background, KFrameWidth*KFrameHeight
    TInt iSin[1024];    // 1.0 = 1 << 14
    };

// Colour bars, 16-step grey/red/green/blue ramps and edge marks (EColor4K)
void DrawCard4K(TUint16* aFb, TInt aStride);
// 32/64/32/32-step ramps and edge marks (EColor64K)
void DrawCard64K(TUint16* aFb, TInt aStride);

#endif
