#undef GetCurrentTime
#include "movieobjects/dmechannel.h"
DmeTime_t CDmeChannel::GetCurrentTime() const
{
	return m_TimeState.m_tCurrentTime;
}
