#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialsystem.h"

extern IMaterialSystem *g_pMaterialSystem;

// The offsets below are the fields read by the stock particle collection
// flag query. The rest of each SDK class is outside this routine.
class CParticleDefinitionFlagView
{
public:
	char reserved[12];
	int flags;
	char beforeMaterial[0x23c];
	IMaterial *material;
};

class CParticleCollection
{
public:
	bool ComputeFlag14();
	bool ComputeCameraSpaceMaterial();

private:
	char beforeDefinition[0x60];
	CParticleDefinitionFlagView *definition;
	char beforeNext[0x24];
	CParticleCollection *next;
	char beforeChildren[0x18];
	CParticleCollection *children;
	char beforeFlags[0x2ac];
	unsigned char flags;
};

bool CParticleCollection::ComputeFlag14()
{
	if ( !definition )
		return false;
	if ( definition->flags & 0x4000 )
		return true;
	for ( CParticleCollection *child = children; child; child = child->next )
	{
		if ( child->ComputeFlag14() )
			return true;
	}
	return false;
}

bool CParticleCollection::ComputeCameraSpaceMaterial()
{
	if ( !definition )
		return false;
	if ( g_pMaterialSystem )
	{
		IMaterial *material = definition->material;
		if ( material && material->GetMaterialVarFlag( MATERIAL_VAR_ENVMAPCAMERASPACE ) )
			return true;
	}
	for ( CParticleCollection *child = children; child; child = child->next )
	{
		if ( child->flags & 0x20 )
			return true;
	}
	return false;
}
