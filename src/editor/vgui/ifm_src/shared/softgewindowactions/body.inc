	ACTION( 0xa8 ) = CreateFunctorAction_69d780( "Cut", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), &CQGraphEditorWindow::Unk_d48d0 ), true,
		QKeySequence( Qt::CTRL + Qt::Key_X ), "Cut", 0x13f, 4 );
	ACTION( 0xac ) = CreateFunctorAction_69d780( "Copy", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), &CQGraphEditorWindow::Unk_d4920 ), true,
		QKeySequence( Qt::CTRL + Qt::Key_C ), "Copy", 0x140, 4 );
	ACTION( 0xb0 ) = CreateFunctorAction_69d780( "Paste", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), &CQGraphEditorWindow::Paste_d7630 ), true,
		QKeySequence( Qt::CTRL + Qt::Key_V ), "Paste", 0x141, 4 );
	ACTION( 0xb4 ) = CreateFunctorAction_69d780( "Show Outliner", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), &CQGraphEditorWindow::Unk_d7610 ), true,
		QKeySequence::UnknownKey, "ToggleShowOutliner", 0x142, 4 );
	ACTION( 0xb4 )->setCheckable( true );
	ACTION( 0xb8 ) = CreateFunctorAction_69d780( "Preview Edit Time", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), static_cast< Fn0_t >( &SoftGEWindowToggles::ToggleB1d6_d4890 ) ), true,
		QKeySequence::UnknownKey, "TogglePreviewEditTime", 0x143, 4 );
	ACTION( 0xb8 )->setCheckable( true );
	ACTION( 0xbc ) = CreateFunctorAction_69d780( "Paste Connect Mode", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), static_cast< Fn0_t >( &SoftGEWindowToggles::ToggleB1d7_d48b0 ) ), true,
		QKeySequence::UnknownKey, "TogglePasteConnectMode", 0x144, 4 );
	ACTION( 0xbc )->setCheckable( true );
	ACTION( 0xc0 ) = CreateFunctorAction_69d780( "Merge", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), static_cast< PasteFn_t >( &SoftGEWindowActions::SetPasteMode_9f0370 ), ( CQGraphEditorManipulation::PasteMode_t )0 ), true,
		QKeySequence::UnknownKey, "SetPasteModeMerge", 0x145, 4 );
	ACTION( 0xc0 )->setCheckable( true );
	ACTION( 0xc4 ) = CreateFunctorAction_69d780( "Insert", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), static_cast< PasteFn_t >( &SoftGEWindowActions::SetPasteMode_9f0370 ), ( CQGraphEditorManipulation::PasteMode_t )1 ), true,
		QKeySequence::UnknownKey, "SetPasteModeInsert", 0x146, 4 );
	ACTION( 0xc4 )->setCheckable( true );
	ACTION( 0xc8 ) = CreateFunctorAction_69d780( "Overwrite", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), static_cast< PasteFn_t >( &SoftGEWindowActions::SetPasteMode_9f0370 ), ( CQGraphEditorManipulation::PasteMode_t )2 ), true,
		QKeySequence::UnknownKey, "SetPasteModeOverwrite", 0x147, 4 );
	ACTION( 0xc8 )->setCheckable( true );
	ACTION( 0xcc ) = CreateFunctorAction_69d780( "Curve Fit", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), static_cast< KeyModeFn_t >( &SoftGEWindowActions::SetAddKeyMode_d61d0 ), ( KeyTangentMode_t )0 ), true,
		QKeySequence::UnknownKey, "SetAddKeyModeCurveFit", 0x148, 4 );
	ACTION( 0xcc )->setCheckable( true );
	ACTION( 0xd0 ) = CreateFunctorAction_69d780( "Linear", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), static_cast< KeyModeFn_t >( &SoftGEWindowActions::SetAddKeyMode_d61d0 ), ( KeyTangentMode_t )1 ), true,
		QKeySequence::UnknownKey, "SetAddKeyModeLinear", 0x149, 4 );
	ACTION( 0xd0 )->setCheckable( true );
	ACTION( 0xd4 ) = CreateFunctorAction_69d780( "Spline", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), static_cast< KeyModeFn_t >( &SoftGEWindowActions::SetAddKeyMode_d61d0 ), ( KeyTangentMode_t )2 ), true,
		QKeySequence::UnknownKey, "SetAddKeyModeSpline", 0x14a, 4 );
	ACTION( 0xd4 )->setCheckable( true );
	ACTION( 0xd8 ) = CreateFunctorAction_69d780( "Stepped", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), static_cast< KeyModeFn_t >( &SoftGEWindowActions::SetAddKeyMode_d61d0 ), ( KeyTangentMode_t )3 ), true,
		QKeySequence::UnknownKey, "SetAddKeyModeStepped", 0x14b, 4 );
	ACTION( 0xd8 )->setCheckable( true );
	ACTION( 0xdc ) = CreateFunctorAction_69d780( "Select", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), reinterpret_cast< SelFn_t >( &CQGraphEditorWindow::SetSelectMode_d4590 ), ( GraphOperationType_t )1 ), true,
		QKeySequence( Qt::Key_Q ), "SetPrimaryOperationSelect", 0x14c, 4 );
	ACTION( 0xdc )->setCheckable( true );
	ACTION( 0xe0 ) = CreateFunctorAction_69d780( "Drag", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), reinterpret_cast< SelFn_t >( &CQGraphEditorWindow::SetSelectMode_d4590 ), ( GraphOperationType_t )4 ), true,
		QKeySequence( Qt::Key_W ), "SetPrimaryOperationDragKeys", 0x14d, 4 );
	ACTION( 0xe0 )->setCheckable( true );
	ACTION( 0xe4 ) = CreateFunctorAction_69d780( "Pan", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), reinterpret_cast< SelFn_t >( &CQGraphEditorWindow::SetSelectMode_d4590 ), ( GraphOperationType_t )3 ), true,
		QKeySequence( Qt::Key_E ), "SetPrimaryOperationPan", 0x14e, 4 );
	ACTION( 0xe4 )->setCheckable( true );
	ACTION( 0xe8 ) = CreateFunctorAction_69d780( "Scale", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), reinterpret_cast< SelFn_t >( &CQGraphEditorWindow::SetSelectMode_d4590 ), ( GraphOperationType_t )5 ), true,
		QKeySequence( Qt::Key_R ), "SetPrimaryOperationScaleKeys", 0x14f, 4 );
	ACTION( 0xe8 )->setCheckable( true );
	ACTION( 0xec ) = CreateFunctorAction_69d780( "Zoom", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), reinterpret_cast< SelFn_t >( &CQGraphEditorWindow::SetSelectMode_d4590 ), ( GraphOperationType_t )2 ), true,
		QKeySequence( Qt::Key_T ), "SetPrimaryOperationZoom", 0x150, 4 );
	ACTION( 0xec )->setCheckable( true );
	ACTION( 0xf0 ) = CreateFunctorAction_69d780( "Tangents Linear", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), reinterpret_cast< TanFn_t >( &CQGraphEditorWindow::SetTangentMode_d6200 ), ( TangentOperation_t )1, true ), true,
		QKeySequence( Qt::Key_1 ), "TangentsLinear", 0x151, 4 );
	ACTION( 0xf4 ) = CreateFunctorAction_69d780( "Tangents Flat", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), reinterpret_cast< TanFn_t >( &CQGraphEditorWindow::SetTangentMode_d6200 ), ( TangentOperation_t )0, true ), true,
		QKeySequence( Qt::Key_2 ), "TangentsFlat", 0x152, 4 );
	ACTION( 0xf8 ) = CreateFunctorAction_69d780( "Tangents Spline", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), reinterpret_cast< TanFn_t >( &CQGraphEditorWindow::SetTangentMode_d6200 ), ( TangentOperation_t )2, true ), true,
		QKeySequence( Qt::Key_3 ), "TangentsSpline", 0x153, 4 );
	ACTION( 0xfc ) = CreateFunctorAction_69d780( "Tangents Step", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), reinterpret_cast< TanFn_t >( &CQGraphEditorWindow::SetTangentMode_d6200 ), ( TangentOperation_t )5, true ), true,
		QKeySequence( Qt::Key_4 ), "TangentsStep", 0x154, 4 );
	ACTION( 0x100 ) = CreateFunctorAction_69d780( "Tangents Unified", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), reinterpret_cast< TanFn_t >( &CQGraphEditorWindow::SetTangentMode_d6200 ), ( TangentOperation_t )3, true ), true,
		QKeySequence( Qt::Key_5 ), "TangentsUnified", 0x155, 4 );
	ACTION( 0x104 ) = CreateFunctorAction_69d780( "Tangents Isometric", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), reinterpret_cast< TanFn_t >( &CQGraphEditorWindow::SetTangentMode_d6200 ), ( TangentOperation_t )4, true ), true,
		QKeySequence( Qt::Key_6 ), "TangentsIsometric", 0x156, 4 );
	ACTION( 0x108 ) = CreateFunctorAction_69d780( "Tangents Weighted", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), reinterpret_cast< TanFn_t >( &CQGraphEditorWindow::SetTangentMode_d6200 ), ( TangentOperation_t )6, true ), true,
		QKeySequence( Qt::Key_7 ), "TangentsWeighted", 0x157, 4 );
	ACTION( 0x10c ) = CreateFunctorAction_69d780( "Tangents Unweighted", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), reinterpret_cast< TanFn_t >( &CQGraphEditorWindow::SetTangentMode_d6200 ), ( TangentOperation_t )7, true ), true,
		QKeySequence( Qt::Key_8 ), "TangentsUnweighted", 0x158, 4 );
	ACTION( 0x110 ) = CreateFunctorAction_69d780( "Tangents Linear Free", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), &CQGraphEditorWindow::SetTangentMode1_d62c0 ), true,
		QKeySequence( Qt::CTRL + Qt::Key_1 ), "TangentsLinearFree", 0x159, 4 );
	ACTION( 0x114 ) = CreateFunctorAction_69d780( "Tangents Flat Free", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), &CQGraphEditorWindow::SetTangentMode0_d6290 ), true,
		QKeySequence( Qt::CTRL + Qt::Key_2 ), "TangentsFlatFree", 0x15a, 4 );
	ACTION( 0x118 ) = CreateFunctorAction_69d780( "Tangents Spline Free", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), &CQGraphEditorWindow::SetTangentMode2_d62f0 ), true,
		QKeySequence( Qt::CTRL + Qt::Key_3 ), "TangentsSplineFree", 0x15b, 4 );
	ACTION( 0x11c ) = CreateFunctorAction_69d780( "Tangents Step Free", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), static_cast< Fn0_t >( &SoftGEWindowToggles::SetTangentMode5_d6380 ) ), true,
		QKeySequence( Qt::CTRL + Qt::Key_4 ), "TangentsStepFree", 0x15c, 4 );
	ACTION( 0x120 ) = CreateFunctorAction_69d780( "Tangents Unified Free", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), &CQGraphEditorWindow::SetTangentMode3_d6320 ), true,
		QKeySequence( Qt::CTRL + Qt::Key_5 ), "TangentsUnifiedFree", 0x15d, 4 );
	ACTION( 0x124 ) = CreateFunctorAction_69d780( "Tangents Isometric Free", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), &CQGraphEditorWindow::SetTangentMode4_d6350 ), true,
		QKeySequence( Qt::CTRL + Qt::Key_6 ), "TangentsIsometricFree", 0x15e, 4 );
	ACTION( 0x128 ) = CreateFunctorAction_69d780( "Reevaluate", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), static_cast< Fn0_t >( &SoftGEWindowToggles::Unk_d63b0 ) ), true,
		QKeySequence( Qt::Key_Enter ), "Reevaluate", 0x15f, 4 );
	ACTION( 0x12c ) = CreateFunctorAction_69d780( "Frame Selection", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), &CQGraphEditorWindow::Unk_d6c40 ), true,
		QKeySequence( Qt::Key_F ), "FrameSelection", 0x160, 4 );
	ACTION( 0x130 ) = CreateFunctorAction_69d780( "Delete Keys", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), static_cast< Fn0_t >( &SoftGEWindowToggles::DeleteKeys_d46c0 ) ), true,
		QKeySequence( Qt::Key_Delete ), "DeleteSelectedKeys", 0x161, 4 );
	ACTION( 0x134 ) = CreateFunctorAction_69d780( "Remove Keys", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), static_cast< Fn0_t >( &SoftGEWindowToggles::Unk_d46f0 ) ), true,
		QKeySequence( Qt::ALT + Qt::Key_Delete ), "RemoveSelectedKeys", 0x162, 4 );
	ACTION( 0x138 ) = CreateFunctorAction_69d780( "Add Key at Head", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), &CQGraphEditorWindow::Unk_d8690 ), true,
		QKeySequence( Qt::Key_M ), "AddKeyAtHead", 0x163, 4 );
	ACTION( 0x13c ) = CreateFunctorAction_69d780( "Clear Selection", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), &CQGraphEditorWindow::DeselectAllKeys_d7ea0 ), true,
		QKeySequence::UnknownKey, "ClearSelection", 0x164, 4 );
	ACTION( 0x140 ) = CreateFunctorAction_69d780( "Toggle Offset", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), &CQGraphEditorWindow::Unk_d4640 ), true,
		QKeySequence::UnknownKey, "ToggleOffsetMode", 0x165, 4 );
	ACTION( 0x140 )->setCheckable( true );
	ACTION( 0x144 ) = CreateFunctorAction_69d780( "Toggle Auto Frame", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), &CQGraphEditorWindow::ToggleB5c_d4680 ), true,
		QKeySequence::UnknownKey, "ToggleAutoFrameMode", 0x166, 4 );
	ACTION( 0x144 )->setCheckable( true );
	ACTION( 0x148 ) = CreateFunctorAction_69d780( "Toggle Curve Normalization", this,
		(CQFunctorBase_69d120 *)CreateFunctor( static_cast< CQGraphEditorWindow * >( this ), &CQGraphEditorWindow::ToggleNormalized_d6f00 ), true,
		QKeySequence::UnknownKey, "ToggleCurveNormalization", 0x167, 4 );
	ACTION( 0x148 )->setCheckable( true );
