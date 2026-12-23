// The dialog TU's other callees of the constructor, defined before it as in stock (they steer the inline budget):
// SetText (0xf9850), HasExtractedResults (0xf9c80) and OnUpdateUI (0xf9e70), copied from dialogs_qt/extractphonemes.cpp
// and rewritten on the member view.
void ExtractPhonemesWorkItem_Soft::SetText_f9850( const char *pText )
{
	if ( !m_hWorkElement.Get() )
		return;

	CDisableUndoScopeGuard guard;
	m_hWorkElement->AddAttribute( "text", AT_STRING );
	m_hWorkElement->SetValueFromString( "text", pText );
}

bool CQExtractPhonemesDialogView_Soft::HasExtractedResults()
{
	for ( int i = 0; i < m_WorkItems.Count(); ++i )
	{
		const ExtractPhonemesWorkItem_Soft &item = m_WorkItems[ i ];
		if ( !item.m_hWorkElement.Get() )
			return false;

		CDmrElementArrayConst<> results( item.m_hWorkElement->GetAttribute( "results" ) );
		if ( !results.IsValid() || results.Count() == 0 )
			return false;
	}
	return true;
}

void CQExtractPhonemesDialogView_Soft::OnUpdateUI()
{
	m_ui.wipeComboBox->setEnabled( m_ui.treeWidget->topLevelItemCount() > 1 );
	bool bEnable = m_ui.filterComboBox->itemData( m_ui.filterComboBox->currentIndex(), Qt::UserRole ) == 2;
	m_ui.samplerateLabel->setEnabled( bEnable );
	m_ui.sampleRateLineEdit->setEnabled( bEnable );
	m_ui.filterSizeLabel->setEnabled( bEnable );
	m_ui.filterSizeLineEdit->setEnabled( bEnable );
	m_ui.extractButton->setEnabled( true );
	m_ui.reapplyButton->setEnabled( HasExtractedResults() );
}
