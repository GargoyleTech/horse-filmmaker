#include "sfmobjects/sfmsession.h"
CSFMSession::CSFMSession() { m_hRoot = NULL; }
void CSFMSession::Shutdown() {
    if ( m_hRoot.Get() ) {
        if ( m_hRoot->GetFileId() != DMFILEID_INVALID ) {
            g_pDataModel->RemoveFileId( m_hRoot->GetFileId() );
            m_hRoot = NULL;
        }
    }
}
