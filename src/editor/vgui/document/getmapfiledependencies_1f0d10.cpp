// Workshop upload dependency helpers (stock 0x1ee320-0x1f0d10): string tests, shader lookup, the VMT patch
// expansion copied from materialsystem/cmaterial.cpp, and the material / model / pcf / map dependency walkers.
#include "tier1/utlvector.h"
#include "tier1/strtools.h"
#include "tier1/utlsymbol.h"
#include "tier1/utlstring.h"
#include "tier1/KeyValues.h"
#include "tier1/utlsymbollarge.h"
#include "tier1/utlmap.h"
#include "filesystem.h"
#include "tier2/tier2.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/ishader.h"
#include "datamodel/idatamodel.h"
#include "datamodel/dmelement.h"
#include "datamodel/dmattributevar.h"
#include "movieobjects/dmeparticlesystemdefinition.h"
#include "engine/ivmodelinfo.h"
#include "datacache/imdlcache.h"
#include "studio.h"
#include "optimize.h"
#include "materialsystem/imaterial.h"
#include "tier3/tier3.h"
#include "toolutils/enginetools_int.h"
#include "animation_logic/dmepuppet.h"
#include "tier1/interface.h"

extern IFileSystem *g_pFileSystem;

// tier1 template (this tree's strtools.h lacks it); same declaration as dialogs_qt/workshopupload.h.
template < size_t maxLenInChars > int V_sprintf_safe( char ( &pDest )[ maxLenInChars ], const char *pFormat, ... );

// DECOMP: soft
bool IsSkippedTexture_1ee320( const char *pTextureName );
bool IsSkippedMaterial_1ee370( const char *pMaterialName );
bool CleanupFilename_1ee3d0( char *pOut, const char *pFileName, const char *pDir, const char *pExt, int nMaxLen );
IShader *FindShader_R_1ee430( const char *pShaderName, CUtlSymbolTable &visited, int nShaderCount, IShader **ppShaders );
IShader *FindShader_1ee4e0( const char *pShaderName );
const ShaderParamInfo_t *FindShaderParam_1ee570( IShader *pShader, const char *pParamName );
bool IsCubemapTexture_1ee9c0( const char *pMapDir, const char *pTextureName );
bool IsMapPatchMaterial_1eeaa0( const char *pMapDir, const char *pMaterialName );
KeyValues *LoadVMT_1efc00( const char *pFileName, const char *pPathID );
bool GetMaterialFileDependencies_1efcb0( const char *pMaterialName, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk );
bool GetMaterialDependencies_1f0020( const char *pMaterialName, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk );
bool GetParticleDefinitionDependencies_1f0200( CDmElement *pDefinition, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk );
bool GetModelDependencies_1f0320( const char *pModelName, CUtlSymbolTable *pModels, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk );
bool GetModelDependencies_1f0680( const char *pModelName, CUtlSymbolTable *pModels, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk );
bool GetPCFDependencies_1f07d0( const char *pPCFFile, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk );
// SFM's studioloddata_t is 0x1c bytes (portal2's studio.h has 0x20): the first four fields agree.
struct SoftDepsLODData_t
{
	studiomeshdata_t *m_pMeshData;
	float m_SwitchPoint;
	int numMaterials;
	IMaterial **ppMaterials;
	int m_nUnk10[ 3 ];
};
struct SoftDepsHWData_t
{
	int m_RootLOD;
	int m_NumLODs;
	SoftDepsLODData_t *m_pLODs;
	int m_NumStudioMeshes;
};
bool FindPCFForParticleSystem_1f0990( const char *pParticleSystemName, char *pPCFFile, int nMaxLen );
class SoftDepsParticleDef : public CDmeParticleSystemDefinition
{
public:
	CUtlSymbolLarge GetNameSymbol() const { return m_Name.CDmaVar< CUtlSymbolLarge >::Get(); }
};
bool GetMapFileDependencies_1f0d10( const char *pMapName, CUtlSymbolTable *pModels, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk );
// bsppack.dll's IBSPPACK003 (public/ibsppack.h; its typedefs live in utils/common/bsplib.h): GetBSPDependants is slot 9.
class ISoftDepsBSPPack
{
public:
	virtual void Slot0_00000000() = 0;
	virtual void Slot1_00000001() = 0;
	virtual void Slot2_00000002() = 0;
	virtual void Slot3_00000003() = 0;
	virtual void Slot4_00000004() = 0;
	virtual void Slot5_00000005() = 0;
	virtual void Slot6_00000006() = 0;
	virtual void Slot7_00000007() = 0;
	virtual void Slot8_00000008() = 0;
	virtual bool GetBSPDependants( IFileSystem *pFileSystem, const char *pBSPFilename, CUtlVector< CUtlString > *pList ) = 0;
};
// CUtlVector< CUtlString > whose destructor stock calls out of line (0x87160).
class SoftDepsStringVector : public CUtlVector< CUtlString >
{
public:
	~SoftDepsStringVector() = default;
};
// DECOMP: endsoft

