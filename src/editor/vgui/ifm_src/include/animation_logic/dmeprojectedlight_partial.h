// CDmeProjectedLight (SFM-only movieobjects element; RTTI .?AVCDmeProjectedLight@@, factory at 0xbc209c).
// Partial declaration: only the name and the base chain are used here (as a parameter type). Replace with the
// elements cluster's header once one exists.
#ifndef ANIMLOGIC_DMEPROJECTEDLIGHT_PARTIAL_H
#define ANIMLOGIC_DMEPROJECTEDLIGHT_PARTIAL_H
#pragma once
#include "movieobjects/dmelight.h"

class CDmeProjectedLight : public CDmePointLight
{
public:
	// the DEFINE_ELEMENT type symbol (stock ?m_classType@CDmeProjectedLight@@0VCUtlSymbolLarge@@A = 0xeff5f0)
	static CUtlSymbolLarge GetStaticTypeSymbol() { return m_classType; }
private:
	static CUtlSymbolLarge m_classType;
};

#endif
