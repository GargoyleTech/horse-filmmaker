%module mathlib
%{
#include "mathlib/vector.h"
%}
class Vector {
public:
    float x, y, z;
    Vector();
    Vector(float x, float y, float z);
    void Init(float x=0, float y=0, float z=0);
    float LengthSqr() const;
    float Dot(const Vector &other) const;
};
class QAngle {
public:
    float x, y, z;
    QAngle();
    QAngle(float x, float y, float z);
};
