#include <QtWidgets/QtWidgets>
#include "tabbedstyle.moc"
#include "tabbedwindow_tabbarstyle.moc"
// CQTabbedStyle (stock 0x6a1bb0..0x6a6a40).
// DECOMP: qt
#include "qtwidgets/tabbedstyle.h"





CQTabbedStyle::~CQTabbedStyle()
{
}

void CQTabbedStyle::polish( QPalette &palette )
{
	palette = m_palette; palette.setColor(QPalette::PlaceholderText,QColor(165,165,165));
}

void CQTabbedStyle::polish( QApplication *pApp )
{
	QProxyStyle::polish( pApp );
}

void CQTabbedStyle::polish( QWidget *pWidget )
{
	if ( qobject_cast< QAbstractButton * >( pWidget ) || qobject_cast< QAbstractSpinBox * >( pWidget ) )
		pWidget->setAttribute( Qt::WA_Hover, true );
}

void CQTabbedStyle::unpolish( QWidget *pWidget )
{
	if ( qobject_cast< QAbstractButton * >( pWidget ) || qobject_cast< QAbstractSpinBox * >( pWidget ) )
		pWidget->setAttribute( Qt::WA_Hover, false );
}

QRect CQTabbedStyle::subElementRect( SubElement element, const QStyleOption *opt, const QWidget *widget ) const
{
	switch ( element )
	{
	case SE_CheckBoxIndicator:
	case SE_RadioButtonIndicator:
		{
			QRect rect = QProxyStyle::subElementRect( element, opt, widget );
			rect.setSize( QSize( 16, 16 ) );
			return rect;
		}
	}
	return QProxyStyle::subElementRect( element, opt, widget );
}

int CQTabbedStyle::pixelMetric( PixelMetric metric, const QStyleOption *option, const QWidget *widget ) const
{
	switch ( metric )
	{
	case PM_ProgressBarChunkWidth:
		{
			int nWidth = QProxyStyle::pixelMetric( metric, option, widget );
			if ( nWidth > 0 )
				return nWidth;
		}
		return 1;
	case PM_TabBar_ScrollButtonOverlap:
		return 1;
	case PM_TabBarScrollButtonWidth:
		return 14;
	case PM_ScrollBarExtent:
		return 16;
	case PM_MenuBarItemSpacing:
	case PM_MenuBarHMargin:
		return 4;
	case PM_MenuBarVMargin:
		return 3;
	case PM_ButtonDefaultIndicator:
		return 0;
	case PM_IndicatorWidth:
	case PM_IndicatorHeight:
		return 19;
	case PM_CheckBoxLabelSpacing:
		return 8;
	case PM_DefaultFrameWidth:
		return 2;
	case PM_SplitterWidth:
		if ( widget && widget->inherits( "CQTabbedMainSplitter" ) )
			return 8;
		return 6;
	}
	return QProxyStyle::pixelMetric( metric, option, widget );
}

int CQTabbedStyle::styleHint( StyleHint hint, const QStyleOption *opt, const QWidget *widget, QStyleHintReturn *returnData ) const
{
	switch ( hint )
	{
	case SH_Table_GridLineColor:
		return g_TabbedStyleGridLineColor_fbdb00.rgb();
	case SH_EtchDisabledText:
	case SH_UnderlineShortcut:
	case SH_ItemView_ShowDecorationSelected:
	case SH_DialogButtonLayout:
	case SH_DialogButtonBox_ButtonsHaveIcons:
	case SH_ItemView_DrawDelegateFrame:
	case SH_ToolButtonStyle:
		return 0;
	case SH_Slider_AbsoluteSetButtons:
		return 1;
	case SH_Slider_PageSetButtons:
		return 4;
	}
	return QProxyStyle::styleHint( hint, opt, widget, returnData );
}

QRect CQTabbedStyle::subControlRect( ComplexControl cc, const QStyleOptionComplex *opt, SubControl sc, const QWidget *w ) const
{
	switch ( cc )
	{
	case CC_SpinBox:
		if ( sc == SC_SpinBoxEditField )
		{
			QRect rect = QProxyStyle::subControlRect( cc, opt, sc, w );
			return rect.adjusted( 1, 0, 0, 0 );
		}
		return QProxyStyle::subControlRect( cc, opt, sc, w );
	case CC_ToolButton:
		switch ( sc )
		{
		case SC_ToolButton:
			return opt->rect.adjusted( 0, 0, -10, 0 );
		case SC_ToolButtonMenu:
			return opt->rect.adjusted( opt->rect.right() - 10, 0, 0, 0 );
		}
		return QRect();
	case CC_GroupBox:
		if ( sc == SC_GroupBoxCheckBox )
		{
			QRect rect = QProxyStyle::subControlRect( cc, opt, sc, w );
			return rect.adjusted( 0, 1, 0, 0 );
		}
		return QProxyStyle::subControlRect( cc, opt, sc, w );
	}
	return QProxyStyle::subControlRect( cc, opt, sc, w );
}

void CQTabbedStyle::DrawToolBarFrame_6a2b30( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w ) const
{
	p->fillRect( opt->rect, g_TabbedStyleColor_fbdbf0 );
	p->setPen( g_TabbedStyleColor_fbdbd0 );
	QRect rect = opt->rect;
	p->drawLine( rect.bottomLeft(), rect.bottomRight() );
	p->drawLine( rect.bottomRight(), rect.topRight() );
}

void CQTabbedStyle::DrawRoundedFrame_6a2e60( QPainter *p, const QRect &rect ) const
{
	p->setPen( g_TabbedStyleColor_fbdaf0 );
	p->drawRoundedRect( rect.adjusted( 0, 0, -1, -1 ), 3.0, 3.0 );
	p->setPen( g_TabbedStyleColor_fbdc40 );
	p->drawRoundedRect( rect.adjusted( 1, 1, -2, -2 ), 2.0, 2.0 );
}

void CQTabbedStyle::DrawMenuItemWithBrush_6a31a0( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w, const QBrush &brush ) const
{
	QStyleOptionMenuItem item( *qstyleoption_cast< const QStyleOptionMenuItem * >( opt ) );
	item.palette.setBrush( QPalette::Active, QPalette::Button, brush );
	item.palette.setBrush( QPalette::Inactive, QPalette::Button, brush );
	item.palette.setBrush( QPalette::Disabled, QPalette::Button, brush );
	QProxyStyle::drawControl( element, &item, p, w );
}

void CQTabbedStyle::DrawPushButtonLabel_6a3220( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w ) const
{
	const QStyleOptionButton *pButton = qstyleoption_cast< const QStyleOptionButton * >( opt );
	if ( pButton && pButton->text.isEmpty() )
		return;
	QProxyStyle::drawControl( element, opt, p, w );
}

void CQTabbedStyle::DrawHeaderLabel_6a3e30( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w ) const
{
	if ( const QStyleOptionHeader *pHeader = qstyleoption_cast< const QStyleOptionHeader * >( opt ) )
	{
		QRect rect = pHeader->rect;
		QFont font = p->font();
		font.setWeight( QFont::Bold );
		p->setFont( font );
		drawItemText( p, rect, pHeader->textAlignment, pHeader->palette, pHeader->state & State_Enabled, pHeader->text, QPalette::ButtonText );
	}
}

QString MenuStyleSheet_6a2df0( const QString &className )
{
	QString styleSheet( "%1	{ padding-top: 1px;	}%1::item { border-bottom: 1px solid rgb( 38, 38, 39 ); }%1::item:selected {	background-color: rgb( 79, 82, 89); }" );
	styleSheet = styleSheet.arg( className );
	return styleSheet;
}

// CQTabbedStyle constructor (stock 0x6a4c10), round 5.
// DECOMP: qt
#include "qtwidgets/tabbedstyle.h"

