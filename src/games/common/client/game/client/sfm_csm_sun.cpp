#include "cbase.h"
#include "igamesystem.h"
#include "mapentities_shared.h"
#include "sfm_csm_sun.h"

#include "tier0/memdbgon.h"

namespace
{
// CS:GO gets both entities from its server DLL. SFM may use any game profile,
// so read the BSP directly, once per level, before the entity lump is discarded.
bool ReadSun( const char *entities, SfmCsmSun &sun )
{
	// Match CCascadeLight's automatic entity for maps without env_cascade_light.
	QAngle cascadeAngles( 50, 43, 0 );
	QAngle envAngles( 0, 0, 0 );
	bool useEnvAngles = true;
	bool enabled = true;
	bool haveLight = false;
	sun.distance = 400.0f;

	char value[MAPKEY_MAXLENGTH];
	while ( ( entities = MapEntity_ParseToken( entities, value ) ) != NULL )
	{
		if ( Q_strcmp( value, "{" ) )
			return false;
		if ( MapEntity_ExtractValue( entities, "classname", value ) )
		{
			if ( !Q_stricmp( value, "light_environment" ) )
			{
				// CEnvLight::KeyValue takes _light even during HDR rendering.
				// Brightness is a separate integer, often much larger than 255.
				int r, g, b, brightness;
				if ( MapEntity_ExtractValue( entities, "_light", value ) &&
					sscanf( value, "%d %d %d %d", &r, &g, &b, &brightness ) == 4 &&
					(unsigned)r <= 255 && (unsigned)g <= 255 && (unsigned)b <= 255 && brightness > 0 )
				{
					sun.color.Init( GammaToLinearFullRange( r / 255.0f ),
						GammaToLinearFullRange( g / 255.0f ), GammaToLinearFullRange( b / 255.0f ) );
					// CCSMParallelSplit::Update compensates for normalized bump weights.
					sun.color *= ( brightness / 255.0f ) * 3.0f;
					haveLight = true;
					envAngles.Init();
					if ( MapEntity_ExtractValue( entities, "angles", value ) )
						sscanf( value, "%*f %f", &envAngles.y );
					if ( MapEntity_ExtractValue( entities, "pitch", value ) )
						envAngles.x = -V_atof( value );
				}
			}
			else if ( !Q_stricmp( value, "env_cascade_light" ) )
			{
				if ( MapEntity_ExtractValue( entities, "StartDisabled", value ) )
					enabled = !V_atoi( value );
				if ( MapEntity_ExtractValue( entities, "uselightenvangles", value ) )
					useEnvAngles = V_atoi( value ) != 0;
				if ( MapEntity_ExtractValue( entities, "maxshadowdistance", value ) )
					sun.distance = V_atof( value );
				QAngle angles;
				if ( MapEntity_ExtractValue( entities, "angles", value ) &&
					sscanf( value, "%f %f %f", &angles.x, &angles.y, &angles.z ) == 3 &&
					angles != vec3_angle )
					cascadeAngles = angles;
			}
		}
		entities = MapEntity_SkipToNextEntity( entities, value );
	}

	if ( !haveLight || !enabled || !IsFinite( sun.distance ) || sun.distance <= 0 )
		return false;
	AngleVectors( useEnvAngles ? envAngles : cascadeAngles, &sun.direction );
	return sun.direction.IsValid();
}

class CSfmCsmSunSystem : public CAutoGameSystem
{
public:
	CSfmCsmSunSystem() : CAutoGameSystem( "SfmCsmSun" ), m_valid( false ) {}

	void LevelInitPreEntity() override
	{
		// The engine sets this while loading the world lighting lump.
		ConVarRef mapData( "sfm_csm_map_data", true );
		m_valid = mapData.IsValid() && mapData.GetInt() != 0 &&
			ReadSun( engine->GetMapEntitiesString(), m_sun );
		if ( m_valid )
			DevMsg( "CSM sun: direction %.3f %.3f %.3f, color %.3f %.3f %.3f, distance %.1f\n",
				m_sun.direction.x, m_sun.direction.y, m_sun.direction.z,
				m_sun.color.x, m_sun.color.y, m_sun.color.z, m_sun.distance );
	}

	void LevelShutdownPreEntity() override { m_valid = false; }

	SfmCsmSun m_sun;
	bool m_valid;
};

CSfmCsmSunSystem s_sun;
}

bool SfmGetCsmSun( SfmCsmSun &sun )
{
	if ( !s_sun.m_valid )
		return false;
	sun = s_sun.m_sun;
	return true;
}
