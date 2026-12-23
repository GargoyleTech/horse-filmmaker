// CDmxAnimConverterBase / CDmxAnimToV1DmxAnim (stock 0x1d89b0-0x1de0c0): the "Export Taunt
// Animation" .dmx exporter. Only the RTTI class names are facts; everything else is a guess.
#ifndef ANIMLOGIC_DMXANIMCONVERTER_H
#define ANIMLOGIC_DMXANIMCONVERTER_H
#pragma once

#include "tier1/utlmemory.h"
#include "tier1/utlvector.h"
#include "mathlib/vector.h"
#include "tier1/timeutils.h"

class CDmxAnimConverterBase
{
public:
	// slot 0, stock 0x4007b0 (folded)
	virtual bool Slot0_4007b0( int a1 ) = 0;
	// slot 1, stock 0x1d89b0: file extension
	virtual const char *Slot1_1d89b0() = 0;
};

class CDmxAnimToV1DmxAnim : public CDmxAnimConverterBase
{
public:
	virtual bool Slot0_4007b0( int a1 );
	virtual const char *Slot1_1d89b0();
};

// DECOMP: soft
// 0x24-byte struct destroyed at 0x1d89c0 (two CUtlMemory blocks with an int between them).
struct SoftDmxAnimMemPair_t
{
	~SoftDmxAnimMemPair_t();
	int m_nUnk0;
	CUtlMemory< int > m_Memory4;
	int m_nUnk10;
	CUtlMemory< int > m_Memory14;
	int m_nUnk20;
};

// 0x1d8870 / 0x1d88d0: CDmxAttribute-style GetArray< T >() with the vector stored in place at +4
// (type check against AT_QUATERNION_ARRAY / AT_VECTOR3_ARRAY, static empty vector otherwise).
struct SoftDmxAnimValues_t
{
	int m_nType;
	CUtlVector< int > m_Data;		// +0x4 (really CUtlVector< Quaternion > or < Vector >)

	const CUtlVector< Quaternion > &Unk_1d8870() const;
	const CUtlVector< Vector > &Unk_1d88d0() const;
};

// 0x1d8ff0 / 0x1d90e0: a sampled channel: values at +0x10, sample times at +0x54.
struct SoftDmxAnimChannel_t
{
	char m_pad0[ 0x10 ];
	SoftDmxAnimValues_t m_Values;	// +0x10
	char m_pad28[ 0x54 - 0x28 ];
	CUtlVector< DmeTime_t > m_Times;	// +0x54

	bool Unk_1d8ff0( DmeTime_t time, Quaternion &qOut ) const;
	bool Unk_1d90e0( DmeTime_t time, Vector &vOut ) const;
};
// DECOMP: endsoft

#endif