CQTabbedStyle::CQTabbedStyle()
	: QProxyStyle("windows"), m_gradient10( 0, 0, 0, 1 ), m_gradient50( 0, 0, 0, 1 ), m_gradient90( 0, 0, 0, 1 ), m_branchIconSize( 18, 13 )
{
	m_gradient10.setCoordinateMode( QGradient::ObjectBoundingMode );
	QGradientStops stops10;
	stops10.append( QGradientStop( 0.0, g_TabbedStyleColor_fbdaf0 ) );
	stops10.append( QGradientStop( 0.1, g_TabbedStyleColor_fbdaf0 ) );
	{ QColor c = g_TabbedStyleColor_fbdaf0.darker( 150 ); stops10.append( QGradientStop( 1.0, c ) ); }
	m_gradient10.setStops( stops10 );

	m_gradient50.setCoordinateMode( QGradient::ObjectBoundingMode );
	QGradientStops stops50;
	{ QColor c( 0x47, 0x47, 0x47 ); stops50.append( QGradientStop( 0.0, c ) ); }
	{ QColor c( 0x1d, 0x1d, 0x1d ); stops50.append( QGradientStop( 1.0, c ) ); }
	m_gradient50.setStops( stops50 );

	m_gradient90.setCoordinateMode( QGradient::ObjectBoundingMode );
	QGradientStops stops90;
	{ QColor c( 0x43, 0x43, 0x43 ); stops90.append( QGradientStop( 0.0, c ) ); }
	{ QColor c( 0x22, 0x22, 0x22 ); stops90.append( QGradientStop( 1.0, c ) ); }
	m_gradient90.setStops( stops90 );

	m_palette = QPalette();
	m_palette.setBrush( QPalette::Active, QPalette::Window, g_TabbedStyleColor_fbdb60 );
	m_palette.setBrush( QPalette::Active, QPalette::WindowText, g_TabbedStyleColor_fbdc30 );
	m_palette.setBrush( QPalette::Active, QPalette::Base, g_TabbedStyleColor_fbdae0 );
	m_palette.setBrush( QPalette::Active, QPalette::AlternateBase, g_TabbedStyleColor_fbdb50 );
	m_palette.setBrush( QPalette::Active, QPalette::ToolTipBase, g_TabbedStyleColor_fbdb60 );
	m_palette.setBrush( QPalette::Active, QPalette::ToolTipText, g_TabbedStyleColor_fbdc30 );
	m_palette.setBrush( QPalette::Active, QPalette::Text, g_TabbedStyleColor_fbdc30 );
	m_palette.setBrush( QPalette::Active, QPalette::Button, g_TabbedStyleColor_fbdb30 );
	m_palette.setBrush( QPalette::Active, QPalette::ButtonText, g_TabbedStyleColor_fbdc30 );
	m_palette.setBrush( QPalette::Active, QPalette::BrightText, g_TabbedStyleColor_fbdba0 );
	m_palette.setBrush( QPalette::Active, QPalette::Highlight, g_TabbedStyleColor_fbdaf0 );
	m_palette.setBrush( QPalette::Active, QPalette::HighlightedText, g_TabbedStyleColor_fbdb80 );
	m_palette.setBrush( QPalette::Active, QPalette::Link, g_TabbedStyleColor_fbdc30 );
	m_palette.setBrush( QPalette::Active, QPalette::LinkVisited, g_TabbedStyleColor_fbdc30 );
	{ QColor c = g_TabbedStyleColor_fbdb30.lighter( 150 ); m_palette.setBrush( QPalette::Active, QPalette::Light, c ); }
	{ QColor c = g_TabbedStyleColor_fbdb30.lighter( 125 ); m_palette.setBrush( QPalette::Active, QPalette::Midlight, c ); }
	{ QColor c = g_TabbedStyleColor_fbdb30.darker( 175 ); m_palette.setBrush( QPalette::Active, QPalette::Dark, c ); }
	{ QColor c = g_TabbedStyleColor_fbdb30.darker( 125 ); m_palette.setBrush( QPalette::Active, QPalette::Mid, c ); }
	m_palette.setBrush( QPalette::Active, QPalette::Shadow, Qt::black );
	m_palette.setBrush( QPalette::Disabled, QPalette::Window, g_TabbedStyleColor_fbdb60 );
	m_palette.setBrush( QPalette::Disabled, QPalette::WindowText, g_TabbedStyleColor_fbdc10 );
	m_palette.setBrush( QPalette::Disabled, QPalette::Base, g_TabbedStyleColor_fbdae0 );
	m_palette.setBrush( QPalette::Disabled, QPalette::AlternateBase, g_TabbedStyleColor_fbdb50 );
	m_palette.setBrush( QPalette::Disabled, QPalette::ToolTipBase, g_TabbedStyleColor_fbdb60 );
	m_palette.setBrush( QPalette::Disabled, QPalette::ToolTipText, g_TabbedStyleColor_fbdc10 );
	m_palette.setBrush( QPalette::Disabled, QPalette::Text, g_TabbedStyleColor_fbdc10 );
	m_palette.setBrush( QPalette::Disabled, QPalette::Button, g_TabbedStyleColor_fbdb30 );
	m_palette.setBrush( QPalette::Disabled, QPalette::ButtonText, g_TabbedStyleColor_fbdc10 );
	m_palette.setBrush( QPalette::Disabled, QPalette::BrightText, g_TabbedStyleColor_fbdc10 );
	m_palette.setBrush( QPalette::Disabled, QPalette::Highlight, g_TabbedStyleColor_fbdaf0 );
	m_palette.setBrush( QPalette::Disabled, QPalette::HighlightedText, g_TabbedStyleColor_fbdb80 );
	m_palette.setBrush( QPalette::Disabled, QPalette::Link, g_TabbedStyleColor_fbdc10 );
	m_palette.setBrush( QPalette::Disabled, QPalette::LinkVisited, g_TabbedStyleColor_fbdc10 );
	{ QColor c = g_TabbedStyleColor_fbdb30.lighter( 150 ); m_palette.setBrush( QPalette::Disabled, QPalette::Light, c ); }
	{ QColor c = g_TabbedStyleColor_fbdb30.lighter( 125 ); m_palette.setBrush( QPalette::Disabled, QPalette::Midlight, c ); }
	{ QColor c = g_TabbedStyleColor_fbdb30.darker( 175 ); m_palette.setBrush( QPalette::Disabled, QPalette::Dark, c ); }
	{ QColor c = g_TabbedStyleColor_fbdb30.darker( 125 ); m_palette.setBrush( QPalette::Disabled, QPalette::Mid, c ); }
	m_palette.setBrush( QPalette::Disabled, QPalette::Shadow, Qt::black );
	m_palette.setBrush( QPalette::Inactive, QPalette::Window, g_TabbedStyleColor_fbdb60 );
	m_palette.setBrush( QPalette::Inactive, QPalette::WindowText, g_TabbedStyleColor_fbdb40 );
	m_palette.setBrush( QPalette::Inactive, QPalette::Base, g_TabbedStyleColor_fbdae0 );
	m_palette.setBrush( QPalette::Inactive, QPalette::AlternateBase, g_TabbedStyleColor_fbdb50 );
	m_palette.setBrush( QPalette::Inactive, QPalette::ToolTipBase, g_TabbedStyleColor_fbdb60 );
	m_palette.setBrush( QPalette::Inactive, QPalette::ToolTipText, g_TabbedStyleColor_fbdb40 );
	m_palette.setBrush( QPalette::Inactive, QPalette::Text, g_TabbedStyleColor_fbdb40 );
	m_palette.setBrush( QPalette::Inactive, QPalette::Button, g_TabbedStyleColor_fbdb30 );
	m_palette.setBrush( QPalette::Inactive, QPalette::ButtonText, g_TabbedStyleColor_fbdb40 );
	m_palette.setBrush( QPalette::Inactive, QPalette::BrightText, g_TabbedStyleColor_fbdb40 );
	m_palette.setBrush( QPalette::Inactive, QPalette::Highlight, g_TabbedStyleColor_fbdaf0 );
	m_palette.setBrush( QPalette::Inactive, QPalette::HighlightedText, g_TabbedStyleColor_fbdb80 );
	m_palette.setBrush( QPalette::Inactive, QPalette::Link, g_TabbedStyleColor_fbdb40 );
	m_palette.setBrush( QPalette::Inactive, QPalette::LinkVisited, g_TabbedStyleColor_fbdb40 );
	{ QColor c = g_TabbedStyleColor_fbdb30.lighter( 150 ); m_palette.setBrush( QPalette::Inactive, QPalette::Light, c ); }
	{ QColor c = g_TabbedStyleColor_fbdb30.lighter( 125 ); m_palette.setBrush( QPalette::Inactive, QPalette::Midlight, c ); }
	{ QColor c = g_TabbedStyleColor_fbdb30.darker( 175 ); m_palette.setBrush( QPalette::Inactive, QPalette::Dark, c ); }
	{ QColor c = g_TabbedStyleColor_fbdb30.darker( 125 ); m_palette.setBrush( QPalette::Inactive, QPalette::Mid, c ); }
	m_palette.setBrush( QPalette::Inactive, QPalette::Shadow, Qt::black );
}

// CQTabbedStyle icon loading (round 5).
// DECOMP: qt
#include "qtwidgets/tabbedstyle.h"

