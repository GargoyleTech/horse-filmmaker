#pragma once
// Soft view of CQGraphEditorWindow for the action setup 0xd87e0 (functor targets and the setup itself).
// DECOMP: soft
enum GraphOperationType_t {};
enum TangentOperation_t {};
enum KeyTangentMode_t {};
class SoftGEWindowToggles : public CQGraphEditorWindow
{
public:
	void DeleteKeys_d46c0();
	void Unk_d46f0();
	void ToggleB1d6_d4890();
	void ToggleB1d7_d48b0();
	void SetTangentMode5_d6380();
	void Unk_d63b0();
};
class SoftGEWindowActions : public CQGraphEditorWindow
{
public:
	void SetPasteMode_9f0370( CQGraphEditorManipulation::PasteMode_t mode );	// 0x9f0370 (ICF: m_nPasteMode = mode)
	void SetAddKeyMode_d61d0( KeyTangentMode_t mode );	// 0xd61d0
	void CreateActions_d87e0();							// 0xd87e0
	CQGraphEditorWindow *Window() { return this; }
};
// DECOMP: endsoft
typedef void ( CQGraphEditorWindow::*Fn0_t )();
typedef void ( CQGraphEditorWindow::*PasteFn_t )( CQGraphEditorManipulation::PasteMode_t );
typedef void ( CQGraphEditorWindow::*KeyModeFn_t )( KeyTangentMode_t );
typedef void ( CQGraphEditorWindow::*SelFn_t )( GraphOperationType_t );
typedef void ( CQGraphEditorWindow::*TanFn_t )( TangentOperation_t, bool );
