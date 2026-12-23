#include <QtWidgets/QProxyStyle>
#pragma once
// SFM Qt tabbed style: CQTabbedStyle : QProxyStyle (stock 0x6a1bb0..0x6a6a40).
// Layout-equivalent partial declaration (no Q_OBJECT). Size 0x108 (operator new in 0x6a4c10's callers).
// QStyle virtual order (MSVC groups overloads): 11 polish(QPalette&), 12 polish(QApplication*),
// 13 polish(QWidget*), 14 unpolish(QApplication*), 15 unpolish(QWidget*), 21 drawPrimitive,
// 22 drawControl, 23 subElementRect, 24 drawComplexControl, 26 subControlRect, 27 pixelMetric,
// 29 styleHint.
// DECOMP: qt






class CQTabbedStyle : public QProxyStyle
{
    Q_OBJECT
public:




	CQTabbedStyle();									// 0x6a4c10
	virtual ~CQTabbedStyle();							// 0x6a1bb0

	virtual void polish( QPalette &palette );			// 0x6a2710
	virtual void polish( QApplication *pApp );			// 0x6a2730
	virtual void polish( QWidget *pWidget );			// 0x6a5820
	virtual void unpolish( QWidget *pWidget );			// 0x6a5860
	virtual void drawPrimitive( PrimitiveElement pe, const QStyleOption *opt, QPainter *p, const QWidget *w = 0 ) const;	// 0x6a58a0
	virtual void drawControl( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w = 0 ) const;	// 0x6a65b0
	virtual QRect subElementRect( SubElement r, const QStyleOption *opt, const QWidget *widget = 0 ) const;	// 0x6a2950
	virtual void drawComplexControl( ComplexControl cc, const QStyleOptionComplex *opt, QPainter *p, const QWidget *w = 0 ) const;	// 0x6a6820
	virtual QRect subControlRect( ComplexControl cc, const QStyleOptionComplex *opt, SubControl sc, const QWidget *w = 0 ) const;	// 0x6a29d0
	virtual int pixelMetric( PixelMetric pm, const QStyleOption *option = 0, const QWidget *widget = 0 ) const;	// 0x6a2810
	virtual int styleHint( StyleHint hint, const QStyleOption *opt = 0, const QWidget *widget = 0, QStyleHintReturn *returnData = 0 ) const;	// 0x6a2740

// DECOMP: soft
	// drawControl/drawPrimitive helpers (non-virtual, thiscall; names descriptive)
	void DrawToolBarFrame_6a2b30( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w ) const;
	void DrawRoundedFrame_6a2e60( QPainter *p, const QRect &rect ) const;
	void DrawMenuItemWithBrush_6a31a0( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w, const QBrush &brush ) const;
	void DrawPushButtonLabel_6a3220( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w ) const;
	void DrawHeaderLabel_6a3e30( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w ) const;
	// drawPrimitive helpers (round 3): same arguments as drawPrimitive
	void DrawCheckIndicator_6a2f40( PrimitiveElement pe, const QStyleOption *opt, QPainter *p, const QWidget *w ) const;
	void DrawRadioIndicator_6a3060( PrimitiveElement pe, const QStyleOption *opt, QPainter *p, const QWidget *w ) const;
	void DrawPrimitive_6a49c0( PrimitiveElement pe, const QStyleOption *opt, QPainter *p, const QWidget *w ) const;
	void DrawIndicatorBranch_6a3be0( PrimitiveElement pe, const QStyleOption *opt, QPainter *p, const QWidget *w ) const;
	// round 4
	// drawComplexControl helpers: same arguments as drawComplexControl
	void DrawSpinBox_6a36a0( ComplexControl cc, const QStyleOptionComplex *opt, QPainter *p, const QWidget *w ) const;
	void DrawComboBox_6a3260( ComplexControl cc, const QStyleOptionComplex *opt, QPainter *p, const QWidget *w ) const;
	void DrawToolButton_6a5ff0( ComplexControl cc, const QStyleOptionComplex *opt, QPainter *p, const QWidget *w ) const;
	// drawControl helpers: same arguments as drawControl
	void DrawPushButtonBevel_6a5bb0( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w ) const;
	void DrawSplitter_6a4710( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w ) const;
	void DrawScrollBarPart_6a4000( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w ) const;
	void DrawCheckableMenuItem_6a3ed0( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w, const QBrush &brush ) const;
	// round 5
	void LoadIcons_6a1c50();							// 0x6a1c50: fills the ten QIcon members from tools:images/valve_style
// DECOMP: endsoft