void CQTabbedStyle::LoadIcons_6a1c50()
{
	m_icond8.addFile( "tools:images/valve_style/pushbutton_disabled.png", QSize( 94, 26 ), QIcon::Disabled, QIcon::Off );
	m_icond8.addFile( "tools:images/valve_style/pushbutton_disabled.png", QSize( 94, 26 ), QIcon::Disabled, QIcon::On );
	m_icond8.addFile( "tools:images/valve_style/pushbutton_enabled.png", QSize( 94, 26 ), QIcon::Normal, QIcon::Off );
	m_icond8.addFile( "tools:images/valve_style/pushbutton_enabled.png", QSize( 94, 26 ), QIcon::Normal, QIcon::On );
	m_icond8.addFile( "tools:images/valve_style/pushbutton_hover.png", QSize( 94, 26 ), QIcon::Active, QIcon::Off );
	m_icond8.addFile( "tools:images/valve_style/pushbutton_pressed.png", QSize( 94, 26 ), QIcon::Active, QIcon::On );
	m_icond8.addFile( "tools:images/valve_style/pushbutton_checked.png", QSize( 94, 26 ), QIcon::Selected, QIcon::Off );
	m_icond8.addFile( "tools:images/valve_style/pushbutton_checked.png", QSize( 94, 26 ), QIcon::Selected, QIcon::On );
	m_icondc.addFile( "tools:images/valve_style/pushbutton_flat_disabled.png", QSize( 94, 26 ), QIcon::Disabled, QIcon::Off );
	m_icondc.addFile( "tools:images/valve_style/pushbutton_flat_disabled.png", QSize( 94, 26 ), QIcon::Disabled, QIcon::On );
	m_icondc.addFile( "tools:images/valve_style/pushbutton_flat.png", QSize( 94, 26 ), QIcon::Normal, QIcon::Off );
	m_icondc.addFile( "tools:images/valve_style/pushbutton_flat.png", QSize( 94, 26 ), QIcon::Normal, QIcon::On );
	m_icondc.addFile( "tools:images/valve_style/pushbutton_flat.png", QSize( 94, 26 ), QIcon::Active, QIcon::Off );
	m_icondc.addFile( "tools:images/valve_style/pushbutton_flat.png", QSize( 94, 26 ), QIcon::Active, QIcon::On );
	m_icondc.addFile( "tools:images/valve_style/pushbutton_flat.png", QSize( 94, 26 ), QIcon::Selected, QIcon::Off );
	m_icondc.addFile( "tools:images/valve_style/pushbutton_flat.png", QSize( 94, 26 ), QIcon::Selected, QIcon::On );
	m_icone0.addFile( "tools:images/valve_style/tab-selected.png", QSize( 132, 28 ), QIcon::Selected, QIcon::On );
	m_icone0.addFile( "tools:images/valve_style/tab-deselected.png", QSize( 132, 28 ), QIcon::Selected, QIcon::Off );
	m_icone4.addFile( "tools:images/valve_style/checkbox_unchecked.png", QSize( 19, 19 ), QIcon::Normal, QIcon::Off );
	m_icone4.addFile( "tools:images/valve_style/checkbox_checked.png", QSize( 19, 19 ), QIcon::Normal, QIcon::On );
	m_icone4.addFile( "tools:images/valve_style/checkbox_unchecked_disabled.png", QSize( 19, 19 ), QIcon::Disabled, QIcon::Off );
	m_icone4.addFile( "tools:images/valve_style/checkbox_checked_disabled.png", QSize( 19, 19 ), QIcon::Disabled, QIcon::On );
	m_icone4.addFile( "tools:images/valve_style/checkbox_indeterminate_disabled.png", QSize( 19, 19 ), QIcon::Active, QIcon::Off );
	m_icone4.addFile( "tools:images/valve_style/checkbox_indeterminate.png", QSize( 19, 19 ), QIcon::Active, QIcon::On );
	m_icone8.addFile( "tools:images/valve_style/radio_unselected.png", QSize( 19, 19 ), QIcon::Normal, QIcon::Off );
	m_icone8.addFile( "tools:images/valve_style/radio_selected.png", QSize( 19, 19 ), QIcon::Normal, QIcon::On );
	m_icone8.addFile( "tools:images/valve_style/radio_unselected_disabled.png", QSize( 19, 19 ), QIcon::Disabled, QIcon::Off );
	m_icone8.addFile( "tools:images/valve_style/radio_selected_disabled.png", QSize( 19, 19 ), QIcon::Disabled, QIcon::On );
	m_iconfc.addFile( "tools:images/valve_style/branch_open.png", QSize( 18, 13 ), QIcon::Normal, QIcon::Off );
	m_iconfc.addFile( "tools:images/valve_style/branch_open_activated.png", QSize( 18, 13 ), QIcon::Normal, QIcon::On );
	m_iconec.addFile( "tools:images/valve_style/arrow_left.png", QSize( 5, 7 ), QIcon::Normal, QIcon::Off );
	m_iconec.addFile( "tools:images/valve_style/arrow_left.png", QSize( 5, 7 ), QIcon::Normal, QIcon::On );
	m_iconf0.addFile( "tools:images/valve_style/arrow_right.png", QSize( 5, 7 ), QIcon::Normal, QIcon::Off );
	m_iconf0.addFile( "tools:images/valve_style/arrow_right.png", QSize( 5, 7 ), QIcon::Normal, QIcon::On );
	m_iconf4.addFile( "tools:images/valve_style/arrow_up.png", QSize( 7, 5 ), QIcon::Normal, QIcon::Off );
	m_iconf4.addFile( "tools:images/valve_style/arrow_up.png", QSize( 7, 5 ), QIcon::Normal, QIcon::On );
	m_iconf8.addFile( "tools:images/valve_style/arrow_down.png", QSize( 7, 5 ), QIcon::Normal, QIcon::Off );
	m_iconf8.addFile( "tools:images/valve_style/arrow_down.png", QSize( 7, 5 ), QIcon::Normal, QIcon::On );
}

// CQTabbedStyle drawPrimitive helpers (stock 0x6a2f40.., called from drawPrimitive 0x6a58a0). Round 3.
// DECOMP: qt
#include "qtwidgets/tabbedstyle.h"



#include <QtCore/QVariant>

void CQTabbedStyle::DrawCheckIndicator_6a2f40( PrimitiveElement pe, const QStyleOption *opt, QPainter *p, const QWidget *w ) const
{
	QIcon::Mode mode = ( ( opt->state & State_Enabled ) != State_Enabled ) ? QIcon::Disabled : QIcon::Normal;
	bool bOn = ( opt->state & State_On ) == State_On;
	QIcon::State state;
	if ( !bOn && !( opt->state & State_Off ) )
	{
		state = (QIcon::State)mode;
		mode = QIcon::Active;
	}
	else
	{
		state = bOn ? QIcon::On : QIcon::Off;
	}
	QPixmap pixmap = m_icone4.pixmap( QSize( 19, 19 ), mode, state );
	p->drawPixmap( QPointF( (int)( opt->rect.x() + ( opt->rect.width() - pixmap.size().width() ) * 0.5 ),
		(int)( opt->rect.y() + ( opt->rect.height() - pixmap.size().height() ) * 0.5 ) ), pixmap );
}

void CQTabbedStyle::DrawRadioIndicator_6a3060( PrimitiveElement pe, const QStyleOption *opt, QPainter *p, const QWidget *w ) const
{
	QIcon::Mode mode = ( ( opt->state & State_Enabled ) != State_Enabled ) ? QIcon::Disabled : QIcon::Normal;
	QIcon::State state = ( ( opt->state & State_On ) == State_On ) ? QIcon::On : QIcon::Off;
	QSize size( 19, 19 );
	int nOffset = 0;
	if ( opt->rect.width() < 19 || opt->rect.height() < 19 )
	{
		size = QSize( opt->rect.width(), opt->rect.height() );
		nOffset = -1;
	}
	QPixmap pixmap = m_icone8.pixmap( size, mode, state );
	p->drawPixmap( QPointF( (int)( opt->rect.x() + ( opt->rect.width() - pixmap.size().width() ) * 0.5 ),
		(int)( opt->rect.y() + ( opt->rect.height() - pixmap.size().height() ) * 0.5 + nOffset ) ), pixmap );
}

