#include <QtWidgets/QProxyStyle>
#pragma once
// SFM Qt widget toolkit: CQTabbedWindowTabBarStyle, the style shared by every
// CQTabbedWindowTabBar (stock 0x716ae0..0x717260, vftable 0xbc0b64, 32 slots, sizeof 0x110).
// Partial, layout-equivalent declaration without Q_OBJECT.
// DECOMP: qt

#include "qtwidgets/tabbedstyle.h"


#define TW_TABBARSTYLE_STANDIN
class CQTabbedWindowTabBarStyle : public CQTabbedStyle
{
    Q_OBJECT
public:
	
	CQTabbedWindowTabBarStyle();						// 0x716ae0
	virtual ~CQTabbedWindowTabBarStyle();				// ??_G 0x717000

	virtual void drawControl( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w = 0 ) const;	// slot 22, 0x717220
	virtual QRect subElementRect( SubElement r, const QStyleOption *opt, const QWidget *widget = 0 ) const;	// slot 23, 0x716bb0

// DECOMP: soft
	// 0x717040: CE_TabBarTabShape, draws the tab pixmap from m_tabIcon
	void DrawTabShape_717040( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w ) const;
// DECOMP: endsoft

	QIcon m_tabIcon;									// +0x108 (selected / deselected tab pixmaps)
	int m_pad10c;										// +0x10c
};
