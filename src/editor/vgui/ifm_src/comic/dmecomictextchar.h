//============ Copyright (c) Valve Corporation, All rights reserved. ============

#ifndef COMICTEXTCHAR_H
#define COMICTEXTCHAR_H

#ifdef _WIN32
#pragma once
#endif

#define LIBCAIRO_EXPORTS
#include <cairo.h>
#include <cairo-win32.h>

#include "dmecomictextstyle.h"

class CDmeComicTextChar : public CDmElement
{
	DEFINE_ELEMENT( CDmeComicTextChar, CDmElement );

public:
	virtual void SetWCHAR( wchar_t unichar );
	
	virtual wchar_t GetWCHAR();
	virtual const char *GetUTF8Char();
	virtual bool IsMultiByte();
	virtual int GetCharLength( );

	// SFM: no style element any more (stock vftable 0xa8c85c has 32 slots; slot 19 is the font-face setter)
	// declared (not virtual, not defined) only so donor callers still compile
	void SetStyle( CDmeComicTextStyle *pStyle );
	CDmeComicTextStyle *GetStyle();

	virtual void SetFontFaceName( const char *fontFaceName );
	virtual const char *GetFontFaceName();
	virtual void SetFontSize( float fontSize );
	virtual float GetFontSize();
	virtual void SetColor( Color color );
	virtual Color GetColor();
	virtual void SetBold( bool isBold );
	virtual bool IsBold();
	virtual void SetItalic( bool isItalic);
	virtual bool IsItalic();

	virtual bool IsWhitespace();
	virtual bool IsPunctuation();
	virtual bool IsAlphaNumeric();

	// SFM: non-virtual style helpers (names invented)
	void Unk_ApplyDefaultStyle_20eb0();	// 0x20eb0: balloon font defaults from the comic settings
	void Unk_CopyStyleFrom_20bb0( CDmeComicTextChar *pOther );	// 0x20bb0
	static CDmeComicTextChar *Unk_GetDefaultTextChar_210d0();	// 0x210d0: lazily created ' ' char with the default style

private:
	// SFM: stock attribute table (AllocatedSize 0x9c): the style element is replaced by per-char attributes
	CDmaString m_FontFaceName;	// +0x5c "fontFaceName"
	CDmaVar< float > m_flFontSize;	// +0x64 "fontSize"
	CDmaColor m_Color;	// +0x6c "color"
	CDmaVar< bool > m_bIsBold;	// +0x74 "isBold"
	CDmaVar< bool > m_bIsItalic;	// +0x7c "isItalic"
	CDmaVar < int > m_WCHAR;	// +0x84 "wchar"
	CDmaString m_UTF8Char;	// +0x8c "char"
	CDmaVar <bool> m_bIsMultiByte;	// +0x94 "isMultibyte"
};

#endif // COMICTEXTSTRING_H