void CQTabbedStyle::DrawPrimitive_6a49c0( PrimitiveElement pe, const QStyleOption *opt, QPainter *p, const QWidget *w ) const
{
	const QStyleOptionFrame *frame = qstyleoption_cast< const QStyleOptionFrame * >( opt );
	if ( !frame )
		return;
	const QBrush &brush = frame->palette.brush( QPalette::Current, ( ( frame->state & State_Enabled ) != State_Enabled ) ? QPalette::Window : QPalette::Base );
	p->fillRect( frame->rect.adjusted( frame->lineWidth, frame->lineWidth, -frame->lineWidth, -frame->lineWidth ), brush );
	if ( frame->lineWidth <= 0 )
		return;
	if ( frame->state & State_HasFocus )
	{
		DrawRoundedFrame_6a2e60( p, frame->rect );
		return;
	}
	QColor color = frame->palette.color( QPalette::Button );
	if ( w )
	{
		QVariant v = w->property( "frameColor" );
		if ( v.isValid() )
		{
			QColor frameColor = qvariant_cast< QColor >( v );
			color = frameColor;
		}
	}
	p->setPen( color );
	p->drawRect( frame->rect.adjusted( 0, 0, -1, -1 ) );
}

void CQTabbedStyle::DrawIndicatorBranch_6a3be0( PrimitiveElement pe, const QStyleOption *opt, QPainter *p, const QWidget *w ) const
{
	bool bChildren = ( opt->state & State_Children ) == State_Children;
	bool bSibling = ( opt->state & State_Sibling ) == State_Sibling;
	if ( opt->state & State_Item )
	{
		double flHalfWidth = opt->rect.width() * 0.5;
		int nMidX = (int)( opt->rect.x() + flHalfWidth );
		int nBottom = opt->rect.y() + opt->rect.height();
		int nRight = (int)( nMidX + flHalfWidth );
		int nMidY = (int)( opt->rect.height() * 0.5 + opt->rect.y() );
		p->setPen( opt->palette.color( QPalette::Mid ) );
		p->drawLine( nMidX, opt->rect.y(), nMidX, bSibling ? nBottom : nMidY );
		p->drawLine( nMidX, nMidY, nRight, nMidY );
	}
	else if ( bSibling )
	{
		int nMidX = (int)( opt->rect.width() * 0.5 + opt->rect.x() );
		int nBottom = opt->rect.y() + opt->rect.height();
		p->setPen( opt->palette.color( QPalette::Mid ) );
		p->drawLine( nMidX, opt->rect.y(), nMidX, nBottom );
	}
	if ( bChildren )
	{
		QPixmap pixmap = m_iconfc.pixmap( m_branchIconSize, QIcon::Normal, ( ( opt->state & State_Open ) != State_Open ) ? QIcon::Off : QIcon::On );
		p->drawPixmap( QPointF( (int)( opt->rect.x() + ( opt->rect.width() - m_branchIconSize.width() ) * 0.5 ),
			(int)( opt->rect.y() + ( opt->rect.height() - m_branchIconSize.height() ) * 0.5 ) ), pixmap );
	}
}

// CQTabbedStyle drawControl/drawPrimitive helpers, round 4.
// DECOMP: qt
#include "qtwidgets/tabbedstyle.h"



#include <QtCore/QVariant>




void CQTabbedStyle::DrawCheckableMenuItem_6a3ed0( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w, const QBrush &brush ) const
{
	const QStyleOptionMenuItem *pItem = qstyleoption_cast< const QStyleOptionMenuItem * >( opt );
	if ( !pItem )
		return;
	DrawMenuItemWithBrush_6a31a0( element, opt, p, w, brush );
	if ( pItem->menuHasCheckableItems && pItem->checkType != QStyleOptionMenuItem::NotCheckable && !pItem->checked )
	{
		QStyleOptionMenuItem item( *pItem );
		int iconWidth = qMax( item.maxIconWidth, 12 );
		QRect checkRect( opt->rect.x() + 1, opt->rect.y() + 1, iconWidth - 2, opt->rect.height() - 2 );
		item.rect = visualRect( opt->direction, opt->rect, checkRect );
		item.palette.setBrush( QPalette::Text, g_TabbedStyleColor_fbdc50 );
		drawPrimitive( PE_IndicatorMenuCheckMark, &item, p, w );
	}
}

void CQTabbedStyle::drawComplexControl( ComplexControl cc, const QStyleOptionComplex *opt, QPainter *p, const QWidget *w ) const
{
	switch ( cc )
	{
	case CC_ScrollBar:
		QProxyStyle::drawComplexControl( CC_ScrollBar, opt, p, w );
		return;
	case CC_Slider:
		QProxyStyle::drawComplexControl( CC_Slider, opt, p, w );
		return;
	case CC_TitleBar:
	case CC_Dial:
	case CC_MdiControls:
		QProxyStyle::drawComplexControl( cc, opt, p, w );
		return;
	case CC_SpinBox:
		DrawSpinBox_6a36a0( CC_SpinBox, opt, p, w );
		return;
	case CC_ToolButton:
		DrawToolButton_6a5ff0( CC_ToolButton, opt, p, w );
		return;
	case CC_ComboBox:
		DrawComboBox_6a3260( CC_ComboBox, opt, p, w );
		return;
	case CC_GroupBox:
		if ( const QStyleOptionGroupBox *pGroupBox = qstyleoption_cast< const QStyleOptionGroupBox * >( opt ) )
		{
			QStyleOptionGroupBox groupBox( *pGroupBox );
			groupBox.features = QStyleOptionFrame::None;
			groupBox.lineWidth = 1;
			groupBox.midLineWidth = 1;
			groupBox.textColor = groupBox.palette.color( QPalette::Text );
			QProxyStyle::drawComplexControl( CC_GroupBox, &groupBox, p, w );
		}
		return;
	}
	QProxyStyle::drawComplexControl( cc, opt, p, w );
}

void CQTabbedStyle::drawControl( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w ) const
{
	switch ( element )
	{
	case CE_HeaderSection:
	case CE_HeaderEmptyArea:
		DrawToolBarFrame_6a2b30( element, opt, p, w );
		return;
	case CE_HeaderLabel:
		DrawHeaderLabel_6a3e30( element, opt, p, w );
		return;
	case CE_TabBarTab:
	case CE_TabBarTabShape:
	case CE_TabBarTabLabel:
	case CE_ProgressBar:
	case CE_ProgressBarGroove:
	case CE_ProgressBarContents:
	case CE_ProgressBarLabel:
	case CE_Header:
	case CE_ItemViewItem:
		QProxyStyle::drawControl( element, opt, p, w );
		return;
	case CE_MenuBarItem:
		DrawMenuItemWithBrush_6a31a0( element, opt, p, w, m_gradient90 );
		return;
	case CE_MenuBarEmptyArea:
		DrawMenuItemWithBrush_6a31a0( element, opt, p, w, m_gradient50 );
		return;
	case CE_MenuItem:
		DrawCheckableMenuItem_6a3ed0( element, opt, p, w, Qt::transparent );
		return;
	case CE_MenuEmptyArea:
		DrawMenuItemWithBrush_6a31a0( element, opt, p, w, g_TabbedStyleColor_fbdb20 );
		return;
	case CE_PushButtonBevel:
		DrawPushButtonBevel_6a5bb0( element, opt, p, w );
		return;
	case CE_PushButtonLabel:
		DrawPushButtonLabel_6a3220( element, opt, p, w );
		return;
	case CE_Splitter:
		DrawSplitter_6a4710( element, opt, p, w );
		return;
	case CE_ScrollBarAddLine:
	case CE_ScrollBarSubLine:
	case CE_ScrollBarAddPage:
	case CE_ScrollBarSubPage:
	case CE_ScrollBarSlider:
	case CE_ScrollBarFirst:
	case CE_ScrollBarLast:
		DrawScrollBarPart_6a4000( element, opt, p, w );
		return;
	case CE_RubberBand:
		QProxyStyle::drawControl( element, opt, p, w );
		return;
	}
	QCommonStyle::drawControl( element, opt, p, w );
}