bool IsSkippedTexture_1ee320( const char *pTextureName )
{
	if ( StringAfterPrefix( pTextureName, "_rt_" ) || !V_stricmp( pTextureName, "env_cubemap" ) || !V_stricmp( pTextureName, "dev/dev_monitor" ) )
		return true;
	return false;
}

bool IsSkippedMaterial_1ee370( const char *pMaterialName )
{
	if ( !V_stricmp( pMaterialName, "nodraw" ) || !V_stricmp( pMaterialName, "toolsskip" ) ||
		!V_stricmp( pMaterialName, "materials\\nodraw.vmt" ) || !V_stricmp( pMaterialName, "materials\\toolsskip.vmt" ) )
		return true;
	return false;
}

bool CleanupFilename_1ee3d0( char *pOut, const char *pFileName, const char *pDir, const char *pExt, int nMaxLen )
{
	if ( !StringAfterPrefix( pFileName, pDir ) )
	{
		V_snprintf( pOut, nMaxLen, "%s/%s", pDir, pFileName );
	}
	else
	{
		V_strncpy( pOut, pFileName, nMaxLen );
	}
	V_SetExtension( pOut, pExt, nMaxLen );
	return V_RemoveDotSlashes( pOut, '\\' );
}

IShader *FindShader_R_1ee430( const char *pShaderName, CUtlSymbolTable &visited, int nShaderCount, IShader **ppShaders )
{
	for ( int i = 0; i < nShaderCount; ++i )
	{
		IShader *pShader = ppShaders[ i ];
		if ( !pShader )
			continue;
		if ( V_stricmp( pShaderName, pShader->GetName() ) )
			continue;
		if ( visited.Find( pShader->GetName() ) != UTL_INVAL_SYMBOL )
			continue;

		const char *pFallback = pShader->GetFallbackShader( NULL );
		if ( pFallback )
		{
			visited.AddString( pShader->GetName() );
			IShader *pFallbackShader = FindShader_R_1ee430( pFallback, visited, nShaderCount, ppShaders );
			if ( pFallbackShader )
				return pFallbackShader;
		}
		return pShader;
	}
	return NULL;
}

IShader *FindShader_1ee4e0( const char *pShaderName )
{
	int nCount = g_pMaterialSystem->ShaderCount();
	IShader **ppShaders = (IShader**)_alloca( nCount * sizeof( IShader* ) );
	nCount = g_pMaterialSystem->GetShaders( 0, nCount, ppShaders );
	CUtlSymbolTable visited( 0, 16, false );
	return FindShader_R_1ee430( pShaderName, visited, nCount, ppShaders );
}

const ShaderParamInfo_t *FindShaderParam_1ee570( IShader *pShader, const char *pParamName )
{
	int nCount = pShader->GetParamCount();
	for ( int i = 0; i < nCount; ++i )
	{
		const ShaderParamInfo_t &info = pShader->GetParamInfo( i );
		if ( !V_stricmp( info.m_pName, pParamName ) )
			return &info;
	}
	return NULL;
}

