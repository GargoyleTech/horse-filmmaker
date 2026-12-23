#include "ifmtool/ifmtool_panels.h"
#include "datamodel/dmelement.h"
#include "movieobjects/dmetimeselection.h"

struct SessionRootHandle
{
    char precedingFields[0x80];
    DmElementHandle_t root;
};

// DECOMP: soft=CIFMTool::GetSessionTimeSelection
CDmeTimeSelection *CIFMTool::GetSessionTimeSelection()
{
    const SessionRootHandle *session = reinterpret_cast<const SessionRootHandle *>( m_pElementPropertiesChoices );
    if ( session && g_pDataModel->GetElement( session->root ) )
    {
        CDmElement *root = g_pDataModel->GetElement( session->root );
        CDmElement *settings = root->GetValueElement<CDmElement>( "settings" );
        if ( settings )
            return settings->GetValueElement<CDmeTimeSelection>( "timeSelection" );
    }
    return NULL;
}
