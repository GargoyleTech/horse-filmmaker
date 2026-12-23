#pragma once
#include "mathlib/ssemath.h"

// The same generator as RandSIMD, with state that can live alongside a
// recorded effect instead of depending on the next available worker slot.
class SIMDRandStreamContext
{
    fltx4 m_RandY[55];
    fltx4 *m_pRand_J, *m_pRand_K;
public:
    SIMDRandStreamContext() = default;
    SIMDRandStreamContext( const SIMDRandStreamContext & ) = delete;
    SIMDRandStreamContext &operator=( const SIMDRandStreamContext & ) = delete;
    void Seed( uint32 seed );
    fltx4 RandSIMD();
};

class CScopedSIMDRandStream
{
    SIMDRandStreamContext *previous;
public:
    explicit CScopedSIMDRandStream( SIMDRandStreamContext &stream );
    ~CScopedSIMDRandStream();
    CScopedSIMDRandStream( const CScopedSIMDRandStream & ) = delete;
    CScopedSIMDRandStream &operator=( const CScopedSIMDRandStream & ) = delete;
};
