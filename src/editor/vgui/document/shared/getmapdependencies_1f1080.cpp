// c9: map dependency entry 0x1f1080 (workshop upload dependency TU, after 0x1f0d10).
#include "tier1/strtools.h"
#include "tier1/utlsymbol.h"
#include "tier0/dbg.h"

// DECOMP: soft
bool GetMapFileDependencies_1f0d10( const char *pMapName, CUtlSymbolTable *pModels, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk );
bool GetMapDependencies_1f1080( const char *pMapName, CUtlSymbolTable *pMaps, CUtlSymbolTable *pModels, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk );
// DECOMP: endsoft

bool GetMapDependencies_1f1080( const char *pMapName, CUtlSymbolTable *pMaps, CUtlSymbolTable *pModels, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk )
{
	if ( !pMaps && !pModels && !pMaterials && !pTextures )
		return true;

	char szPath[ MAX_PATH ];
	if ( !StringAfterPrefix( pMapName, "maps" ) )
	{
		V_snprintf( szPath, sizeof( szPath ), "%s/%s", "maps", pMapName );
	}
	else
	{
		V_strncpy( szPath, pMapName, sizeof( szPath ) );
	}
	V_SetExtension( szPath, "bsp", sizeof( szPath ) );
	if ( !V_RemoveDotSlashes( szPath, CORRECT_PATH_SEPARATOR ) )
	{
		Warning( "Unable to clean up filename: '%s'\n", pMapName );
		return false;
	}

	if ( pMaps )
	{
		if ( pMaps->Find( szPath ).IsValid() )
			return true;
		pMaps->AddString( szPath );
	}

	return GetMapFileDependencies_1f0d10( szPath, pModels, pMaterials, pTextures, bRecurse, bUnk );
}
