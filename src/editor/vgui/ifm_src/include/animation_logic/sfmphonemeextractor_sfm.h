// CSFMPhonemeExtractor as compiled into ifm.dll (vftable 0xbc28f4). Layout and method set follow
// hl2_src sfmobjects/sfmphonemeextractor.cpp; the SFM build extends the private helpers.
#ifndef ANIMLOGIC_SFMPHONEMEEXTRACTOR_SFM_H
#define ANIMLOGIC_SFMPHONEMEEXTRACTOR_SFM_H
#pragma once
#include "sfmobjects/sfmphonemeextractor.h"
#include "tier1/utlvector.h"
#include "tier1/utldict.h"

class CUtlBuffer;
class CDmePreset;
class CDmElement;
class CDmeChannelsClip;
class CDmeLog;
class CDmePresetGroup;
class CBasePhonemeTag;
#include "tier1/timeutils.h"

// DECOMP: soft
// The CUtlDict< CDmePreset *, unsigned short > phoneme -> preset dictionary of BuildPhonemeToPresetMapping: its
// template names are hard facts at the folded donor copy 0x3c4370, so the stock copy (0x745940...) is spelled with
// this stand-in value type (utldict_phoneme.cpp / utldict_phoneme_soft.txt).
struct SoftPhonemeDictValue_t;
// DECOMP: endsoft
typedef CUtlDict< SoftPhonemeDictValue_t *, unsigned short > PhonemeToPresetDict_t;

struct Extractor
{
	PE_APITYPE apitype;
	CSysModule *module;
	IPhonemeExtractor *extractor;
};

class CSFMPhonemeExtractor : public ISFMPhonemeExtractor
{
public:
	CSFMPhonemeExtractor();

	virtual bool Init();
	virtual void Shutdown();
	virtual int GetAPICount();
	virtual void GetAPIInfo( int index, CUtlString *pPrintName, PE_APITYPE *pAPIType );
	virtual void Extract( const PE_APITYPE &apiType, ExtractDesc_t &info, bool bWritePhonemesToWavFiles );
	virtual void ReApply( ExtractDesc_t &info );
	virtual bool GetSentence( CDmeGameSound *gameSound, CSentence &sentence );

private:
	int FindExtractor( PE_APITYPE type );
	bool GetWaveFormat( const char *filename, CUtlBuffer *pFormat, int *pDataSize, CSentence &sentence, bool &bGotSentence );
	void LogPhonemes( int nItemIndex, ExtractDesc_t &info );
// DECOMP: soft
	// stock 0x748ab0 (hl2_src BuildPhonemeToPresetMapping; the dict value is really CDmePreset *)
	void BuildPhonemeToPresetMapping( const CUtlVector< CBasePhonemeTag * > &stream, CDmeAnimationSet *pSet, CDmePresetGroup *pPresetGroup, PhonemeToPresetDict_t &phonemeToPresetDict );
	// SFM signatures of the hl2_src helpers (control element lists instead of LogPreview_t dicts)
	void WriteCurrentValuesIntoLogLayers( DmeTime_t tHeadPosition, const CUtlVector< CDmElement * > &controls );
	void WriteDefaultValuesIntoLogLayers( DmeTime_t tHeadPosition, const CUtlVector< CDmElement * > &controls );
	CDmeChannelsClip *FindFacialChannelsClip( const CUtlVector< CDmElement * > &controls );
	void BuildPhonemeLogList( const CUtlVector< CDmElement * > &controls, CUtlVector< CDmeLog * > &logs );
	void StampControlValueLogs( CDmePreset *preset, DmeTime_t tHeadPosition, float flIntensity, const CUtlVector< CDmElement * > &controls );
	void ClearInterstitialSpaces( CDmeChannelsClip *pChannelsClip, ExtractDesc_t &info );
// DECOMP: endsoft

	CUtlVector< Extractor > m_Extractors;
	int m_nCurrentExtractor;
};

#endif
