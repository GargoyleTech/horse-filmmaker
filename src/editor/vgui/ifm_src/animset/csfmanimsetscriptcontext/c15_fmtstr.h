// SFM-era tier1/fmtstr.h subset (hl2_src shape; the truncation warning is compiled out).
#ifndef FMTSTR_H
#define FMTSTR_H
#include "tier0/platform.h"
#include "tier1/strtools.h"
#include <stdarg.h>

template <int SIZE_BUF, bool QUIET_TRUNCATION = false >
class CFmtStrN
{
public:
	CFmtStrN()
	{
		InitQuietTruncation();
		m_szBuf[ 0 ] = 0;
		m_nLength = 0;
	}

	const char *sprintf( const char *pszFormat, ... )
	{
		int result;
		va_list arg_ptr;
		bool bTruncated = false;
		static int scAsserted = 0;

		InitQuietTruncation();
		va_start( arg_ptr, pszFormat );
		result = V_vsnprintfRet( m_szBuf, SIZE_BUF - 1, pszFormat, arg_ptr, &bTruncated );
		va_end( arg_ptr );

		m_szBuf[ SIZE_BUF - 1 ] = 0;
		if ( bTruncated && !m_bQuietTruncation && scAsserted < 5 )
		{
			scAsserted++;
		}
		m_nLength = result;
		return m_szBuf;
	}

	operator const char *() const { return m_szBuf; }
	char *Access() { return m_szBuf; }

	CFmtStrN<SIZE_BUF,QUIET_TRUNCATION> & operator=( const char *pchValue )
	{
		V_strncpy( m_szBuf, pchValue, SIZE_BUF );
		m_nLength = V_strlen( m_szBuf );
		return *this;
	}

	int Length() const { return m_nLength; }

protected:
	virtual void InitQuietTruncation() { m_bQuietTruncation = true; }	// release builds force quiet

	bool m_bQuietTruncation;

private:
	char m_szBuf[ SIZE_BUF ];
	int m_nLength;
};

#define FMTSTR_STD_LEN 256
typedef CFmtStrN<FMTSTR_STD_LEN> CFmtStr;
#endif