//-----------------------------------------------------------------------------
// VMT parser (materialsystem/cmaterial.cpp)
//-----------------------------------------------------------------------------
void InsertKeyValues( KeyValues& dst, KeyValues& src, bool bCheckForExistence, bool bRecursive = false )
{
	KeyValues *pSrcVar = src.GetFirstSubKey();
	while( pSrcVar )
	{
		if ( !bCheckForExistence || dst.FindKey( pSrcVar->GetName() ) )
		{
			switch( pSrcVar->GetDataType() )
			{
			case KeyValues::TYPE_STRING:
				dst.SetString( pSrcVar->GetName(), pSrcVar->GetString() );
				break;
			case KeyValues::TYPE_INT:
				dst.SetInt( pSrcVar->GetName(), pSrcVar->GetInt() );
				break;
			case KeyValues::TYPE_FLOAT:
				dst.SetFloat( pSrcVar->GetName(), pSrcVar->GetFloat() );
				break;
			case KeyValues::TYPE_PTR:
				dst.SetPtr( pSrcVar->GetName(), pSrcVar->GetPtr() );
				break;
			case KeyValues::TYPE_NONE:
				{
					// Subkey. Recurse.
					KeyValues *pNewDest = dst.FindKey( pSrcVar->GetName(), true );
					Assert( pNewDest );
					InsertKeyValues( *pNewDest, *pSrcVar, bCheckForExistence, true );
				}
				break;
			}
		}
		pSrcVar = pSrcVar->GetNextKey();
	}

	if ( bRecursive && !dst.GetFirstSubKey() )
	{
		// Insert a dummy key to an empty subkey to make sure it doesn't get removed
		dst.SetInt( "__vmtpatchdummy", 1 );
	}

	if( bCheckForExistence )
	{
		for( KeyValues *pScan = dst.GetFirstTrueSubKey(); pScan; pScan = pScan->GetNextTrueSubKey() )
		{
			KeyValues *pTmp = src.FindKey( pScan->GetName() );
			if( !pTmp )
				continue;
			// make sure that this is a subkey.
			if( pTmp->GetDataType() != KeyValues::TYPE_NONE )
				continue;
			InsertKeyValues( *pScan, *pTmp, bCheckForExistence );
		}
	}
}

void ApplyPatchKeyValues( KeyValues &keyValues, KeyValues &patchKeyValues )
{
	KeyValues *pInsertSection = patchKeyValues.FindKey( "insert" );
	KeyValues *pReplaceSection = patchKeyValues.FindKey( "replace" );

	if ( pInsertSection )
	{
		InsertKeyValues( keyValues, *pInsertSection, false );
	}

	if ( pReplaceSection )
	{
		InsertKeyValues( keyValues, *pReplaceSection, true );
	}
}

void MergeKeyValues( KeyValues &srcKeys, KeyValues &destKeys )
{
	for( KeyValues *pKV = srcKeys.GetFirstValue(); pKV; pKV = pKV->GetNextValue() )
	{
		switch( pKV->GetDataType() )
		{
		case KeyValues::TYPE_STRING:
			destKeys.SetString( pKV->GetName(), pKV->GetString() );
			break;
		case KeyValues::TYPE_INT:
			destKeys.SetInt( pKV->GetName(), pKV->GetInt() );
			break;
		case KeyValues::TYPE_FLOAT:
			destKeys.SetFloat( pKV->GetName(), pKV->GetFloat() );
			break;
		case KeyValues::TYPE_PTR:
			destKeys.SetPtr( pKV->GetName(), pKV->GetPtr() );
			break;
		}
	}
	for( KeyValues *pKV = srcKeys.GetFirstTrueSubKey(); pKV; pKV = pKV->GetNextTrueSubKey() )
	{
		KeyValues *pDestKV = destKeys.FindKey( pKV->GetName(), true );
		MergeKeyValues( *pKV, *pDestKV );
	}
}

void AccumulatePatchKeyValues( KeyValues &srcKeyValues, KeyValues &patchKeyValues )
{
	KeyValues *pDestInsertSection = patchKeyValues.FindKey( "insert" );
	if ( pDestInsertSection == NULL )
	{
		pDestInsertSection = new KeyValues( "insert" );
		patchKeyValues.AddSubKey( pDestInsertSection );
	}

	KeyValues *pDestReplaceSection = patchKeyValues.FindKey( "replace" );
	if ( pDestReplaceSection == NULL )
	{
		pDestReplaceSection = new KeyValues( "replace" );
		patchKeyValues.AddSubKey( pDestReplaceSection );
	}

	KeyValues *pSrcInsertSection = srcKeyValues.FindKey( "insert" );
	if ( pSrcInsertSection )
	{
		MergeKeyValues( *pSrcInsertSection, *pDestInsertSection );
	}

	KeyValues *pSrcReplaceSection = srcKeyValues.FindKey( "replace" );
	if ( pSrcReplaceSection )
	{
		MergeKeyValues( *pSrcReplaceSection, *pDestReplaceSection );
	}
}

