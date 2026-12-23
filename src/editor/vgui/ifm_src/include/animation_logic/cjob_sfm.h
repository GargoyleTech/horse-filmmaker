// SFM-shaped CJob / IThreadPool (vstdlib/jobthread.h) for the out-of-line CJob::WaitForFinishAndRelease
// in ifm.dll (stock 0x2f1760). SFM's IThreadPool has two extra virtuals before YieldWait( CJob ** ): the
// job overload is slot 13 (+0x34), where the portal2 header has it at slot 11. Do not include with
// vstdlib/jobthread.h.
#ifndef ANIMLOGIC_CJOB_SFM_H
#define ANIMLOGIC_CJOB_SFM_H

#include "tier0/platform.h"

class CJob;

enum SoftJobStatus_SFM_t
{
	SOFTJOB_STATUS_PENDING = 1,
	SOFTJOB_STATUS_INPROGRESS = 2,
	SOFTJOB_STATUS_UNSERVICED = 4,
};

#define SOFT_TW_TIMEOUT 0x102

// DECOMP: soft
abstract_class SoftIThreadPool_SFM
{
public:
	virtual void Slot0() = 0;
	virtual void Slot1() = 0;
	virtual void Slot2() = 0;
	virtual void Slot3() = 0;
	virtual void Slot4() = 0;
	virtual void Slot5() = 0;
	virtual void Slot6() = 0;
	virtual void Slot7() = 0;
	virtual void Slot8() = 0;
	virtual void Slot9() = 0;
	virtual void Slot10() = 0;
	virtual void Slot11() = 0;
	virtual void Slot12() = 0;
	virtual int YieldWait( CJob **, int nJobs, bool bWaitAll, unsigned timeout ) = 0;
};
// DECOMP: endsoft

extern "C" __declspec( dllimport ) SoftIThreadPool_SFM *g_pThreadPool;

class CJob
{
public:
	virtual int AddRef() = 0;
	virtual int Release() = 0;

	bool IsFinished() const { return ( m_status != SOFTJOB_STATUS_PENDING && m_status != SOFTJOB_STATUS_INPROGRESS && m_status != SOFTJOB_STATUS_UNSERVICED ); }
	bool WaitForFinish( uint32 dwTimeout );
	bool WaitForFinishAndRelease( uint32 dwTimeout );

	int m_nRefs;
	int m_nUnknown8;
	int m_status;
};

#endif
