#pragma once
#include "tier1/timeutils.h"
#include <math.h>

// Keep the document in 100 us ticks. Convert only at the view boundary.
// Subtract in double before scaling, including across opposite ends of a log.
namespace SfmTimePixels
{
inline double Ticks( DmeTime_t t ) { return double( t.GetTenthsOfMS() ); }
inline double Span( DmeTime_t start, DmeTime_t end ) { return Ticks(end) - Ticks(start); }

inline int Pixel( double x, RoundStyle_t style = ROUND_NEAREST )
{
    if ( x <= INT_MIN / 2 ) return INT_MIN / 2;
    if ( x >= INT_MAX / 2 ) return INT_MAX / 2;
    if ( x != x ) return 0;
    if ( style == ROUND_UP ) return int( ceil(x) );
    if ( style == ROUND_DOWN ) return int( floor(x) );
    if ( style == ROUND_ZERO ) return int(x);
    return int( floor(x + 0.5) );
}

inline DmeTime_t Time( double ticks )
{
    if ( ticks <= Ticks(DMETIME_MINTIME) ) return DMETIME_MINTIME;
    if ( ticks >= Ticks(DMETIME_MAXTIME) ) return DMETIME_MAXTIME;
    if ( ticks != ticks ) return DmeTime_t(0);
    return DmeTime_t( int(floor(ticks + 0.5)) );
}

inline DmeTime_t FromPixel( int x, double origin, double secondsPerPixel )
{
    if ( x <= INT_MIN / 2 ) return DMETIME_MINTIME;
    if ( x >= INT_MAX / 2 ) return DMETIME_MAXTIME;
    return Time( (double(x) - origin) * (10000.0 * secondsPerPixel) );
}

inline int ToPixel( DmeTime_t t, double origin, double secondsPerPixel )
{
    if ( t == DMETIME_MINTIME ) return INT_MIN / 2;
    if ( t == DMETIME_MAXTIME ) return INT_MAX / 2;
    return Pixel( secondsPerPixel > 0 ? origin + Ticks(t) / (10000.0 * secondsPerPixel) : origin );
}

inline int Width( DmeTime_t start, DmeTime_t end, double secondsPerPixel )
{
    return secondsPerPixel > 0 ? Pixel( Span(start,end) / (10000.0 * secondsPerPixel) ) : 0;
}
}