bool IsCubemapTexture_1ee9c0( const char *pMapDir, const char *pTextureName )
{
	char pTemp[ MAX_PATH ];
	V_strncpy( pTemp, pTextureName, sizeof( pTemp ) );
	V_FixSlashes( pTemp, '\\' );
	V_strlower( pTemp );
	const char *pName = StringAfterPrefix( pTemp, pMapDir );
	if ( !pName )
		return false;
	++pName;
	if ( !V_stricmp( pName, "cubemapdefault.hdr.vtf" ) || !V_stricmp( pName, "cubemapdefault.vtf" ) )
		return true;
	int x, y, z;
	if ( sscanf_s( pName, "c%d_%d_%d.vtf", &x, &y, &z ) == 3 )
		return true;
	return false;
}

bool IsMapPatchMaterial_1eeaa0( const char *pMapDir, const char *pMaterialName )
{
	char pTemp[ MAX_PATH ];
	V_strncpy( pTemp, pMaterialName, sizeof( pTemp ) );
	V_FixSlashes( pTemp, '\\' );
	V_strlower( pTemp );
	const char *pName = StringAfterPrefix( pTemp, pMapDir );
	if ( !pName )
		return false;

	const char *p = pName + V_strlen( pName ) - 1;
	while ( *p != '_' )
	{
		if ( p == pName )
			return false;
		--p;
	}
	--p;
	while ( *p != '_' )
	{
		if ( p == pName )
			return false;
		--p;
	}
	if ( !V_stricmp( p, "_wvt_patch.vmt" ) )
		return true;
	int nDepth;
	if ( sscanf_s( p, "_depth_%d.vmt", &nDepth ) == 1 )
		return true;
	--p;
	while ( *p != '_' )
	{
		if ( p == pName )
			return false;
		--p;
	}
	int x, y, z;
	return ( sscanf_s( p, "_%d_%d_%d.vmt", &x, &y, &z ) == 3 ) ? true : false;
}

bool AccumulateRecursiveVmtPatches( KeyValues &patchKeyValuesOut, KeyValues **ppBaseKeyValuesOut, const KeyValues& keyValues, const char *pPathID, CUtlVector<FileNameHandle_t> *pIncludes )
{
	if ( pIncludes )
	{
		pIncludes->Purge();
	}

	patchKeyValuesOut.Clear();

	if ( V_stricmp( keyValues.GetName(), "patch" ) != 0 )
	{
		// Not a patch file, nothing to do
		if ( ppBaseKeyValuesOut )
		{
			// flag to the caller that the passed in keyValues are in fact final non-patch values
			*ppBaseKeyValuesOut = NULL;
		}
		return true;
	}

	KeyValues *pCurrentKeyValues = keyValues.MakeCopy();

	// Recurse down through all patch files:
	int nCount = 0;
	while( ( nCount < 10 ) && ( V_stricmp( pCurrentKeyValues->GetName(), "patch" ) == 0 ) )
	{
		// Accumulate the new patch keys from this file
		AccumulatePatchKeyValues( *pCurrentKeyValues, patchKeyValuesOut );

		// Load the included file
		const char *pIncludeFileName = pCurrentKeyValues->GetString( "include" );

		if ( pIncludeFileName == NULL )
		{
			// A patch file without an include key? Not good...
			Warning( "VMT patch file has no $include key - invalid!\n" );
			break;
		}

		CUtlString includeFileName( pIncludeFileName ); // copy off the string before we clear the keyvalues it lives in
		pCurrentKeyValues->Clear();
		bool bSuccess = pCurrentKeyValues->LoadFromFile( g_pFullFileSystem, includeFileName, pPathID );
		if( bSuccess )
		{
			if ( pIncludes )
			{
				// Remember that we included this file for the pure server stuff.
				pIncludes->AddToTail( g_pFullFileSystem->FindOrAddFileName( includeFileName ) );
			}
		}
		else
		{
			pCurrentKeyValues->deleteThis();
			Warning( "Failed to load $include VMT file (%s)\n", pIncludeFileName );
			return false;
		}

		nCount++;
	}

	if ( ppBaseKeyValuesOut )
	{
		*ppBaseKeyValuesOut = pCurrentKeyValues;
	}
	else
	{
		pCurrentKeyValues->deleteThis();
	}

	if( nCount >= 10 )
	{
		Warning( "Infinite recursion in patch file?\n" );
	}
	return true;
}