void CQTabbedStyle::drawPrimitive( PrimitiveElement pe, const QStyleOption *opt, QPainter *p, const QWidget *w ) const
{
	switch ( pe )
	{
	case PE_IndicatorBranch:
		DrawIndicatorBranch_6a3be0( pe, opt, p, w );
		return;
	case PE_IndicatorCheckBox:
		DrawCheckIndicator_6a2f40( pe, opt, p, w );
		return;
	case PE_IndicatorRadioButton:
		DrawRadioIndicator_6a3060( pe, opt, p, w );
		return;
	case PE_PanelLineEdit:
		DrawPrimitive_6a49c0( pe, opt, p, w );
		return;
	case PE_FrameGroupBox:
		p->setPen( opt->palette.color( QPalette::Button ) );
		p->drawRoundedRect( opt->rect.adjusted( 0, 0, -1, -1 ), 3.0, 3.0 );
		return;
	case PE_Frame:
		if ( w )
		{
			if ( w->inherits( "QPlainTextEdit" ) || w->inherits( "QAbstractScrollArea" ) )
			{
				p->setPen( opt->palette.color( QPalette::Button ) );
				p->drawRect( opt->rect.adjusted( 0, 0, -1, -1 ) );
				return;
			}
			QProxyStyle::drawPrimitive( pe, opt, p, w );
			return;
		}
		QProxyStyle::drawPrimitive( pe, opt, p, 0 );
		return;
	case PE_FrameFocusRect:
		return;
	case PE_FrameLineEdit:
		if ( opt->state & State_HasFocus )
		{
			DrawRoundedFrame_6a2e60( p, opt->rect );
			return;
		}
		p->setPen( opt->palette.color( QPalette::Button ) );
		p->drawRect( opt->rect.adjusted( 0, 0, -1, -1 ) );
		return;
	case PE_PanelMenu:
		p->fillRect( opt->rect, g_TabbedStyleColor_fbdb20 );
		return;
	case PE_PanelStatusBar:
		p->fillRect( opt->rect, opt->palette.color( QPalette::Base ) );
		return;
	case PE_PanelItemViewItem:
		QProxyStyle::drawPrimitive( pe, opt, p, w );
		return;
	case PE_IndicatorProgressChunk:
		QCommonStyle::drawPrimitive( pe, opt, p, w );
		return;
	}
	QProxyStyle::drawPrimitive( pe, opt, p, w );
}

void DrawSplitterGrip_006a2bc0( QPainter *pPainter, Qt::Orientation orientation, const QRect &rect )
{
	static QColor s_dark( 0x75, 0x75, 0x74 );
	static QColor s_light( 0x9a, 0x9a, 0x9a );
	QRect r = rect;
	r.setWidth( 2 );
	r.setHeight( 2 );
	if ( orientation == Qt::Vertical )
	{
		r.moveTop( r.top() + 3 );
		pPainter->fillRect( r, s_light );
		r.moveLeft( r.left() + 5 );
		pPainter->fillRect( r, s_light );
		r.moveLeft( r.left() + 5 );
		pPainter->fillRect( r, s_light );
		r = rect;
		r.setWidth( 1 );
		r.setHeight( 1 );
		r.moveTop( r.top() + 3 );
		pPainter->fillRect( r, s_dark );
		r.moveLeft( r.left() + 5 );
		pPainter->fillRect( r, s_dark );
		r.moveLeft( r.left() + 5 );
		pPainter->fillRect( r, s_light );
	}
	else
	{
		r.moveLeft( r.left() + 3 );
		pPainter->fillRect( r, s_light );
		r.moveTop( r.top() + 5 );
		pPainter->fillRect( r, s_light );
		r.moveTop( r.top() + 5 );
		pPainter->fillRect( r, s_light );
		r = rect;
		r.setWidth( 1 );
		r.setHeight( 1 );
		r.moveLeft( r.left() + 3 );
		pPainter->fillRect( r, s_light );
		r.moveTop( r.top() + 5 );
		pPainter->fillRect( r, s_light );
		r.moveTop( r.top() + 5 );
		pPainter->fillRect( r, s_light );
	}
}

// Near miss (score 99): only the line-drawing tail differs (register order and a tail merge).
void CQTabbedStyle::DrawSplitter_6a4710( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w ) const
{
	QColor bgColor = g_TabbedStyleColor_fbdc20;
	int nHandleDelta = 0;
	QColor frameColor( Qt::transparent );
	if ( w )
	{
		QVariant bg = w->property( "backgroundColor" );
		if ( bg.isValid() )
			bgColor = bg.value< QColor >();
		QVariant delta = w->property( "handleDelta" );
		if ( delta.isValid() )
			nHandleDelta = delta.toInt();
		QVariant frame = w->property( "frameColor" );
		if ( frame.isValid() )
			frameColor = frame.value< QColor >();
	}
	p->fillRect( opt->rect, bgColor );
	const QSplitter *pSplitter = dynamic_cast< const QSplitter * >( w );
	if ( pSplitter )
	{
		Qt::Orientation orient = pSplitter->orientation();
		int nCount = pSplitter->count();
		for ( int i = 1; i < nCount; i++ )
		{
			QSplitterHandle *pHandle = pSplitter->handle( i );
			QRect r = pHandle->rect();
			if ( orient == Qt::Horizontal )
			{
				r.setLeft( r.left() - 1 );
				int nOffset = (int)( r.height() * 0.5 - 3.0 );
				r.setBottom( nOffset + 6 );
				r.setTop( nOffset + nHandleDelta );
			}
			else
			{
				int nOffset = (int)( r.width() * 0.5 - 3.0 );
				r.setRight( nOffset + 6 );
				r.setLeft( nOffset + nHandleDelta );
				r.setTop( r.top() - 1 );
			}
			DrawSplitterGrip_006a2bc0( p, orient, r );
			p->setPen( frameColor );
			if ( orient == Qt::Horizontal )
			{
				p->drawLine( opt->rect.topLeft(), opt->rect.topRight() );
				p->drawLine( opt->rect.bottomLeft(), opt->rect.bottomRight() );
			}
			else
			{
				p->drawLine( opt->rect.topRight(), opt->rect.bottomRight() );
				p->drawLine( opt->rect.topLeft(), opt->rect.bottomLeft() );
			}
		}
	}
}

// Inline helper: the QRect(QPoint, QPoint) ctor is only imported (not inlined) when it is built
// inside an inline helper like this one.
static inline QRect FrameRect( const QRect &r ) { return QRect( r.topLeft(), QPoint( r.right() - 1, r.bottom() - 1 ) ); }

void CQTabbedStyle::DrawComboBox_6a3260( ComplexControl cc, const QStyleOptionComplex *opt, QPainter *p, const QWidget *widget ) const
{
	if ( const QStyleOptionComboBox *cmb = qstyleoption_cast< const QStyleOptionComboBox * >( opt ) )
	{
		QBrush editBrush = cmb->palette.brush( QPalette::Base );
		if ( cmb->subControls & SC_ComboBoxFrame )
		{
			if ( cmb->frame )
			{
				p->setPen( cmb->palette.color( QPalette::Button ) );
				p->drawRoundedRect( FrameRect( opt->rect ), 3.0, 3.0 );
			}
			else
			{
				p->fillRect( opt->rect, editBrush );
			}
		}
		if ( cmb->subControls & SC_ComboBoxArrow )
		{
			State flags = State_None;
			QRect ar = proxy()->subControlRect( CC_ComboBox, cmb, SC_ComboBoxArrow, widget );
			bool sunkenArrow = cmb->activeSubControls == SC_ComboBoxArrow && cmb->state & State_Sunken;
			if ( sunkenArrow )
			{
				p->setPen( cmb->palette.dark().color() );
				p->setBrush( cmb->palette.brush( QPalette::Button ) );
				p->drawRoundedRect( ar.adjusted( 0, 0, -1, -1 ), 2.0, 2.0 );
			}
			ar.adjust( 2, 2, -2, -2 );
			if ( opt->state & State_Enabled )
				flags |= State_Enabled;
			if ( opt->state & State_HasFocus )
				flags |= State_HasFocus;
			if ( sunkenArrow )
				flags |= State_Sunken;
			QStyleOption arrowOpt( 0 );
			arrowOpt.rect = ar.adjusted( 1, 1, -1, -1 );
			arrowOpt.palette = cmb->palette;
			arrowOpt.palette.setColor( QPalette::Mid, arrowOpt.palette.color( QPalette::Light ) );
			arrowOpt.palette.setColor( QPalette::Light, Qt::transparent );
			arrowOpt.state = flags;
			proxy()->drawPrimitive( PE_IndicatorArrowDown, &arrowOpt, p, widget );
		}
		if ( cmb->subControls & SC_ComboBoxEditField )
		{
			QRect re = proxy()->subControlRect( CC_ComboBox, cmb, SC_ComboBoxEditField, widget );
			p->setPen( cmb->palette.text().color() );
			p->setBackground( ( cmb->state & State_HasFocus ) ? cmb->palette.highlight() : cmb->palette.window() );
			if ( cmb->state & State_HasFocus && !cmb->editable )
			{
				QStyleOptionFocusRect focus;
				focus.QStyleOption::operator=( *cmb );
				focus.rect = subElementRect( SE_ComboBoxFocusRect, cmb, widget );
				focus.state |= State_FocusAtBorder;
				focus.backgroundColor = cmb->palette.highlight().color();
				proxy()->drawPrimitive( PE_FrameFocusRect, &focus, p, widget );
			}
			if ( cmb->state & State_HasFocus )
			{
				DrawRoundedFrame_6a2e60( p, opt->rect );
				p->setPen( cmb->palette.text().color() );
			}
		}
	}
}

