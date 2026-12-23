class CGraphEditorFramerate_Soft
{
public:
	void SetFramerate_5d700( DmeFramerate_t framerate );
};
struct DmeLog_TimeSelectionSet_Soft : public DmeLog_TimeSelection_t
{
	void SetTimeSelection( const CDmeTimeSelection &ts, DmeTime_t curtime );
};
class SoftTimeHelper_165ad0
{
public:
	DmeTime_t PixelToTime_165180( int nPixel );
};
class CQSFMController
{
public:
	DmeTime_t GetTimestripTimePerWidth_9cb10();
	bool GetHeadLocked_9bb30();				// hard fact 0x9bb30
	void SetHeadLocked_9b9b0( bool bLocked );	// hard fact 0x9b9b0
};
struct SoftAnimControlRec_2a16a0
{
	CDmeChannel *GetChannel_119310( int nType, int *pComponents );	// 0x119310
	DmElementHandle_t m_hElement;
};
struct SoftAnimSelData_2a16a0
{
	CDmeFilmClip *GetFilmClip_52210();	// 0x52210 (ICF getter)
	char m_pad0[ 0x50 ];
	CUtlVector< SoftAnimControlRec_2a16a0 * > m_Controls;	// +0x50 (count +0x5c)
};
class SoftSessionTarget_2a16a0
{
public:
	SoftAnimSelData_2a16a0 *GetAnimationSetEditorController_5c2e60();	// 0x5c2e60
};
