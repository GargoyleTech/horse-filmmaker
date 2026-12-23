#include "sfmobjects/sfmsession.h"
#include "movieobjects/dmecamera.h"
#include "movieobjects/dmegamemodel.h"
#include "studio.h"
void CSFMSession::SetRoot( CDmElement *pRoot )
{
	m_hRoot = pRoot;
}


//-----------------------------------------------------------------------------
// Creates a new (empty) session
//-----------------------------------------------------------------------------
CDmeGameModel *CSFMSession::CreateEditorGameModel( studiohdr_t *hdr, const Vector &vecOrigin, Quaternion &qOrientation )
{
	char pBaseName[ 256 ];
	Q_FileBase( hdr->pszName(), pBaseName, sizeof( pBaseName ) );

	char pGameModelName[ 256 ];
	Q_snprintf( pGameModelName, sizeof( pGameModelName ), "%s_GameModel", pBaseName );
	CDmeGameModel *pGameModel = CreateElement< CDmeGameModel >( pGameModelName, m_hRoot->GetFileId() );

	char pRelativeModelsFileName[MAX_PATH];
	Q_ComposeFileName( "models", hdr->pszName(), pRelativeModelsFileName, sizeof(pRelativeModelsFileName) );
	pGameModel->SetValue( "modelName", pRelativeModelsFileName );

	CDmeTransform *pTransform = pGameModel->GetTransform();
	if ( pTransform )
	{
		pTransform->SetPosition( vecOrigin );
		pTransform->SetOrientation( qOrientation );
	}

	// create, connect and cache each bone's pos and rot channels
	pGameModel->AddBones( hdr, 0, hdr->numbones );
	return pGameModel;
}
  

