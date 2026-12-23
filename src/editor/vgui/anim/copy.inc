bool Unk_72d240( CDmeAnimationSet **ppAnimSet, CDmeDag **ppDag, CDmeChannelsClip **ppChannelsClip, CDmeChannelsClip **ppOtherChannelsClip, CUtlVector< CDmeRig * > *pRigs )
{
	if ( !*ppAnimSet && !*ppDag && !*ppChannelsClip )
		return false;

	CUtlVector< CDmElement * > elements( 0, 16 );
	elements.AddToTail( *ppAnimSet );
	elements.AddToTail( *ppDag );
	elements.AddToTail( *ppChannelsClip );
	elements.AddToTail( *ppOtherChannelsClip );
	int nRigs = pRigs->Count();
	for ( int i = 0; i < nRigs; ++i )
	{
		elements.AddToTail( pRigs->Element( i ) );
	}

	CUtlVector< CDmElement * > copies( 0, 4 );
	CopyElements( elements, copies, TD_DEEP, false );
 if(copies.Count()!=elements.Count()) return false;

	*ppAnimSet = CastElement< CDmeAnimationSet >( copies[ 0 ] );
	*ppDag = CastElement< CDmeDag >( copies[ 1 ] );
	*ppChannelsClip = CastElement< CDmeChannelsClip >( copies[ 2 ] );
	*ppOtherChannelsClip = CastElement< CDmeChannelsClip >( copies[ 3 ] );
	for ( int i = 0; i < nRigs; ++i )
	{
		pRigs->Element( i ) = CastElement< CDmeRig >( copies[ 4 + i ] );
	}
	return true;
}