bool ExpandPatchFile( KeyValues& keyValues, KeyValues &patchKeyValues, const char *pPathID, CUtlVector<FileNameHandle_t> *pIncludes )
{
	KeyValues *pNonPatchKeyValues = NULL;
	bool bSuccess = AccumulateRecursiveVmtPatches( patchKeyValues, &pNonPatchKeyValues, keyValues, pPathID, pIncludes );
	if ( !bSuccess )
	{
		return false;
	}

	if ( pNonPatchKeyValues != NULL )
	{
		// We're dealing with a patch file. Apply accumulated patches to final vmt
		ApplyPatchKeyValues( *pNonPatchKeyValues, patchKeyValues );
		keyValues = *pNonPatchKeyValues;
		pNonPatchKeyValues->deleteThis();
	}
	return true;
}

KeyValues *LoadVMT_1efc00( const char *pFileName, const char *pPathID )
{
	KeyValues *pKeyValues = new KeyValues( "vmt" );
	if ( !pKeyValues->LoadFromFile( g_pFullFileSystem, pFileName, "GAME" ) )
	{
		pKeyValues->deleteThis();
		return NULL;
	}
	if ( !V_stricmp( pKeyValues->GetName(), "patch" ) )
	{
		if ( !ExpandPatchFile( *pKeyValues, *new KeyValues( "vmt_patches" ), pPathID, NULL ) )
		{
			pKeyValues->deleteThis();
			return NULL;
		}
	}
	return pKeyValues;
}

bool GetMaterialFileDependencies_1efcb0( const char *pMaterialName, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk )
{
	if ( !pMaterials && !pTextures )
		return true;

	if ( !pMaterialName || !*pMaterialName )
		return false;


	KeyValues *pKeyValues = LoadVMT_1efc00( pMaterialName, "GAME" );
	if ( pKeyValues )
	{
		const char *pShaderName = pKeyValues->GetName();







		if ( !V_stricmp( pShaderName, "patch" ) )
			return false;

		IShader *pShader = FindShader_1ee4e0( pShaderName );
		if ( !pShader )
		{
			Warning( "Cannot find shader '%s' for material '%s'!\n", pShaderName, pMaterialName );
			return false;
		}

		for ( KeyValues *pVar = pKeyValues->GetFirstValue(); pVar; pVar = pVar->GetNextValue() )
		{
			if ( pVar->GetDataType() != KeyValues::TYPE_STRING )
				continue;

			const char *pVarName = pVar->GetName();
			if ( StringAfterPrefix( pVarName, "360?" ) )
				continue;
			const char *pSRGB = StringAfterPrefix( pVarName, "srgb?" );
			if ( pSRGB )
			{
				pVarName = pSRGB;
			}

			const char *pValue = pVar->GetString();
			if ( V_stricmp( pVarName, "include" ) && V_stricmp( pVarName, "$bottommaterial" ) && V_stricmp( pVarName, "$crackmaterial" ) &&
				V_stricmp( pVarName, "$fallbackmaterial" ) && V_stricmp( pVarName, "$underwateroverlay" ) )
			{
				const ShaderParamInfo_t *pParam = FindShaderParam_1ee570( pShader, pVarName );
				if ( !pParam )
				{
					if ( pVarName[0] != '%' && V_stricmp( pVarName, "$surfaceprop" ) && V_stricmp( pVarName, "$clientshader" ) )
					{
						Warning( "Material %s has var referencing non-existent shader param %s!\n", pMaterialName, pVarName );
					}
					continue;
				}

				if ( pParam->m_Type != SHADER_PARAM_TYPE_MATERIAL )
				{
					if ( pParam->m_Type != SHADER_PARAM_TYPE_TEXTURE )
						continue;
					if ( !pTextures )
						continue;
					if ( bRecurse && IsSkippedTexture_1ee320( pValue ) )
						continue;

					char pTextureName[ MAX_PATH ];
					if ( CleanupFilename_1ee3d0( pTextureName, pValue, "materials", "vtf", MAX_PATH ) )
					{
						pTextures->AddString( pTextureName );
					}
					else
					{
						Warning( "Unable to clean up filename: '%s'\n", pValue );
						if ( bUnk )
						{
							pKeyValues->deleteThis();
							return false;
						}
					}
					continue;
				}
			}

			bool bOk = GetMaterialDependencies_1f0020( pValue, pMaterials, pTextures, bRecurse, bUnk );
			if ( bUnk && !bOk )
				return false;
		}

		pKeyValues->deleteThis();












	}
	else
	{
		if ( !bRecurse || !IsSkippedMaterial_1ee370( pMaterialName ) )
		{
			Warning( "Unable to load material %s\n", pMaterialName );
			if ( bUnk )
				return false;
		}
	}
	return true;


















}