void CQTabbedStyle::DrawSpinBox_6a36a0( ComplexControl cc, const QStyleOptionComplex *opt, QPainter *p, const QWidget *widget ) const
{
	if ( const QStyleOptionSpinBox *sb = qstyleoption_cast< const QStyleOptionSpinBox * >( opt ) )
	{
		QStyleOptionSpinBox copy = *sb;
		PrimitiveElement pe;
		bool enabled = opt->state & State_Enabled;
		if ( sb->frame && ( sb->subControls & SC_SpinBoxFrame ) )
		{
			p->setPen( sb->palette.color( QPalette::Button ) );
			p->drawRoundedRect( FrameRect( opt->rect ), 3.0, 3.0 );
		}

		QPalette shadePal( opt->palette );
		shadePal.setColor( QPalette::Button, opt->palette.light().color() );
		shadePal.setColor( QPalette::Light, opt->palette.button().color() );

		if ( sb->subControls & SC_SpinBoxUp )
		{
			copy.subControls = SC_SpinBoxUp;
			QPalette pal2 = sb->palette;
			if ( !( sb->stepEnabled & QAbstractSpinBox::StepUpEnabled ) )
			{
				pal2.setCurrentColorGroup( QPalette::Disabled );
				copy.state &= ~State_Enabled;
			}
			copy.palette = pal2;
			if ( sb->activeSubControls == SC_SpinBoxUp && ( sb->state & State_Sunken ) )
			{
				copy.state |= State_On;
				copy.state |= State_Sunken;
			}
			else
			{
				copy.state |= State_Raised;
				copy.state &= ~State_Sunken;
			}
			pe = ( sb->buttonSymbols == QAbstractSpinBox::PlusMinus ? PE_IndicatorSpinPlus : PE_IndicatorSpinUp );
			copy.rect = proxy()->subControlRect( CC_SpinBox, sb, SC_SpinBoxUp, widget );
			if ( copy.state & ( State_Sunken | State_On ) )
				p->fillRect( copy.rect, copy.palette.color( QPalette::Button ) );
			p->setPen( copy.palette.color( QPalette::Button ) );
			p->drawLine( copy.rect.topLeft(), copy.rect.bottomLeft() );
			p->drawLine( copy.rect.bottomLeft(), copy.rect.bottomRight() );
			copy.rect.adjust( 4, 1, -5, -1 );
			if ( ( !enabled || !( sb->stepEnabled & QAbstractSpinBox::StepUpEnabled ) )
				&& proxy()->styleHint( SH_EtchDisabledText, opt, widget ) )
			{
				QStyleOptionSpinBox lightCopy = copy;
				lightCopy.rect.adjust( 1, 1, 1, 1 );
				lightCopy.palette.setBrush( QPalette::ButtonText, copy.palette.light() );
				proxy()->drawPrimitive( pe, &lightCopy, p, widget );
			}
			proxy()->drawPrimitive( pe, &copy, p, widget );
		}

		if ( sb->subControls & SC_SpinBoxDown )
		{
			copy.subControls = SC_SpinBoxDown;
			copy.state = sb->state;
			QPalette pal2 = sb->palette;
			if ( !( sb->stepEnabled & QAbstractSpinBox::StepDownEnabled ) )
			{
				pal2.setCurrentColorGroup( QPalette::Disabled );
				copy.state &= ~State_Enabled;
			}
			copy.palette = pal2;
			if ( sb->activeSubControls == SC_SpinBoxDown && ( sb->state & State_Sunken ) )
			{
				copy.state |= State_On;
				copy.state |= State_Sunken;
			}
			else
			{
				copy.state |= State_Raised;
				copy.state &= ~State_Sunken;
			}
			pe = ( sb->buttonSymbols == QAbstractSpinBox::PlusMinus ? PE_IndicatorSpinMinus : PE_IndicatorSpinDown );
			copy.rect = proxy()->subControlRect( CC_SpinBox, sb, SC_SpinBoxDown, widget );
			if ( copy.state & ( State_Sunken | State_On ) )
				p->fillRect( copy.rect, copy.palette.color( QPalette::Button ) );
			p->setPen( copy.palette.color( QPalette::Button ) );
			p->drawLine( copy.rect.topLeft(), copy.rect.bottomLeft() );
			p->drawLine( copy.rect.topLeft(), copy.rect.topRight() );
			copy.rect.adjust( 4, 0, -5, -1 );
			if ( ( !enabled || !( sb->stepEnabled & QAbstractSpinBox::StepDownEnabled ) )
				&& proxy()->styleHint( SH_EtchDisabledText, opt, widget ) )
			{
				QStyleOptionSpinBox lightCopy = copy;
				lightCopy.rect.adjust( 1, 1, 1, 1 );
				lightCopy.palette.setBrush( QPalette::ButtonText, copy.palette.light() );
				proxy()->drawPrimitive( pe, &lightCopy, p, widget );
			}
			proxy()->drawPrimitive( pe, &copy, p, widget );
		}
	}
}

void CQTabbedStyle::DrawPushButtonBevel_6a5bb0( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w ) const
{
	const QAbstractButton *pButton = qobject_cast< const QAbstractButton * >( w );
	bool bCheckable = pButton && pButton->isCheckable();
	const QStyleOptionButton *button = qstyleoption_cast< const QStyleOptionButton * >( opt );
	if ( !button )
		return;

	bool bFlat = ( button->features & QStyleOptionButton::Flat ) == QStyleOptionButton::Flat;
	bool bMouseOver = ( button->state & State_MouseOver ) == State_MouseOver;
	bool bSelected = ( button->state & State_Selected ) == State_Selected;
	bool bOn = ( button->state & State_On ) == State_On;
	bool bSunken = ( button->state & State_Sunken ) == State_Sunken;

	QIcon::Mode mode;
	QIcon::State state = QIcon::Off;
	if ( !( button->state & State_Enabled ) )
	{
		mode = QIcon::Disabled;
		if ( bCheckable )
			state = bSelected ? QIcon::On : QIcon::Off;
	}
	else
	{
		mode = bMouseOver ? QIcon::Active : QIcon::Normal;
		if ( bCheckable )
		{
			if ( bSelected || bOn )
				state = QIcon::On;
		}
		else
		{
			state = bSunken ? QIcon::On : QIcon::Off;
		}
	}

	if ( button->text.isEmpty() )
	{
		QPixmap pm = button->icon.pixmap( button->iconSize, mode, state );
		p->drawPixmap( QPointF( ( button->rect.width() - pm.size().width() ) / 2, ( button->rect.height() - pm.size().height() ) / 2 ), pm );
		return;
	}

	if ( bFlat )
	{
		if ( mode == QIcon::Disabled )
		{
			p->setPen( QColor( 0x4e, 0x4d, 0x4d ) );
			p->setBrush( QColor( 0x46, 0x46, 0x46 ) );
		}
		else
		{
			p->setPen( QColor( 0x51, 0x50, 0x4f ) );
			p->setBrush( QColor( 0x49, 0x49, 0x49 ) );
		}
	}
	else if ( mode == QIcon::Normal )
	{
		p->setPen( QColor( 0x6e, 0x6d, 0x6a ) );
		p->setBrush( QColor( 0x54, 0x52, 0x51 ) );
	}
	else if ( mode == QIcon::Disabled )
	{
		p->setPen( QColor( 0x4b, 0x4a, 0x49 ) );
		p->setBrush( QColor( 0x43, 0x43, 0x42 ) );
	}
	else if ( mode == QIcon::Selected )
	{
		p->setPen( QColor( 0x6c, 0x68, 0x62 ) );
		p->setBrush( QColor( 0x32, 0x32, 0x31 ) );
	}
	else if ( mode == QIcon::Active )
	{
		if ( state == QIcon::Off )
		{
			p->setPen( QColor( 0x7b, 0x79, 0x74 ) );
			p->setBrush( QColor( 0x51, 0x4f, 0x4d ) );
		}
		else
		{
			p->setPen( QColor( 0x6d, 0x67, 0x61 ) );
			p->setBrush( QColor( 0x1d, 0x1d, 0x1c ) );
		}
	}
	else
	{
		return;
	}
	p->drawRoundedRect( button->rect.adjusted( 1, 1, -2, -2 ), 3.0, 3.0 );
}

