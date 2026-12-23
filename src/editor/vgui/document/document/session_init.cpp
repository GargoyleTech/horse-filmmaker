#include "sfmobjects/sfmsession.h"
#include "movieobjects/dmeclip.h"
#include "movieobjects/dmetrack.h"
#include "movieobjects/dmecamera.h"


void CSFMSession::Init()
{
    m_hRoot = NULL;
    CDmElement *pRoot = CreateElement<CDmElement>( "session", DMFILEID_INVALID, NULL );
    if ( !pRoot ) return;
    m_hRoot = pRoot;
    CDmeFilmClip *pFilmClip = CreateElement<CDmeFilmClip>( "sequence", pRoot->GetFileId() );
    pFilmClip->SetDuration( DmeTime_t( 60.0f ) );
    pFilmClip->CreateBookmarkSet( "Default Set" );
    CDmeTrack *pTrack = pFilmClip->FindOrCreateFilmTrack();
    { CDmeFilmClip *pShot = CreateElement<CDmeFilmClip>( "shot1", pRoot->GetFileId() );
    pTrack->AddClip( pShot );
    pShot->SetDuration( DmeTime_t( 60.0f ) );
    pShot->CreateBookmarkSet( "Default Set" );
    }
    pRoot->SetValue( "activeClip", pFilmClip );
    pRoot->AddAttributeElementArray<CDmElement>( "miscBin" );
    pRoot->AddAttributeElementArray<CDmeCamera>( "cameraBin" );
    pRoot->AddAttributeElementArray<CDmeClip>( "clipBin" );
    CDmrElementArray<> clipBin( pRoot, "clipBin" );
    clipBin.AddToTail( pFilmClip );
    CreateSessionSettings();
}


