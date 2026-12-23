#pragma once
// Listener / operation interfaces used by the Qt animation-set and graph editor classes that no other
// reconstructed header declares. Slot layout from the stock RTTI vftables (skeleton.py); every name here is a
// placeholder and soft. IGraphEditorEventListener (grapheditor/grapheditor_classes.h), ITimeHelperListener
// (panels/panels_classes.h) and IDmElementChangedListener (datamodel/dmelement.h) are declared elsewhere.

#ifndef ANIMATION_QT_IFACES_H
#define ANIMATION_QT_IFACES_H

class QWheelEvent;

// DECOMP: soft
// ??_7IMovieDocumentChangedListener@@6B@: 1 slot (pure)
class IMovieDocumentChangedListener
{
public:
	virtual void SlotMovieDocChanged_a0e289( int a1 ) = 0;
};

// IBookmarkSource: 13 slots
class IBookmarkSource
{
public:
	virtual bool SlotBm0_5c8c90();
	virtual bool SlotBm1_5c8c90();
	virtual int SlotBm2_a0e289() = 0;
	virtual int SlotBm3_a0e289() = 0;
	virtual void SlotBm4_6d6c60();
	virtual void SlotBm5_6d6c60();
	virtual void SlotBm6_1f3e50( int a1 );
	virtual int SlotBm7_22b000();
	virtual int SlotBm8_22b000();
	virtual int SlotBm9_22b000();
	virtual int SlotBm10_22b000();
	virtual int SlotBm11_22b000();
	virtual int SlotBm12_22b000();
};

// ICSFMOperationWidget: 5 slots
class ICSFMOperationWidget
{
public:
	virtual void SlotOp0_a0e289( bool b ) = 0;
	virtual void SlotOp1_a0e289( int a1 ) = 0;
	virtual int SlotOp2_22b000();
	virtual void SlotOp3_1f3e50( int a1 );
	virtual void SlotOp4_1f3e50( int a1 );
};

// ITimeStripInterface: 15 slots. Slots 1, 3 and 8 carry the same names and signatures as ICSFMOperationWidget
// slots 1, 2 and 0: CQGraphEditorWindow implements each pair with one function, and the stock vftable at +0x28
// holds `sub ecx, 4` adjustor thunks to the +0x24 implementations (0xd7cc0, 0xd7ca0, 0xd7cb0).
class ITimeStripInterface
{
public:
	virtual int SlotTs0_a0e289() = 0;
	virtual void SlotOp1_a0e289( int a1 ) = 0;
	virtual int SlotTs2_a0e289() = 0;
	virtual int SlotOp2_22b000() = 0;
	virtual void SlotTs4_d3fc0();
	virtual bool SlotTs5_5c8c90();
	virtual bool SlotTs6_5c8c90();
	virtual void SlotTs7_a0e289( int a1 ) = 0;
	virtual void SlotOp0_a0e289( bool b ) = 0;
	virtual int SlotTs9_a0e289() = 0;
	virtual void SlotTs10_1f3e50( QWheelEvent *pEvent );	// wheel zoom (CQGraphEditorWindow 0xd6610)
	virtual bool SlotTs11_3637e0( int a1, int a2, int a3 );
	virtual bool SlotTs12_3637e0( int a1, int a2, int a3 );
	virtual bool SlotTs13_3637e0( int a1, int a2, int a3 );
	virtual bool SlotTs14_3637e0( int a1, int a2, int a3 );
};

// ITimeHelperListener: 1 slot (ret 4). panels/panels_classes.h declares it without the parameter;
// do not include both in one translation unit.
class ITimeHelperListener
{
public:
	virtual void SlotTh0_a0e289( int a1 ) = 0;
};

// ITimeChangedListener: 1 slot (ret 8)
class ITimeChangedListener
{
public:
	virtual void SlotTc0_a0e289( int a1, int a2 ) = 0;
};

// IControlSelectionChangedListener / IRecordingStateChangedListener (CQAnimationController bases)
class IControlSelectionChangedListener
{
public:
	virtual void SlotCsc0_a0e289() = 0;
};
class IRecordingStateChangedListener
{
public:
	virtual void OnRecordingStateHasChanged( int a1, int a2, int a3 ) {}	// name from the VPROF scope in 0xbbee0; parameters unknown; empty default (ICF 0x129d00)
};
// IPauseStateHasChangedListener (CQMotionEditorController base): 1 slot, no args
class IPauseStateHasChangedListener
{
public:
	virtual void SlotPs0_a0e289() = 0;
};
// DECOMP: endsoft

#endif
