%module tier1
%{
#include "tier1/timeutils.h"
// As in tier1/timeutils.cpp, without linking the standalone DataModel.
int DmeTime_t::RoundSecondsToTMS(float s) { return (int)floor(10000.0f*s+0.5f); }
int DmeTime_t::RoundSecondsToTMS(double s) { return (int)floor(10000.0*s+0.5); }
%}
class DmeTime_t {
public:
    DmeTime_t();
    explicit DmeTime_t(int tms);
    explicit DmeTime_t(double seconds);
    bool IsValid() const;
    static DmeTime_t InvalidTime();
    static DmeTime_t MinTime();
    static DmeTime_t MaxTime();
    static DmeTime_t MinTimeDelta();
    int GetTenthsOfMS() const;
    void SetTenthsOfMS(int tms);
    float GetSeconds() const;
    void SetSeconds(float seconds);
};
