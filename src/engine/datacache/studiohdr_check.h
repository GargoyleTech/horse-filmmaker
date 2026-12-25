// Everything from the bone setup to the renderer walks a .mdl with the counts,
// offsets and indices stored in it. Check them once, before the header is cached.
namespace StudioHdrCheck
{
struct Range_t
{
	int start, end;
	static bool Less( const Range_t &a, const Range_t &b ) { return a.start < b.start; }
};

class CTables
{
public:
	CTables( const studiohdr_t *hdr ) : m_Base( (const byte *)hdr ), m_Bytes( hdr->length ), m_Unclaimed( hdr->length )
	{
		for ( m_TextEnd = m_Bytes; m_TextEnd > 0 && m_Base[m_TextEnd - 1]; --m_TextEnd ) {}
	}

	bool Fits( const void *owner, int offset, int64 count, int stride ) const
	{
		const int64 start = Pos( owner ) + offset;
		return !count || ( count > 0 && start >= 0 && start <= m_Bytes && count <= ( m_Bytes - start ) / stride );
	}

	// Track non-overlapping tables that loading mutates in place (bones, flex data).
	bool Claim( const void *owner, int offset, int count, int stride )
	{
		if ( !Fits( owner, offset, count, stride ) || int64( count ) * stride > m_Unclaimed )
			return false;
		if ( count )
		{
			Range_t range;
			range.start = int( Pos( owner ) + offset );
			range.end = range.start + count * stride;
			m_Unclaimed -= count * stride;
			m_Claimed.AddToTail( range );
		}
		return true;
	}

	bool Disjoint()
	{
		std::sort( m_Claimed.Base(), m_Claimed.Base() + m_Claimed.Count(), Range_t::Less );
		for ( int i = 1; i < m_Claimed.Count(); ++i )
			if ( m_Claimed[i].start < m_Claimed[i - 1].end )
				return false;
		return true;
	}

	bool Text( const void *owner, int offset ) const
	{
		const int64 start = Pos( owner ) + offset;
		return start >= 0 && start < m_TextEnd;
	}

private:
	int64 Pos( const void *p ) const { return (const byte *)p - m_Base; }

