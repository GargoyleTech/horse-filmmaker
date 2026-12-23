#include "datamodel/dmelement.h"
#include "datamodel/dmattributevar.h"

bool UpdateGameParticleSystem( CDmElement *element );

bool UpdateSceneParticleSystems( CDmElement *element )
{
	const static CUtlSymbolLarge gameParticleType = g_pDataModel->GetSymbol( "DmeGameParticleSystem" );
	if ( element )
	{
		if ( element->GetType() == gameParticleType && !UpdateGameParticleSystem( element ) )
			return false;

		const CDmrElementArray<CDmElement> children( element, "children" );
		const int childCount = children.Count();
		for ( int i = 0; i < childCount; ++i )
		{
			if ( !UpdateSceneParticleSystems( children[i] ) )
				return false;
		}
	}
	return true;
}

bool UpdateFilmParticleSystems( CDmElement *element )
{
	const static CUtlSymbolLarge filmClipType = g_pDataModel->GetSymbol( "DmeFilmClip" );
	if ( element->GetType() == filmClipType )
	{
		if ( !UpdateSceneParticleSystems( element->GetValueElement<CDmElement>( "scene" ) ) )
			return false;
	}
	return true;
}
