// CInfoPageLeftPane (stock 0x257500 ctor, vftable 0xae13fc): the left pane of the SFM "Info" page. bulk.py
// did not generate it, so this is a partial, hand-written layout (animation_logic lane). The RTTI name is real,
// but every method here is a soft placeholder, so the whole class is declared in a soft region.
#ifndef INFOPAGELEFTPANE_PARTIAL_H
#define INFOPAGELEFTPANE_PARTIAL_H

#include "vgui_controls/EditablePanel.h"
#include "tier1/utlrbtree.h"
#include "tier1/utlvector.h"
#include "tier1/utlstring.h"
#include "datamodel/dmelement.h"

class CInfoTreeView;

// Stand-in for the 4-byte element of the pane's two CUtlRBTree< T, int > (see utlrbtree_infopage.cpp):
// the value is a pointer to a SoftInfoTreeEntry_t.
struct SoftInfoTreeItem_t
{
	int m_nValue;
};

// DECOMP: soft
// What SoftInfoTreeItem_t::m_nValue points at: a per-tree-node record with the element handles it lists.
struct SoftInfoTreeEntry_t
{
	int m_nUnk0;
	int m_nUnk4;
	CUtlVector< DmElementHandle_t > m_Handles;	// +0x8
};

// Element record 0x257140 fills: { handle, element }.
struct SoftInfoElementEntry_t
{
	DmElementHandle_t m_hElement;
	CDmElement *m_pElement;
};

class CInfoPageLeftPane : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CInfoPageLeftPane, vgui::EditablePanel );
public:
	// stock 0x257140: collects the elements of the current category ("Dags", "Lights", "Shots", "Cameras", "Elements")
	void Unk_257140( CUtlVector< SoftInfoElementEntry_t > *pElements );

public:
	char m_pad247[ 0x24c - 0x247 ];
	CUtlRBTree< SoftInfoTreeItem_t, int > m_Tree;	// +0x24c (less func 0x4feae0)
	bool m_bUnk270;									// +0x270
	int m_nUnk274;									// +0x274
	CUtlRBTree< SoftInfoTreeItem_t, int > m_Tree2;	// +0x278 (less func 0x275230)
	CUtlVector< DmElementHandle_t > m_Elements;		// +0x29c
	vgui::Panel *m_pParent;							// +0x2b0
	vgui::Label *m_pLabel;							// +0x2b4
	int m_nUnk2b8;									// +0x2b8
	CUtlString m_Category;							// +0x2bc
	vgui::ComboBox *m_pFilter;						// +0x2cc
	CInfoTreeView *m_pTree;							// +0x2d0
};
// DECOMP: endsoft

#endif // INFOPAGELEFTPANE_PARTIAL_H