	QLinearGradient m_gradient10;						// +0x10
	QLinearGradient m_gradient50;						// +0x50
	QLinearGradient m_gradient90;						// +0x90
	QPalette m_palette;									// +0xd0
	QIcon m_icond8;									// +0xd8
	QIcon m_icondc;									// +0xdc
	QIcon m_icone0;									// +0xe0
	QIcon m_icone4;									// +0xe4
	QIcon m_icone8;									// +0xe8
	QIcon m_iconec;									// +0xec
	QIcon m_iconf0;									// +0xf0
	QIcon m_iconf4;									// +0xf4
	QIcon m_iconf8;									// +0xf8
	QIcon m_iconfc;									// +0xfc
	QSize m_branchIconSize;								// +0x100 (0x12, ..): size of the tree branch icon m_iconfc
};

// DECOMP: soft
extern QColor g_TabbedStyleGridLineColor_fbdb00;		// .data 0xfbdb00 (SH_Table_GridLineColor)
extern QColor g_TabbedStyleColor_fbdaf0;				// .data 0xfbdaf0
extern QColor g_TabbedStyleColor_fbdbd0;				// .data 0xfbdbd0
extern QColor g_TabbedStyleColor_fbdbf0;				// .data 0xfbdbf0
extern QColor g_TabbedStyleColor_fbdc40;				// .data 0xfbdc40
extern QColor g_TabbedStyleColor_fbdb20;				// .data 0xfbdb20 (menu empty area)
extern QColor g_TabbedStyleColor_fbdc20;				// .data 0xfbdc20 (splitter background)
extern QColor g_TabbedStyleColor_fbdb90;				// .data 0xfbdb90 (scroll bar background)
extern QColor g_TabbedStyleColor_fbdbb0;				// .data 0xfbdbb0 (scroll bar arrow frame)
extern QColor g_TabbedStyleColor_fbdc50;				// .data 0xfbdc50 (menu check mark text)
// round 5: palette colours set by the constructor 0x6a4c10
extern QColor g_TabbedStyleColor_fbdae0;				// .data 0xfbdae0 (Base)
extern QColor g_TabbedStyleColor_fbdb30;				// .data 0xfbdb30 (Button; light/dark for Light/Midlight/Dark/Mid)
extern QColor g_TabbedStyleColor_fbdb40;				// .data 0xfbdb40 (Inactive text roles)
extern QColor g_TabbedStyleColor_fbdb50;				// .data 0xfbdb50 (AlternateBase)
extern QColor g_TabbedStyleColor_fbdb60;				// .data 0xfbdb60 (Window, ToolTipBase)
extern QColor g_TabbedStyleColor_fbdb80;				// .data 0xfbdb80 (HighlightedText)
extern QColor g_TabbedStyleColor_fbdba0;				// .data 0xfbdba0 (Active BrightText)
extern QColor g_TabbedStyleColor_fbdc10;				// .data 0xfbdc10 (Disabled text roles)
extern QColor g_TabbedStyleColor_fbdc30;				// .data 0xfbdc30 (Active text roles)
QString MenuStyleSheet_6a2df0( const QString &className );	// 0x6a2df0
void DrawSplitterGrip_006a2bc0( QPainter *pPainter, Qt::Orientation orientation, const QRect &rect );	// 0x6a2bc0 (also used by tabbedwindow/handle_paint.cpp)
// DECOMP: endsoft