static inline QRect InsetRect( const QRect &r ) { return QRect( QPoint( r.left() + 1, r.top() + 1 ), QPoint( r.right() - 2, r.bottom() - 2 ) ); }

void CQTabbedStyle::DrawScrollBarPart_6a4000( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w ) const
{
	const QStyleOptionSlider *pSlider = qstyleoption_cast< const QStyleOptionSlider * >( opt );
	if ( !pSlider )
		return;
	bool bMouseOver = ( opt->state & State_MouseOver ) == State_MouseOver;
	bool bSunken = ( opt->state & State_Sunken ) == State_Sunken;
	switch ( element )
	{
	case CE_ScrollBarAddPage:
	case CE_ScrollBarSubPage:
		p->fillRect( opt->rect, g_TabbedStyleColor_fbdb90 );
		return;
	case CE_ScrollBarSlider:
		p->fillRect( opt->rect, g_TabbedStyleColor_fbdb90 );
		p->setPen( opt->palette.color( QPalette::Button ) );
		p->setBrush( opt->palette.color( QPalette::Button ) );
		p->drawRoundedRect( InsetRect( opt->rect ), 3.0, 3.0 );
		return;
	case CE_ScrollBarAddLine:
		p->fillRect( opt->rect, ( bSunken && bMouseOver ) ? g_TabbedStyleColor_fbdb90 : opt->palette.button().color() );
		p->setPen( g_TabbedStyleColor_fbdbb0 );
		p->setBrush( Qt::NoBrush );
		p->drawRect( FrameRect( opt->rect ) );
		if ( pSlider->orientation == Qt::Horizontal )
			p->drawPixmap( (int)( opt->rect.x() + opt->rect.width() * 0.5 - 1.0 ), (int)( opt->rect.y() + opt->rect.height() * 0.5 - 2.0 ), m_iconf0.pixmap( QSize( 7, 5 ) ) );
		else
			p->drawPixmap( (int)( opt->rect.x() + opt->rect.width() * 0.5 - 2.0 ), (int)( opt->rect.y() + opt->rect.height() * 0.5 - 1.0 ), m_iconf8.pixmap( QSize( 5, 7 ) ) );
		return;
	case CE_ScrollBarSubLine:
		p->fillRect( opt->rect, ( bSunken && bMouseOver ) ? g_TabbedStyleColor_fbdb90 : opt->palette.button().color() );
		p->setPen( g_TabbedStyleColor_fbdbb0 );
		p->setBrush( Qt::NoBrush );
		p->drawRect( opt->rect.adjusted( 0, 0, -1, -1 ) );
		if ( pSlider->orientation == Qt::Horizontal )
			p->drawPixmap( (int)( opt->rect.x() + opt->rect.width() * 0.5 - 1.0 ), (int)( opt->rect.y() + opt->rect.height() * 0.5 - 2.0 ), m_iconec.pixmap( QSize( 7, 5 ) ) );
		else
			p->drawPixmap( (int)( opt->rect.x() + opt->rect.width() * 0.5 - 2.0 ), (int)( opt->rect.y() + opt->rect.height() * 0.5 - 1.0 ), m_iconf4.pixmap( QSize( 5, 7 ) ) );
		return;
	case CE_ScrollBarFirst:
	case CE_ScrollBarLast:
		QProxyStyle::drawControl( element, opt, p, w );
		return;
	}
}

void CQTabbedStyle::DrawToolButton_6a5ff0( ComplexControl cc, const QStyleOptionComplex *opt, QPainter *p, const QWidget *widget ) const
{
	const QAbstractButton *pButton = qobject_cast< const QAbstractButton * >( widget );
	bool bCheckable = pButton && pButton->isCheckable();
	const QStyleOptionToolButton *toolbutton = qstyleoption_cast< const QStyleOptionToolButton * >( opt );
	if ( !toolbutton )
		return;

	bool bOn = ( toolbutton->state & State_On ) == State_On;
	bool bSunken = ( toolbutton->state & State_Sunken ) == State_Sunken;
	QIcon::Mode mode = QIcon::Normal;
	QIcon::State state = QIcon::Off;
	if ( !( toolbutton->state & State_Enabled ) )
	{
		mode = QIcon::Disabled;
		if ( bCheckable )
			state = bOn ? QIcon::On : QIcon::Off;
	}
	else
	{
		if ( bCheckable )
		{
			mode = QIcon::Selected;
			if ( bOn )
				state = QIcon::On;
			else
				state = bSunken ? QIcon::On : QIcon::Off;
		}
		else
		{
			state = bSunken ? QIcon::On : QIcon::Off;
		}
	}

	QPixmap pm = toolbutton->icon.pixmap( toolbutton->rect.size(), mode, state );
	if ( pm.isNull() )
	{
		if ( toolbutton->arrowType == Qt::NoArrow )
		{
			p->setPen( toolbutton->palette.color( QPalette::Light ) );
			p->setBrush( toolbutton->palette.color( QPalette::Button ) );
			p->drawRoundedRect( toolbutton->rect.adjusted( 0, 0, -1, -1 ), 3.0, 3.0 );
		}
		else
		{
			p->setPen( toolbutton->palette.color( QPalette::Light ) );
			p->setBrush( toolbutton->palette.color( QPalette::Button ) );
			if ( toolbutton->arrowType == Qt::LeftArrow || toolbutton->arrowType == Qt::RightArrow )
			{
				int nOffset = ( toolbutton->arrowType == Qt::LeftArrow );
				QPixmap arrow = ( toolbutton->arrowType == Qt::LeftArrow ) ? m_iconec.pixmap( QSize( 7, 5 ) ) : m_iconf0.pixmap( QSize( 7, 5 ) );
				p->drawRoundedRect( QRect( (int)( toolbutton->rect.x() + toolbutton->rect.width() * 0.5 - 4.0 ), (int)( toolbutton->rect.y() + toolbutton->rect.height() * 0.5 - 5.0 ), 9, 10 ), 3.0, 3.0 );
				p->drawPixmap( (int)( toolbutton->rect.x() + toolbutton->rect.width() * 0.5 - nOffset ), (int)( toolbutton->rect.y() + toolbutton->rect.height() * 0.5 - 2.0 ), arrow );
			}
			else
			{
				QPixmap arrow = ( toolbutton->arrowType == Qt::UpArrow ) ? m_iconf4.pixmap( QSize( 5, 7 ) ) : m_iconf8.pixmap( QSize( 5, 7 ) );
				p->drawRoundedRect( QRect( (int)( toolbutton->rect.x() + toolbutton->rect.width() * 0.5 - 4.0 ), (int)( toolbutton->rect.y() + toolbutton->rect.height() * 0.5 - 5.0 ), 10, 10 ), 3.0, 3.0 );
				p->drawPixmap( (int)( toolbutton->rect.x() + toolbutton->rect.width() * 0.5 - 1.0 ), (int)( toolbutton->rect.y() + toolbutton->rect.height() * 0.5 - 1.0 ), arrow );
			}
		}
	}
	else
	{
		p->drawPixmap( toolbutton->rect, pm );
	}
	if ( toolbutton->text.size() > 0 )
		QProxyStyle::drawControl( CE_ToolButtonLabel, toolbutton, p, widget );
}

// CQTabbedWindowTabBarStyle (stock 0x716ae0..0x717260).
// DECOMP: qt
// DECOMP: soft=??_ECQTabbedWindowTabBarStyle@@UAEPAXI@Z



#include "qtwidgets/tabbedwindow_tabbarstyle.h"

CQTabbedWindowTabBarStyle::CQTabbedWindowTabBarStyle()
{
	m_tabIcon.addFile( "tools:images/valve_style/tab-selected.png", QSize( 132, 28 ), QIcon::Selected, QIcon::On );
	m_tabIcon.addFile( "tools:images/valve_style/tab-deselected.png", QSize( 132, 28 ), QIcon::Selected, QIcon::Off );
}

QRect CQTabbedWindowTabBarStyle::subElementRect( SubElement r, const QStyleOption *opt, const QWidget *widget ) const
{
	if ( r != SE_TabBarTabText )
		return CQTabbedStyle::subElementRect( r, opt, widget );
	QRect rect = CQTabbedStyle::subElementRect( SE_TabBarTabText, opt, widget );
	rect.setTop( 6 );
	rect.setBottom( 33 );
	return rect;
}

CQTabbedWindowTabBarStyle::~CQTabbedWindowTabBarStyle()
{
}

