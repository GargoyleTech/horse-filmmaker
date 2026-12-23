#include "datamodel/dmelement.h"

template<> CDmElement *CDmElement::GetValueElement<CDmElement>( const char * ) const;

#include "sfmobjects/sfmsession.h"
#include "movieobjects/dmeanimationset.h"

// DECOMP: soft=CSFMSession::CreateProgressiveRefinementSettings
void CSFMSession::CreateRenderSettings( CDmElement *settings )
{
    settings->AddAttribute( "renderSettings", AT_ELEMENT );
    CDmElement *render = settings->GetValueElement<CDmElement>( "renderSettings" );
    if ( !render )
    {
        render = CreateElement<CDmElement>( "renderSettings", settings->GetFileId() );
        settings->SetValue( "renderSettings", render );
    }

    render->InitValue( "frameRate", 24.0f );
    render->InitValue( "lightAverage", 0 );
    render->InitValue( "modelLod", 0 );
    render->InitValue( "engineCameraEffects", false );
    render->InitValue( "ambientOcclusionMode", 1 );
    render->InitValue( "showAmbientOcclusion", 0 );
    render->InitValue( "drawGameRenderablesMask", 0xd8 );
    render->InitValue( "drawToolRenderablesMask", 0xf );
    render->InitValue( "toneMapScale", 1.0f );
    CreateProgressiveRefinementSettings( render );
}

void CSFMSession::CreateSharedPresetGroupSettings( CDmElement *settings )
{
    CDmElement *shared = settings->GetValueElement<CDmElement>( "sharedPresetGroupSettings" );
    if ( !shared )
    {
        shared = CreateElement<CDmElement>( "sharedPresetGroupSettings", settings->GetFileId() );
        settings->SetValue( "sharedPresetGroupSettings", shared );
    }
    shared->AddAttributeElementArray<CDmePresetGroupInfo>( "presetGroupInfos" );
}