bool GetMaterialDependencies_1f0020( const char *pMaterialName, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk )
{
	if ( !pMaterials && !pTextures )
		return true;

	char pFileName[ MAX_PATH ];
	if ( !CleanupFilename_1ee3d0( pFileName, pMaterialName, "materials", "vmt", MAX_PATH ) )
	{
		Warning( "Unable to clean up filename: '%s'\n", pMaterialName );
		return false;
	}

	if ( bRecurse && IsSkippedMaterial_1ee370( pFileName ) )
		return true;

	if ( pMaterials )
	{
		if ( pMaterials->Find( pFileName ).IsValid() )
			return true;
		pMaterials->AddString( pFileName );
	}

	return GetMaterialFileDependencies_1efcb0( pFileName, pMaterials, pTextures, bRecurse, bUnk );
}

bool GetParticleDefinitionDependencies_1f0200( CDmElement *pDefinition, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk )
{
	if ( !pMaterials && !pTextures )
		return true;

	if ( !pDefinition )
		return false;

	if ( !GetMaterialDependencies_1f0020( pDefinition->GetValueString( "material" ), pMaterials, pTextures, bRecurse, bUnk ) && bUnk )
		return false;

	const CDmrElementArrayConst< CDmeParticleFunction > children( pDefinition, "children" );
	int nCount = children.Count();
	for ( int i = 0; i < nCount; ++i )
	{
		CDmeParticleChild *pChild = CastElement< CDmeParticleChild >( children[ i ] );
		if ( !pChild )
			continue;
		bool bOk = GetParticleDefinitionDependencies_1f0200( pChild->m_Child.GetElement(), pMaterials, pTextures, bRecurse, bUnk );
		if ( bUnk && !bOk )
			return false;
	}
	return true;
}

bool GetModelDependencies_1f0680( const char *pModelName, CUtlSymbolTable *pModels, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk )
{
	if ( !pModels && !pMaterials && !pTextures )
		return true;

	char pFileName[ MAX_PATH ];
	if ( !CleanupFilename_1ee3d0( pFileName, pModelName, "models", "mdl", MAX_PATH ) )
	{
		Warning( "Unable to clean up filename: '%s'\n", pModelName );
		return false;
	}

	if ( pModels )
	{
		if ( pModels->Find( pFileName ).IsValid() )
			return true;
		pModels->AddString( pFileName );
	}

	return GetModelDependencies_1f0320( pFileName, pModels, pMaterials, pTextures, bRecurse, bUnk );
}

bool GetPCFDependencies_1f07d0( const char *pPCFFile, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk )
{
	if ( !pMaterials && !pTextures )
		return true;

	CDmElement *pRoot;
	if ( g_pDataModel->RestoreFromFile( pPCFFile, "GAME", "pcf", &pRoot, CR_FORCE_COPY ) == DMFILEID_INVALID )
	{
		Warning( "Encountered an error reading file \"%s\"!\n", pPCFFile );
		return false;
	}

	const CDmrElementArrayConst< CDmeParticleSystemDefinition > definitions( pRoot, "particleSystemDefinitions" );
	int nCount = definitions.Count();
	for ( int i = 0; i < nCount; ++i )
	{
		bool bOk = GetParticleDefinitionDependencies_1f0200( definitions[ i ], pMaterials, pTextures, bRecurse, bUnk );
		if ( bUnk && !bOk )
		{
			g_pDataModel->RemoveFileId( pRoot->GetFileId() );
			return false;
		}
	}

	g_pDataModel->RemoveFileId( pRoot->GetFileId() );
	return true;
}

