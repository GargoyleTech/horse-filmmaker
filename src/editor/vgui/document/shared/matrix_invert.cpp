#include "mathlib/mathlib.h"

// DECOMP: soft=MatrixUniformScale,MatrixInvertWithScale,VectorInverseTransformWithScale
float MatrixUniformScale(const matrix3x4_t &matrix);

static inline void InvertScaledMatrix(const matrix3x4_t &matrix, matrix3x4_t &inverse)
{
    matrix3x4_t normalized;
    MatrixCopy(matrix, normalized);
    const float scale = MatrixUniformScale(normalized);
    const float inverseSquareScale = 1.0f / (scale * scale);
    if (inverseSquareScale != 1.0f) {
        for (int row = 0; row < 3; ++row)
            for (int column = 0; column < 3; ++column)
                normalized[row][column] *= inverseSquareScale;
    }
    MatrixInvert(normalized, inverse);
}

void MatrixInvertWithScale(const matrix3x4_t &matrix, matrix3x4_t &inverse)
{
    InvertScaledMatrix(matrix, inverse);
}

void VectorInverseTransformWithScale(const Vector &point, const matrix3x4_t &matrix, Vector &out)
{
    matrix3x4_t inverse;
    InvertScaledMatrix(matrix, inverse);
    VectorTransform(point.Base(), inverse, out.Base());

    Vector roundTrip;
    VectorTransform(out.Base(), matrix, roundTrip.Base());
}
