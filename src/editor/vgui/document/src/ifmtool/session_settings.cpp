#include "datamodel/dmelement.h"

template<> CDmElement *CDmElement::GetValueElement<CDmElement>( const char * ) const;

#include "sfmobjects/sfmsession.h"
#include "sfmobjects/dmegrapheditorstate.h"
#include "movieobjects/dmeanimationset.h"
#include "movieobjects/dmetimeselection.h"

template<> CDmElement *CreateElement<CDmElement>( const char *, DmFileId_t, const DmObjectId_t * );
template<> CDmeTimeSelection *CreateElement<CDmeTimeSelection>( const char *, DmFileId_t, const DmObjectId_t * );
template<> CDmeGraphEditorState *CreateElement<CDmeGraphEditorState>( const char *, DmFileId_t, const DmObjectId_t * );
template<> CDmeProceduralPresetSettings *CreateElement<CDmeProceduralPresetSettings>(
    const char *, DmFileId_t, const DmObjectId_t * );

// DECOMP: soft=CSFMSession::CreateRenderSettings,CSFMSession::CreatePosterSettings,CSFMSession::CreateMovieSettings,CSFMSession::CreateSharedPresetGroupSettings
void CSFMSession::CreateSessionSettings()
{
    if ( !m_hRoot.Get() )
        return;

    CDmElement *settings = m_hRoot->GetValueElement<CDmElement>( "settings" );
    if ( !settings )
    {
        settings = CreateElement<CDmElement>( "sessionSettings", m_hRoot->GetFileId() );
        m_hRoot->SetValue( "settings", settings );
    }

    if ( !settings->HasAttribute( "timeSelection" ) )
    {
        CDmeTimeSelection *selection = CreateElement<CDmeTimeSelection>( "timeSelection", m_hRoot->GetFileId() );
        settings->SetValue( "timeSelection", selection );
    }

    if ( !settings->HasAttribute( "graphEditorState" ) )
    {
        CDmeGraphEditorState *graphState = CreateElement<CDmeGraphEditorState>( "graphEditorState", m_hRoot->GetFileId() );
        settings->SetValue( "graphEditorState", graphState );
    }

    if ( !settings->HasAttribute( "proceduralPresets" ) )
    {
        CDmeProceduralPresetSettings *presets = CreateElement<CDmeProceduralPresetSettings>(
            "proceduralPresets", m_hRoot->GetFileId() );
        settings->SetValue( "proceduralPresets", presets );
    }

    CreateRenderSettings( settings );
    CreatePosterSettings( settings );
    CreateMovieSettings( settings );
    CreateSharedPresetGroupSettings( settings );
}