bool GetModelDependencies_1f0320( const char *pModelName, CUtlSymbolTable *pModels, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk )
{
	if ( !pModels && !pMaterials && !pTextures )
		return true;

	if ( !pModelName || !*pModelName )
		return false;

	const model_t *pModel = ((ISFMModelInfo *)modelinfoclient)->FindOrLoadModel( pModelName );
	if ( !pModel )
		return false;

	MDLHandle_t hMDL = ((ISFMModelInfo *)modelinfoclient)->GetCacheHandle( pModel );
	if ( hMDL == MDLHANDLE_INVALID )
		return false;

	bool bOk = true;
	if ( pModels )
	{
		studiohdr_t *pStudioHdr = ((ISFMMDLCache *)g_pMDLCache)->LockStudioHdr( hMDL );
		if ( pStudioHdr )
		{
			if ( pStudioHdr->numbodyparts > 0 )
			{
				char pVVDName[ MAX_PATH ];
				V_strncpy( pVVDName, pModelName, MAX_PATH );
				V_SetExtension( pVVDName, ".vvd", MAX_PATH );
				pModels->AddString( pVVDName );
				{
					char pVTXName[ MAX_PATH ];
					V_strncpy( pVTXName, pModelName, MAX_PATH );
					V_SetExtension( pVTXName, ".dx90.vtx", MAX_PATH );
					pModels->AddString( pVTXName );
				}
			}

			if ( pStudioHdr->numincludemodels > 0 )
			{
				for ( int i = 0; i < pStudioHdr->numincludemodels; ++i )
				{
					mstudiomodelgroup_t *pGroup = pStudioHdr->pModelGroup( i );
					char pIncludeName[ MAX_PATH ];
					if ( CleanupFilename_1ee3d0( pIncludeName, pGroup->pszName(), "models", "mdl", MAX_PATH ) )
					{
						pModels->AddString( pIncludeName );
					}
					else
					{
						Warning( "Unable to clean up filename: '%s'\n", pGroup->pszName() );
						bOk = false;
						if ( bUnk )
							break;
					}
				}
			}
			((ISFMMDLCache *)g_pMDLCache)->UnlockStudioHdr( hMDL );
		}
		else
		{
			bOk = false;
		}
	}

	if ( pMaterials || pTextures )
	{
		SoftDepsHWData_t *pHardwareData = (SoftDepsHWData_t *)g_pMDLCache->GetHardwareData( hMDL );
		if ( pHardwareData )
		{
			for ( int nLod = 0; nLod < pHardwareData->m_NumLODs; ++nLod )
			{
				SoftDepsLODData_t *pLOD = &pHardwareData->m_pLODs[ nLod ];
				for ( int j = 0; j < pLOD->numMaterials; ++j )
				{
					IMaterial *pMaterial = pLOD->ppMaterials[ j ];
					if ( !pMaterial )
						continue;
					bOk = !V_stristr( pMaterial->GetName(), "error" ) && bOk &&
						GetMaterialDependencies_1f0020( pMaterial->GetName(), pMaterials, pTextures, bRecurse, bUnk );
					if ( bUnk && !bOk )
						break;
				}
				if ( bUnk && !bOk )
					break;
			}
		}
		else
		{
			bOk = false;
		}
	}

	if ( !bUnk )
		return true;
	return bOk;
}

bool FindPCFForParticleSystem_1f0990( const char *pParticleSystemName, char *pPCFFile, int nMaxLen )
{
	if ( !pParticleSystemName || !*pParticleSystemName )
		return false;

	static CUtlMap< CUtlSymbolLarge, CUtlSymbolLarge > s_ParticleDefToPCF( DefLessFunc( CUtlSymbolLarge ) );
	if ( s_ParticleDefToPCF.Count() == 0 )
	{
		FileFindHandle_t hFind;
		for ( const char *pFileName = g_pFullFileSystem->FindFirstEx( "particles/*.pcf", "GAME", &hFind ); pFileName; pFileName = g_pFullFileSystem->FindNext( hFind ) )
		{
			if ( g_pFullFileSystem->FindIsDirectory( hFind ) )
				continue;

			char pPCFPath[ MAX_PATH ];
			V_snprintf( pPCFPath, sizeof(pPCFPath), "particles/%s", pFileName );

			CDmElement *pRoot;
			if ( g_pDataModel->RestoreFromFile( pPCFPath, "GAME", "pcf", &pRoot, CR_FORCE_COPY ) == DMFILEID_INVALID )
			{
				Warning( "Encountered an error reading file \"%s\"!\n", pPCFPath );
				continue;
			}

			CUtlSymbolLarge pcfSymbol = g_pDataModel->GetSymbol( pPCFPath );
			const CDmrElementArrayConst< CDmeParticleSystemDefinition > definitions( pRoot, "particleSystemDefinitions" );
			int nCount = definitions.Count();
			for ( int i = 0; i < nCount; ++i )
			{
				SoftDepsParticleDef *pDef = static_cast< SoftDepsParticleDef * >( definitions[ i ] );
				CUtlSymbolLarge defSymbol = pDef->GetNameSymbol();
				unsigned short nIndex = s_ParticleDefToPCF.Find( defSymbol );
				if ( nIndex != s_ParticleDefToPCF.InvalidIndex() )
				{
					Warning( "Particle definition %s found in multiple PCF files! (%s and %s)!\n", defSymbol.String(), pPCFPath, s_ParticleDefToPCF[ nIndex ].String() );
				}
				else
				{
					s_ParticleDefToPCF.Insert( defSymbol, pcfSymbol );
				}
			}

			g_pDataModel->RemoveFileId( pRoot->GetFileId() );
		}
		g_pFullFileSystem->FindClose( hFind );
	}

	unsigned short nIndex = s_ParticleDefToPCF.Find( g_pDataModel->GetSymbol( pParticleSystemName ) );
	if ( nIndex == s_ParticleDefToPCF.InvalidIndex() )
		return false;

	V_strncpy( pPCFFile, s_ParticleDefToPCF[ nIndex ].String(), nMaxLen );
	return true;
}