void CQTabbedWindowTabBarStyle::DrawTabShape_717040( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w ) const
{
	if ( const QStyleOptionTab *pTab = qstyleoption_cast< const QStyleOptionTab * >( opt ) )
	{
		QRect rect = pTab->rect;
		rect.moveTop( 4 );
		rect.setLeft( rect.left() + 4 );
		QPixmap pixmap = m_tabIcon.pixmap( QSize( rect.width(), 28 ), QIcon::Selected, ( pTab->state & QStyle::State_Selected ) ? QIcon::On : QIcon::Off );
		QRectF source;
		p->drawPixmap( QRectF( rect ), pixmap, source );
	}
}

void CQTabbedWindowTabBarStyle::drawControl( ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w ) const
{
	if ( element != CE_TabBarTabShape )
	{
		CQTabbedStyle::drawControl( element, opt, p, w );
		return;
	}
	DrawTabShape_717040( CE_TabBarTabShape, opt, p, w );
}

#include "qtwidgets/palette.inl"
#include "qtwidgets/slider.h"
void CQPresetSlider::paintEvent( QPaintEvent *e )
{
	QRect r( 0, 0, width() - 1, height() - 1 );
	float flDelta = m_flDelta;
	if ( flDelta > 0.0f )
	{
		QPainter painter( this );
		QRect fill( 0, 0, (int)( r.width() * flDelta ), r.height() );
		QColor color = palette().color( QPalette::Active, QPalette::WindowText );
		color.setAlpha( 40 );
		{
			QBrush brush( color, Qt::SolidPattern );
			painter.setBrush( brush );
		}
		painter.setPen( Qt::NoPen );
		painter.drawRect( fill );
	}

	QPainter painter( this );
	style()->drawItemText( &painter, r, Qt::AlignCenter, palette(), true, m_Text );
}


// CQSlider::PaintFillStandard (stock 0x6bf570).
// DECOMP: qt define=QT_NO_EXCEPTIONS


#include "qtwidgets/slider.h"

void CQSlider::PaintFillStandard( QPainter *p )
{
	QColor c = palette().color( QPalette::Active, QPalette::Window );
	if ( isEnabled() )
	{
		m_b70 ? p->setBrush( c.darker( 115 ) ) : p->setBrush( c.darker( 108 ) );
	}
	else
	{
		c = palette().color( QPalette::Disabled, QPalette::Window );
		m_b70 ? p->setBrush( c.darker( 107 ) ) : p->setBrush( c.darker( 104 ) );
	}
}

// CQSlider paint helpers (round 5). PaintBackgroundCapsule 0x6bfc10 does NOT match yet (see NOTES.md).
// DECOMP: qt define=QT_NO_EXCEPTIONS


#include "qtwidgets/slider.h"

static inline void SetPenV( QPainter *p, QColor c ) { p->setPen( c ); }
void CQSlider::PaintBackgroundCapsule( QPainter *p )
{
	QColor c;
	c = palette().color( QPalette::Active, QPalette::Window );
	if ( isEnabled() )
	{
		m_b70 ? SetPenV( p, c.darker( 115 ) ) : SetPenV( p, c.darker( 108 ) );
	}
	else
	{
		c = palette().color( QPalette::Disabled, QPalette::Window );
		m_b70 ? SetPenV( p, c.darker( 107 ) ) : SetPenV( p, c.darker( 104 ) );
	}
	p->setRenderHint( QPainter::Antialiasing, true );
	int w = width() - 2;
	int h = height() - 8;
	p->drawRoundedRect( QRectF( 1.0, 4.0, w, h ), 4.0, 3.0 );
	p->setRenderHint( QPainter::Antialiasing, false );
}

// CQSlider::PaintValueHandle (stock 0x6bfdf0). MATCH: light/dark go through inline helpers that return QColor by value.
// DECOMP: qt define=QT_NO_EXCEPTIONS



#include "qtwidgets/slider.h"


static inline QColor Light( const QColor &c, int f ) { return c.lighter( f ); }
static inline QColor Dark( const QColor &c, int f ) { return c.darker( f ); }








void CQSlider::PaintValueHandle( QPainter *p, QRect r, double value, bool bCurrent )
{
	double flScale = 1.0 / ( m_flMaximum - m_flMinimum );
	float flDefaultX = ( m_flDefaultValue - m_flMinimum ) * flScale * ( width() - 4 );
	float flValueX = ( value - m_flMinimum ) * flScale * ( width() - 4 );
	QLinearGradient grad( flDefaultX, 0, flValueX, 0 );
	QColor c = palette().color( QPalette::Active, QPalette::WindowText );
	if ( bCurrent )
	{
		c.setAlpha( 12 );
		grad.setColorAt( 0, c );
		grad.setColorAt( 1, Light( c, 101 ) );
	}
	else if ( isEnabled() )
	{
		switch ( m_nDragState )
		{
		case 1:
		case 2:
			c.setAlpha( 45 );
			grad.setColorAt( 0, c );
			grad.setColorAt( 1, Light( c, 101 ) );
			break;
		case 3:
			c.setAlpha( 32 );
			grad.setColorAt( 0, c );
			grad.setColorAt( 1, Light( c, 101 ) );
			break;
		case 12:
		case 14:
			c.setAlpha( 61 );
			grad.setColorAt( 0, Dark( c, 101 ) );
			grad.setColorAt( 1, Light( c, 102 ) );
			break;
		case 13:
		case 15:
			c.setAlpha( 99 );
			grad.setColorAt( 0, Dark( c, 108 ) );
			grad.setColorAt( 1, Light( c, 104 ) );
			break;
		default:
			c.setAlpha( 40 );
			grad.setColorAt( 0, c );
			grad.setColorAt( 1, c );
			break;
		}
	}
	else
	{
		c = palette().color( QPalette::Disabled, QPalette::WindowText );
		c.setAlpha( 30 );
		grad.setColorAt( 0, c );
		grad.setColorAt( 1, c );
	}
	p->setPen( QColor( 35, 35, 35, 20 ) );
	p->setBrush( grad );
	p->drawRect( QRectF( flDefaultX + 1.5f, r.top(), flValueX - flDefaultX, r.bottom() ) );
}

// CQSlider tab line (0x6c4d00). ValueToPixel is defined in this TU before PaintTabLine, as in stock
// slider.cpp (0x6c2c90 < 0x6c4d00): c2 then knows the call cannot touch the local QRect, so the copy store
// has no edge to the call and `sub esp, 8` wins the scheduler tie.
// DECOMP: qt define=QT_NO_EXCEPTIONS


#include "qtwidgets/slider.h"

void CQSlider::SetTabPen( QPainter *p )
{
	p->setBrush( Qt::NoBrush );
	QColor c;
	if ( !isEnabled() )
		c = palette().color( QPalette::Disabled, QPalette::WindowText );
	else
		c = palette().color( QPalette::Active, QPalette::WindowText );
	switch ( m_nDragState )
	{
	case 13:
	case 15:
		if ( m_b70 )
		{
			QColor t = c.lighter( 210 );
			c = t;
		}
		else
		{
			QColor t = c.darker( 210 );
			c = t;
		}
		c.setAlpha( 240 );
		break;
	case 12:
	case 14:
		c.setAlpha( 240 );
		break;
	case 1:
	case 2:
		c.setAlpha( 210 );
		break;
	default:
		if ( hasFocus() )
			c.setAlpha( 140 );
		else if ( m_bDragging )
			c.setAlpha( 255 );
		else
			c.setAlpha( 100 );
		break;
	}
	p->setPen( c );
}

double CQSlider::ValueToPixel( double val )
{
	return ( val - m_flMinimum ) / ( m_flMaximum - m_flMinimum ) * ( width() - 4 ) + 2.0;
}

void CQSlider::PaintTabLine( QPainter *p )
{
	SetTabPen( p );
	if ( m_nDragState != 15 && m_nDragState != 14 && m_nDragState != 13 && m_nDragState != 12 && !m_bDragging )
	{
		const double &v = m_values.at( 0 );
		QRect r;
		r = rect().adjusted( 0, 1, 0, -2 );
		QRectF rf( ValueToPixel( v ), r.top(), 0, r.height() );
		p->drawRect( rf );
		return;
	}
	p->setRenderHint( QPainter::Antialiasing, true );
	float x = ( m_values.at( 0 ) - m_flMinimum ) / ( m_flMaximum - m_flMinimum ) * ( width() - 4 ) + 2.0;
	QRect r;
	r = rect().adjusted( 0, 1, 0, -2 );
	p->drawRect( QRectF( x + 0.5f, r.top() + 0.5, 0, r.height() ) );
	p->setRenderHint( QPainter::Antialiasing, false );
}

