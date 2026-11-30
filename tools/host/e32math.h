// e32math.h - PC stand-in, see e32std.h

#ifndef HOST_E32MATH_H
#define HOST_E32MATH_H

#include <math.h>
#include "e32std.h"

const TReal KPi = 3.14159265358979323846;

struct Math
    {
    static TInt Sin(TReal& aTrg, const TReal& aSrc) { aTrg = sin(aSrc); return 0; }
    };

#endif
