// e32std.h - just enough of EUSER for Cube.cpp to build on the PC (tools\cubetest.cpp)

#ifndef HOST_E32STD_H
#define HOST_E32STD_H

#include <stdlib.h>
#include <string.h>
#include <new>

typedef int TInt;
typedef unsigned int TUint;
typedef signed char TInt8;
typedef unsigned char TUint8;
typedef unsigned short TUint16;
typedef int TBool;
typedef float TReal32;
typedef double TReal;
enum { EFalse = 0, ETrue = 1 };

// Symbian's new(ELeave) zero-fills, like CBase's operator new
enum TLeave { ELeave };
inline void* operator new(size_t aSize, TLeave)
    {
    void* p = ::operator new(aSize);
    memset(p, 0, aSize);
    return p;
    }

class CBase
    {
public:
    virtual ~CBase() {}
    };

struct User
    {
    static void* AllocL(TInt aSize) { void* p = malloc(aSize); if (!p) abort(); return p; }
    static void Free(void* aPtr) { free(aPtr); }
    };

struct Mem
    {
    static void Copy(void* aTrg, const void* aSrc, TInt aLength) { memmove(aTrg, aSrc, aLength); }
    };

struct CleanupStack
    {
    static void PushL(void*) {}
    static void Pop(void*) {}
    };

template <class T> inline T Min(T a, T b) { return a < b ? a : b; }
template <class T> inline T Max(T a, T b) { return a < b ? b : a; }

#endif