	const byte *m_Base;
	int m_Bytes, m_Unclaimed, m_TextEnd;
	CUtlVector<Range_t> m_Claimed;
};

static bool Holds( int count, int index )
{
	return index >= 0 && index < count;
}

// How a procedural bone follows the others, the solvers trust all of it
static bool Procedure( const CTables &file, const studiohdr_t *hdr, const mstudiobone_t *bone )
{
	const int bones = hdr->numbones;
	const void *data = bone->pProcedure();
	switch ( bone->proctype )
	{
	case STUDIO_PROC_AXISINTERP:
	{
		const mstudioaxisinterpbone_t *axis = (const mstudioaxisinterpbone_t *)data;
		return axis && file.Fits( axis, 0, 1, sizeof( *axis ) ) && bone->parent >= 0 && Holds( bones, axis->control ) && Holds( 3, axis->axis );
	}
	case STUDIO_PROC_QUATINTERP:
	{
		const mstudioquatinterpbone_t *quat = (const mstudioquatinterpbone_t *)data;
		return quat && file.Fits( quat, 0, 1, sizeof( *quat ) ) && bone->parent >= 0 && Holds( bones, quat->control ) &&
			quat->numtriggers > 0 && file.Fits( quat, quat->triggerindex, quat->numtriggers, sizeof( mstudioquatinterpinfo_t ) );
	}
	case STUDIO_PROC_AIMATBONE:
	case STUDIO_PROC_AIMATATTACH:
	{
		const mstudioaimatbone_t *aim = (const mstudioaimatbone_t *)data;
		return aim && file.Fits( aim, 0, 1, sizeof( *aim ) ) && Holds( bones, aim->parent ) &&
			Holds( bone->proctype == STUDIO_PROC_AIMATBONE ? bones : hdr->numlocalattachments, aim->aim );
	}
	case STUDIO_PROC_TWIST_MASTER:
	{
		const mstudiotwistbone_t *twist = (const mstudiotwistbone_t *)data;
		if ( !twist || !file.Fits( twist, 0, 1, sizeof( *twist ) ) || !Holds( bones, twist->m_nParentBone ) || !Holds( bones, twist->m_nChildBone ) ||
			 twist->m_nTargetCount > bones || !file.Fits( twist, twist->m_nTargetIndex, twist->m_nTargetCount, sizeof( mstudiotwistbonetarget_t ) ) )
			return false;
		for ( int i = 0; i < twist->m_nTargetCount; ++i )
			if ( !Holds( bones, twist->pTarget( i )->m_nBone ) )
				return false;
		return true;
	}
	case STUDIO_PROC_TWIST_SLAVE:
		return true;
	case STUDIO_PROC_POINT_CONSTRAINT:
	case STUDIO_PROC_ORIENT_CONSTRAINT:
	case STUDIO_PROC_AIM_CONSTRAINT:
	case STUDIO_PROC_PARENT_CONSTRAINT:
	{
		// The largest one, all of them begin with the slave and the targets
		const mstudioaimconstraint_t *constraint = (const mstudioaimconstraint_t *)data;
		if ( !constraint || !file.Fits( constraint, 0, 1, sizeof( *constraint ) ) ||
			 !file.Fits( constraint, constraint->m_nTargetIndex, constraint->m_nTargetCount, sizeof( mstudioconstrainttarget_t ) ) )
			return false;
		break;
	}
	}
	// The games test these bits only, so they take some other types for jiggle bones too
	return !( bone->proctype & STUDIO_PROC_JIGGLE ) || ( data && file.Fits( data, 0, 1, sizeof( mstudiojigglebone_t ) ) );
}

static bool Bones( CTables &file, const studiohdr_t *hdr )
{
	const int bones = hdr->numbones;
	if ( bones > MAXSTUDIOBONES || !file.Claim( hdr, hdr->boneindex, bones, sizeof( mstudiobone_t ) ) ||
		 !file.Fits( hdr, hdr->bonetablebynameindex, bones, 1 ) ||
		 !file.Claim( hdr, hdr->bonecontrollerindex, hdr->numbonecontrollers, sizeof( mstudiobonecontroller_t ) ) ||
		 !file.Claim( hdr, hdr->hitboxsetindex, hdr->numhitboxsets, sizeof( mstudiohitboxset_t ) ) ||
		 !file.Claim( hdr, hdr->localattachmentindex, hdr->numlocalattachments, sizeof( mstudioattachment_t ) ) ||
		 !file.Claim( hdr, hdr->ikchainindex, hdr->numikchains, sizeof( mstudioikchain_t ) ) )
		return false;
	for ( int i = 0; i < bones; ++i )
	{
		const mstudiobone_t *bone = hdr->pBone( i );
		if ( bone->parent < -1 || bone->parent >= i ||
			 !file.Text( bone, bone->sznameindex ) || !file.Text( bone, bone->surfacepropidx ) ||
			 !Procedure( file, hdr, bone ) ||
			 ( hdr->bonetablebynameindex && hdr->GetBoneTableSortedByName()[i] >= bones ) )
			return false;
	}
	for ( int i = 0; i < hdr->numhitboxsets; ++i )
	{
		const mstudiohitboxset_t *set = hdr->pHitboxSet( i );
		if ( !file.Text( set, set->sznameindex ) || !file.Claim( set, set->hitboxindex, set->numhitboxes, sizeof( mstudiobbox_t ) ) )
			return false;
		for ( int j = 0; j < set->numhitboxes; ++j )
			if ( !Holds( bones, set->pHitbox( j )->bone ) )
				return false;
	}
	for ( int i = 0; i < hdr->numlocalattachments; ++i )
	{
		const mstudioattachment_t *attachment = hdr->pLocalAttachment( i );
		if ( !file.Text( attachment, attachment->sznameindex ) || !Holds( bones, attachment->localbone ) )
			return false;
	}
	for ( int i = 0; i < hdr->numikchains; ++i )
	{
		const mstudioikchain_t *chain = hdr->pIKChain( i );
		// The solver uses the first three links without looking at the count
		if ( chain->numlinks < 3 || !file.Text( chain, chain->sznameindex ) ||
			 !file.Claim( chain, chain->linkindex, chain->numlinks, sizeof( mstudioiklink_t ) ) )
			return false;
		for ( int j = 0; j < chain->numlinks; ++j )
			if ( !Holds( bones, chain->pLink( j )->bone ) )
				return false;
	}
	return true;
}

// studiohdr2_t itself lies inside the file, that is checked before
static bool Header2( CTables &file, const studiohdr_t *hdr )
{
	if ( !hdr->studiohdr2index )
		return true;
	const studiohdr2_t *hdr2 = hdr->pStudioHdr2();
	if ( !file.Claim( hdr, hdr->studiohdr2index, 1, sizeof( studiohdr2_t ) ) ||
		 ( hdr2->sznameindex && !file.Text( hdr2, hdr2->sznameindex ) ) ||
		 !file.Claim( hdr, hdr2->srcbonetransformindex, hdr2->numsrcbonetransform, sizeof( mstudiosrcbonetransform_t ) ) ||
		 !file.Claim( hdr2, hdr2->m_nBoneFlexDriverIndex, hdr2->m_nBoneFlexDriverCount, sizeof( mstudioboneflexdriver_t ) ) )
		return false;
	for ( int i = 0; i < hdr2->numsrcbonetransform; ++i )
		if ( !file.Text( hdr->SrcBoneTransform( i ), hdr->SrcBoneTransform( i )->sznameindex ) )
			return false;
	for ( int i = 0; i < hdr2->m_nBoneFlexDriverCount; ++i )
	{
		const mstudioboneflexdriver_t *driver = hdr2->pBoneFlexDriver( i );
		if ( !Holds( hdr->numbones, driver->m_nBoneIndex ) ||
			 !file.Claim( driver, driver->m_nControlIndex, driver->m_nControlCount, sizeof( mstudioboneflexdrivercontrol_t ) ) )
			return false;
	}
	const mstudiolinearbone_t *linear = hdr2->pLinearBones();
	const int bones = hdr->numbones;
	return !linear ||
		( file.Fits( linear, 0, 1, sizeof( mstudiolinearbone_t ) ) && linear->numbones == bones &&
		  file.Fits( linear, linear->flagsindex, bones, sizeof( int ) ) &&
		  file.Fits( linear, linear->parentindex, bones, sizeof( int ) ) &&
		  file.Fits( linear, linear->posindex, bones, sizeof( Vector ) ) &&
		  file.Fits( linear, linear->quatindex, bones, sizeof( Quaternion ) ) &&
		  file.Fits( linear, linear->rotindex, bones, sizeof( RadianEuler ) ) &&
		  file.Fits( linear, linear->posetoboneindex, bones, sizeof( matrix3x4_t ) ) &&
		  file.Fits( linear, linear->posscaleindex, bones, sizeof( Vector ) ) &&
		  file.Fits( linear, linear->rotscaleindex, bones, sizeof( Vector ) ) &&
		  file.Fits( linear, linear->qalignmentindex, bones, sizeof( Quaternion ) ) );
}

static bool Meshes( CTables &file, const studiohdr_t *hdr, mstudiomodel_t *model )
{
	// CStudioRender keeps the state of 16 eyeballs
	if ( model->numeyeballs > 16 || !file.Claim( model, model->eyeballindex, model->numeyeballs, sizeof( mstudioeyeball_t ) ) ||
		 !file.Claim( model, model->meshindex, model->nummeshes, sizeof( mstudiomesh_t ) ) )
		return false;
	for ( int i = 0; i < model->numeyeballs; ++i )
	{
		const mstudioeyeball_t *eyeball = model->pEyeball( i );
		if ( !file.Text( eyeball, eyeball->sznameindex ) || !Holds( hdr->numbones, eyeball->bone ) )
			return false;
		if ( eyeball->m_bNonFACS )
			continue;
		// The renderer writes the lid weights, and has a table of zeros for a model without flexes
		const int weights = MAX( hdr->numflexdesc, 1 );
		if ( !Holds( weights, eyeball->upperlidflexdesc ) || !Holds( weights, eyeball->lowerlidflexdesc ) )
			return false;
		for ( int j = 0; j < 3; ++j )
			if ( !Holds( weights, eyeball->upperflexdesc[j] ) || !Holds( weights, eyeball->lowerflexdesc[j] ) )
				return false;
	}
	for ( int i = 0; i < model->nummeshes; ++i )
	{
		const mstudiomesh_t *mesh = model->pMesh( i );
		if ( mesh->pModel() != model || !file.Claim( mesh, mesh->flexindex, mesh->numflexes, sizeof( mstudioflex_t ) ) ||
			 ( mesh->materialtype == 1 && !Holds( model->numeyeballs, mesh->materialparam ) ) )
			return false;
		for ( int j = 0; j < mesh->numflexes; ++j )
		{
			const mstudioflex_t *flex = mesh->pFlex( j );
			if ( !Holds( hdr->numflexdesc, flex->flexdesc ) || ( flex->flexpair && !Holds( hdr->numflexdesc, flex->flexpair ) ) ||
				 !file.Claim( flex, flex->vertindex, flex->numverts, flex->VertAnimSizeBytes() ) )
				return false;
		}
	}
	return true;
}

static bool BodyParts( CTables &file, const studiohdr_t *hdr )
{
	if ( !file.Claim( hdr, hdr->bodypartindex, hdr->numbodyparts, sizeof( mstudiobodyparts_t ) ) )
		return false;
	for ( int i = 0; i < hdr->numbodyparts; ++i )
	{
		const mstudiobodyparts_t *body = hdr->pBodypart( i );
		if ( !file.Text( body, body->sznameindex ) || !file.Claim( body, body->modelindex, body->nummodels, sizeof( mstudiomodel_t ) ) )
			return false;
		for ( int j = 0; j < body->nummodels; ++j )
			if ( !Meshes( file, hdr, body->pModel( j ) ) )
				return false;
	}
	return true;
}

// CStudioHdr::RunFlexRules trusts the operands, and its stack has room for 32 values
static bool FlexRule( const studiohdr_t *hdr, const mstudioflexrule_t *rule )
{
	int stacked = 0;
	for ( int i = 0; i < rule->numops; ++i )
	{
		const int index = rule->iFlexOp( i )->d.index;
		bool control = false;
		int constants = 0;	// how many operations before this one must push the number of a flex controller
		switch ( rule->iFlexOp( i )->op )
		{
		case STUDIO_CONST:
			++stacked;
			break;
		case STUDIO_FETCH1:
		case STUDIO_2WAY_0:
		case STUDIO_2WAY_1:
			control = true;
			++stacked;
			break;
		case STUDIO_FETCH2:
			if ( !Holds( hdr->numflexdesc, index ) )
				return false;
			++stacked;
			break;
		case STUDIO_ADD:
		case STUDIO_SUB:
		case STUDIO_MUL:
		case STUDIO_DIV:
		case STUDIO_MAX:
		case STUDIO_MIN:
			--stacked;
			break;
		case STUDIO_COMBO:
		case STUDIO_DOMINATE:
			if ( index < 1 )
				return false;
			stacked -= rule->iFlexOp( i )->op == STUDIO_COMBO ? index - 1 : index;
			break;
		case STUDIO_NWAY:
			control = true;
			constants = 1;
			stacked -= 4;
			break;
		case STUDIO_DME_LOWER_EYELID:
		case STUDIO_DME_UPPER_EYELID:
			control = true;
			constants = 3;
			stacked -= 2;
			break;
		}
		if ( stacked < 0 || stacked > 32 || constants > i || ( control && !Holds( hdr->numflexcontrollers, index ) ) )
			return false;
		for ( int j = 1; j <= constants; ++j )
		{
			// The eyelids take -1 for no blink and for no eye control
			const mstudioflexop_t *op = rule->iFlexOp( i - j );
			if ( op->op != STUDIO_CONST || !( op->d.value >= ( j == 1 ? 0 : -1 ) && op->d.value < hdr->numflexcontrollers ) )
				return false;
		}
	}
	return true;
}

static bool FlexControls( CTables &file, const studiohdr_t *hdr )
{
	if ( hdr->numflexdesc > MAXSTUDIOFLEXDESC ||
		 !file.Claim( hdr, hdr->flexdescindex, hdr->numflexdesc, sizeof( mstudioflexdesc_t ) ) ||
		 !file.Claim( hdr, hdr->flexcontrollerindex, hdr->numflexcontrollers, sizeof( mstudioflexcontroller_t ) ) ||
		 !file.Claim( hdr, hdr->flexcontrolleruiindex, hdr->numflexcontrollerui, sizeof( mstudioflexcontrollerui_t ) ) ||
		 !file.Claim( hdr, hdr->flexruleindex, hdr->numflexrules, sizeof( mstudioflexrule_t ) ) ||
		 !file.Claim( hdr, hdr->mouthindex, hdr->nummouths, sizeof( mstudiomouth_t ) ) )
		return false;
	for ( int i = 0; i < hdr->numflexdesc; ++i )
		if ( !file.Text( hdr->pFlexdesc( i ), hdr->pFlexdesc( i )->szFACSindex ) )
			return false;
	for ( int i = 0; i < hdr->numflexcontrollers; ++i )
	{
		const mstudioflexcontroller_t *control = hdr->pFlexcontroller( LocalFlexController_t( i ) );
		if ( !file.Text( control, control->sztypeindex ) || !file.Text( control, control->sznameindex ) )
			return false;
	}
	for ( int i = 0; i < hdr->numflexcontrollerui; ++i )
		if ( !file.Text( hdr->pFlexControllerUI( i ), hdr->pFlexControllerUI( i )->sznameindex ) )
			return false;
	for ( int i = 0; i < hdr->numflexrules; ++i )
	{
		const mstudioflexrule_t *rule = hdr->pFlexRule( i );
		if ( !Holds( hdr->numflexdesc, rule->flex ) || !file.Claim( rule, rule->opindex, rule->numops, sizeof( mstudioflexop_t ) ) ||
			 !FlexRule( hdr, rule ) )
			return false;
	}
	for ( int i = 0; i < hdr->nummouths; ++i )
		if ( !Holds( hdr->numbones, hdr->pMouth( i )->bone ) || !Holds( hdr->numflexdesc, hdr->pMouth( i )->flexdesc ) )
			return false;
	return true;
}

static bool Animations( CTables &file, const studiohdr_t *hdr )
{
	if ( !file.Claim( hdr, hdr->localanimindex, hdr->numlocalanim, sizeof( mstudioanimdesc_t ) ) ||
		 !file.Claim( hdr, hdr->animblockindex, hdr->numanimblocks, sizeof( mstudioanimblock_t ) ) ||
		 ( hdr->numanimblocks && !file.Text( hdr, hdr->szanimblocknameindex ) ) )
		return false;
	for ( int i = 0; i < hdr->numlocalanim; ++i )
	{
		const mstudioanimdesc_t *anim = hdr->pLocalAnimdesc( i );
		if ( anim->pStudiohdr() != hdr || anim->numframes < 1 || anim->sectionframes < 0 || !file.Text( anim, anim->sznameindex ) ||
			 !file.Fits( anim, anim->movementindex, anim->nummovements, sizeof( mstudiomovement_t ) ) ||
			 ( anim->sectionframes && !file.Fits( anim, anim->sectionindex, anim->numframes / anim->sectionframes + 2, sizeof( mstudioanimsections_t ) ) ) )
			return false;
		// What belongs to an animation block is in the .ani file
		if ( ( anim->ikruleindex || !anim->animblock ) &&
			 !file.Fits( anim, anim->ikruleindex ? anim->ikruleindex : anim->animblockikruleindex, anim->numikrules, sizeof( mstudioikrule_t ) ) )
			return false;
		if ( !anim->animblock && !file.Fits( anim, anim->localhierarchyindex, anim->numlocalhierarchy, sizeof( mstudiolocalhierarchy_t ) ) )
			return false;
	}
	return true;
}

static bool Sequences( CTables &file, const studiohdr_t *hdr )
{
	if ( ( hdr->numlocalseq && !hdr->numlocalanim ) || !file.Claim( hdr, hdr->localseqindex, hdr->numlocalseq, sizeof( mstudioseqdesc_t ) ) )
		return false;
	for ( int i = 0; i < hdr->numlocalseq; ++i )
	{
		const mstudioseqdesc_t *seq = hdr->pLocalSeqdesc( i );
		if ( seq->pStudiohdr() != hdr || !file.Text( seq, seq->szlabelindex ) || !file.Text( seq, seq->szactivitynameindex ) ||
			 seq->localentrynode < 0 || seq->localentrynode > hdr->numlocalnodes || seq->localexitnode < 0 || seq->localexitnode > hdr->numlocalnodes ||
			 seq->groupsize[0] < 0 || seq->groupsize[1] < 0 ||
			 !file.Fits( seq, seq->animindexindex, int64( seq->groupsize[0] ) * seq->groupsize[1], sizeof( short ) ) ||
			 ( seq->posekeyindex && !file.Fits( seq, seq->posekeyindex, int64( seq->groupsize[0] ) + seq->groupsize[1], sizeof( float ) ) ) ||
			 !file.Fits( seq, seq->weightlistindex, hdr->numbones, sizeof( float ) ) ||
			 !file.Claim( seq, seq->eventindex, seq->numevents, sizeof( mstudioevent_t ) ) ||
			 !file.Fits( seq, seq->autolayerindex, seq->numautolayers, sizeof( mstudioautolayer_t ) ) ||
			 !file.Fits( seq, seq->iklockindex, seq->numiklocks, sizeof( mstudioiklock_t ) ) ||
			 ( seq->activitymodifierindex && !file.Fits( seq, seq->activitymodifierindex, seq->numactivitymodifiers, sizeof( mstudioactivitymodifier_t ) ) ) ||
			 ( seq->keyvaluesize && !file.Text( seq, seq->keyvalueindex ) ) )
			return false;
	}
	return true;
}

static bool Names( CTables &file, const studiohdr_t *hdr )
{
	if ( !file.Text( hdr, hdr->surfacepropindex ) || ( hdr->keyvaluesize && !file.Text( hdr, hdr->keyvalueindex ) ) ||
		 !file.Claim( hdr, hdr->textureindex, hdr->numtextures, sizeof( mstudiotexture_t ) ) ||
		 !file.Claim( hdr, hdr->cdtextureindex, hdr->numcdtextures, sizeof( int ) ) ||
		 hdr->numskinref < 0 || hdr->numskinfamilies < 0 ||
		 !file.Fits( hdr, hdr->skinindex, int64( hdr->numskinref ) * hdr->numskinfamilies, sizeof( short ) ) ||
		 !file.Claim( hdr, hdr->localposeparamindex, hdr->numlocalposeparameters, sizeof( mstudioposeparamdesc_t ) ) ||
		 !file.Claim( hdr, hdr->localikautoplaylockindex, hdr->numlocalikautoplaylocks, sizeof( mstudioiklock_t ) ) ||
		 !file.Claim( hdr, hdr->includemodelindex, hdr->numincludemodels, sizeof( mstudiomodelgroup_t ) ) ||
		 !file.Fits( hdr, hdr->localnodenameindex, hdr->numlocalnodes, sizeof( int ) ) ||
		 !file.Fits( hdr, hdr->localnodeindex, int64( hdr->numlocalnodes ) * hdr->numlocalnodes, 1 ) )
		return false;
	for ( int i = 0; i < hdr->numtextures; ++i )
		if ( !file.Text( hdr->pTexture( i ), hdr->pTexture( i )->sznameindex ) )
			return false;
	for ( int i = 0; i < hdr->numcdtextures; ++i )
		if ( !file.Text( hdr->pCdtexture( i ), 0 ) )
			return false;
	for ( int i = 0; i < hdr->numlocalposeparameters; ++i )
		if ( !file.Text( hdr->pLocalPoseParameter( i ), hdr->pLocalPoseParameter( i )->sznameindex ) )
			return false;
	for ( int i = 0; i < hdr->numincludemodels; ++i )
		if ( !file.Text( hdr->pModelGroup( i ), hdr->pModelGroup( i )->sznameindex ) )
			return false;
	for ( int i = 0; i < hdr->numlocalnodes; ++i )
		if ( !file.Text( hdr->pszLocalNodeName( i ), 0 ) )
			return false;
	return true;
}

static bool TablesFit( const studiohdr_t *hdr )
{
	CTables file( hdr );
	return file.Claim( hdr, 0, 1, sizeof( studiohdr_t ) ) && Bones( file, hdr ) && Header2( file, hdr ) && BodyParts( file, hdr ) &&
		FlexControls( file, hdr ) && Animations( file, hdr ) && Sequences( file, hdr ) && Names( file, hdr ) && file.Disjoint();
}
}
