#pragma once

#include "datamodel/dmelement.h"

// Only the DataModel factory's static class-type symbol is needed by Set.
class CDmeGameParticleSystem
{
public:
    static CUtlSymbolLarge GetStaticTypeSymbol() { return m_classType; }

private:
    static CUtlSymbolLarge m_classType;
};
