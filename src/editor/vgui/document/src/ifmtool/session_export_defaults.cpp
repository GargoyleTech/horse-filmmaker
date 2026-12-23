#include "datamodel/dmelement.h"

template<> CDmElement *CDmElement::GetValueElement<CDmElement>( const char * ) const;

#include "sfmobjects/sfmsession.h"

void CSFMSession::CreatePosterSettings( CDmElement *settings )
{
    CDmElement *poster = settings->GetValueElement<CDmElement>( "posterSettings" );
    if ( !poster )
    {
        poster = CreateElement<CDmElement>( "posterSettings", settings->GetFileId() );
        settings->SetValue( "posterSettings", poster );
    }

    poster->InitValue( "width", 1920 );
    poster->InitValue( "height", 1080 );
    poster->InitValue( "DPI", 300 );
    poster->InitValue( "units", 0 );
    poster->InitValue( "constrainAspect", true );
    poster->InitValue( "heightInPixels", true );
    poster->InitValue( "widthInPixels", true );
}

void CSFMSession::CreateMovieSettings( CDmElement *settings )
{
    CDmElement *movie = settings->GetValueElement<CDmElement>( "movieSettings" );
    if ( !movie )
    {
        movie = CreateElement<CDmElement>( "movieSettings", settings->GetFileId() );
        settings->SetValue( "movieSettings", movie );
    }

    movie->InitValue( "videoTarget", 6 );
    movie->InitValue( "audioTarget", 2 );
    movie->InitValue( "stereoscopic", false );
    movie->InitValue( "stereoSingleFile", false );
    movie->InitValue( "clearDecals", false );
    movie->InitValue( "width", 1280 );
    movie->InitValue( "height", 720 );
    movie->InitValue( "filename", "" );
}

void CSFMSession::CreateProgressiveRefinementSettings( CDmElement *render )
{
    CDmElement *refinement = render->GetValueElement<CDmElement>( "ProgressiveRefinement" );
    if ( !refinement )
    {
        refinement = CreateElement<CDmElement>( "ProgressiveRefinementSettings", render->GetFileId() );
        render->SetValue( "ProgressiveRefinement", refinement );
    }

    refinement->InitValue( "on", true );
    refinement->InitValue( "useDepthOfField", true );
    refinement->InitValue( "overrideDepthOfFieldQuality", false );
    refinement->InitValue( "overrideDepthOfFieldQualityValue", 1 );
    refinement->InitValue( "useMotionBlur", true );
    refinement->InitValue( "overrideMotionBlurQuality", false );
    refinement->InitValue( "overrideMotionBlurQualityValue", 1 );
    refinement->InitValue( "useAntialiasing", true );
    refinement->InitValue( "overrideShutterSpeed", false );
    refinement->InitValue( "overrideShutterSpeedValue", 1.0f / 48.0f );
}
