#pragma once

#include <atlstr.h>

/*!
 * URL of a page in the online Felix manual (GitHub Pages).
 *
 * page is a file name in docs/manual/en and docs/manual/jp, for example
 * "word.html". The Japanese manual is used when japanese is true.
 */
inline CString felix_manual_url( LPCTSTR page, bool japanese )
{
	CString url( _T("https://ginstrom.github.io/felix-cat/manual/") ) ;
	url += japanese ? _T("jp/") : _T("en/") ;
	url += page ;
	return url ;
}