bool GetMapFileDependencies_1f0d10( const char *pMapName, CUtlSymbolTable *pModels, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk )
{
	if ( !pModels && !pMaterials && !pTextures )
		return true;

	char pMapMaterialDir[ MAX_PATH ];
	V_ComposeFileName( "materials", pMapName, pMapMaterialDir, MAX_PATH );
	V_StripExtension( pMapMaterialDir, pMapMaterialDir, MAX_PATH );
	V_strlower( pMapMaterialDir );

	CSysModule *pModule = g_pFileSystem->LoadModule( "bsppack" );
	ISoftDepsBSPPack *pBSPPack = NULL;
	if ( pModule )
	{
		CreateInterfaceFn factory = Sys_GetFactory( pModule );
		if ( factory )
			pBSPPack = ( ISoftDepsBSPPack * )factory( "IBSPPACK003", NULL );
		if ( !pBSPPack )
			Sys_UnloadModule( pModule );
	}

	if ( !pBSPPack )
	{
		Warning( "Can't load bsppack.dll\n" );
		return false;
	}





	bool bOk = true;






		SoftDepsStringVector files;


		pBSPPack->GetBSPDependants( g_pFullFileSystem, pMapName, &files );

		for ( int i = 0; i < files.Count(); ++i )
		{
			const char *pFileName = files[ i ].Get();
			if ( !pFileName || !*pFileName )
				continue;

			char pExt[ MAX_PATH ];
			V_ExtractFileExtension( pFileName, pExt, MAX_PATH );
			if ( !V_stricmp( pExt, "mdl" ) )
			{
				bOk = GetModelDependencies_1f0680( pFileName, pModels, pMaterials, pTextures, bRecurse, bUnk );
			}
			else if ( !V_stricmp( pExt, "vmt" ) )
			{
				if ( !pMaterials && !pTextures )
					continue;
				if ( bRecurse && IsMapPatchMaterial_1eeaa0( pMapMaterialDir, pFileName ) )
					continue;
				bOk = GetMaterialDependencies_1f0020( pFileName, pMaterials, pTextures, bRecurse, bUnk );
			}
			else if ( !V_stricmp( pExt, "vtf" ) )
			{
				if ( !pTextures )
					continue;
				if ( bRecurse && ( IsSkippedTexture_1ee320( pFileName ) || IsCubemapTexture_1ee9c0( pMapMaterialDir, pFileName ) ) )
					continue;
				char pTextureName[ MAX_PATH ];
				if ( CleanupFilename_1ee3d0( pTextureName, pFileName, "materials", "vtf", MAX_PATH ) )
				{
					pTextures->AddString( pTextureName );
				}
				else
				{
					Warning( "Unable to clean up filename: '%s'\n", pFileName );
					bOk = false;
				}
			}
			else if ( V_stricmp( pExt, "ani" ) && V_stricmp( pExt, "vhv" ) )
			{
				Warning( "Unexpected asset type '%s' found for asset '%s'. Continuing...\n", pExt, pFileName );
			}

			if ( bUnk && !bOk )
				break;
		}

		g_pFileSystem->UnloadModule( pModule );













	if ( bUnk )
		return bOk;
	return true;







}
