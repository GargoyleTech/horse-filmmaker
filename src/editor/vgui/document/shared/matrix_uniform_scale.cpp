#include "mathlib/mathlib.h"

// DECOMP: soft=MatrixUniformScale
float MatrixUniformScale(const matrix3x4_t &matrix)
{
    Vector x, y, z;
    MatrixGetColumn(matrix, 0, x);
    MatrixGetColumn(matrix, 1, y);
    MatrixGetColumn(matrix, 2, z);

    const float a = x.Length(), b = y.Length(), c = z.Length();
    return static_cast<float>(pow(a * b * c, 1.0f / 3.0f));
}
