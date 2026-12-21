// app_state.cpp: implementation of the app_state class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "app_state.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
static const wchar_t maru_char_array[] =
{
	0x0021	// EXCLAMATION MARK
	, 0x002E	// FULL STOP
	, 0x003F	// QUESTION MARK

	, 0x3002	// IDEOGRAPHIC FULL STOP
	, 0xFF61	// HALFWIDTH IDEOGRAPHIC FULL STOP

	, 0xFF0E	// FULLWIDTH FULL STOP
	, 0xFF1F	// FULLWIDTH QUESTION MARK
	, 0xFF01	// FULLWIDTH EXCLAMATION MARK

	, L'\0'		// end of array
} ;

/*!
 * CTOR. Sets default values.
 */
app_state::app_state() 
{
	setDefaults() ;
}

app_state::app_data::app_data() : 
	m_toolbar_visible(TRUE),
	m_preferred_gui_lang(PREF_LANG_ENGLISH),
	m_font_color(TRUE),
	m_font_bold(TRUE),
	m_font_italic(TRUE),
	m_font_underline(TRUE),
	m_skipNumbers(TRUE),
	m_skipJ(NO_SKIP),
	m_freshInstall(TRUE),
	m_select_spaces(TRUE),
	m_navigation_type(NAV_TYPE_ASK),
	m_shortcuts_active(TRUE),
	m_raise_felix(FALSE)
{
	set_segchars_to_defaults() ;
}

void app_state::app_data::set_segchars_to_defaults()
{
	// Segment-ending characters
	ZeroMemory(m_segChars, SEG_CHAR_SIZE  * sizeof(TCHAR)) ;
	CString segChars = CW2T( maru_char_array ) ;
	// automatically calculates size of destination
	_tcscpy_s( m_segChars, segChars ) ;
	ATLASSERT( _tcslen( m_segChars) == static_cast<size_t>(segChars.GetLength())) ;
}
	/*!
	* Sets default values.
	*/
void app_state::setDefaults()
{
	m_data.m_toolbar_visible = TRUE ;

	m_data.set_segchars_to_defaults() ;

	// preferred GUI language
	LANGID lid = ::GetUserDefaultLangID() ;

	if ( (WORD)PRIMARYLANGID( lid ) == LANG_JAPANESE )
	{
		m_data.m_preferred_gui_lang = PREF_LANG_JAPANESE ;
	}
	else
	{
		m_data.m_preferred_gui_lang = PREF_LANG_ENGLISH ;
	}

	m_data.m_font_color = TRUE ;
	m_data.m_font_bold = TRUE ;
	m_data.m_font_italic = TRUE ;
	m_data.m_font_underline = TRUE ;
	m_data.m_skipNumbers = TRUE ;
	m_data.m_skipJ = NO_SKIP ;
	m_data.m_freshInstall = TRUE ;
	m_data.m_select_spaces = TRUE ;
	m_data.m_navigation_type = NAV_TYPE_ASK ;
	m_data.m_shortcuts_active = TRUE ;
	m_data.m_raise_felix = FALSE ;
}


app_state::app_state( const app_state &rhs )
{
	BANNER( "app_state::app_state( const app_state &rhs )" ) ;

	CopyMemory( &m_data, &(rhs.m_data), sizeof(app_data) ) ;
	_tcscpy_s( m_data.m_segChars, rhs.m_data.m_segChars ) ;
	TRACE( m_data.m_segChars ) ;
}


app_state &app_state::operator=( const app_state &rhs )
{
	BANNER( "app_state::operator=( const app_state &rhs )" ) ;

	CopyMemory( &m_data, &(rhs.m_data), sizeof(app_data) ) ;
	_tcscpy_s( m_data.m_segChars, rhs.m_data.m_segChars ) ;
	TRACE( m_data.m_segChars ) ;

	return *this ;
}

int gui_lang_from_shared_key( int value )
{
	// Word writes 1 for Japanese; PowerPoint wrote PREF_LANG_JAPANESE.
	if ( value == 1 || value == PREF_LANG_JAPANESE )
	{
		return PREF_LANG_JAPANESE ;
	}
	return PREF_LANG_ENGLISH ;
}

bool migrate_shared_properties( HKEY root, LPCTSTR from, LPCTSTR to )
{
	CRegKey existing ;
	if ( existing.Open( root, to, KEY_READ ) == ERROR_SUCCESS )
	{
		return false ;
	}

	CString from_props( from ) ;
	from_props += _T("\\PROPERTIES") ;
	CRegKey source ;
	if ( source.Open( root, from_props, KEY_READ ) != ERROR_SUCCESS )
	{
		return false ;
	}

	CString to_props( to ) ;
	to_props += _T("\\PROPERTIES") ;
	CRegKey dest ;
	if ( dest.Create( root, to_props ) != ERROR_SUCCESS )
	{
		return false ;
	}
	// PROPERTIES holds only values, no subkeys.
	// The fixed buffers are big enough: the add-ins write short value names,
	// and DWORDs or strings of at most 512 TCHARs (Word's MANUAL_URL; the
	// segment end characters are 265), so at most about 1 KiB of data. A
	// longer value fails with ERROR_MORE_DATA, and then the copy is deleted
	// and the defaults are used.
	for ( DWORD index = 0 ; ; ++index )
	{
		TCHAR name[256] ;
		DWORD name_len = 256 ;
		BYTE data[2048] ;
		DWORD data_len = sizeof( data ) ;
		DWORD type = 0 ;
		const LONG result = ::RegEnumValue( source, index, name, &name_len, NULL, &type, data, &data_len ) ;
		if ( result == ERROR_NO_MORE_ITEMS )
		{
			break ;
		}
		if ( result != ERROR_SUCCESS || ::RegSetValueEx( dest, name, 0, type, data, data_len ) != ERROR_SUCCESS )
		{
			dest.Close() ;
			::RegDeleteTree( root, to ) ;
			return false ;
		}
	}

	DWORD lang = 0 ;
	if ( dest.QueryDWORDValue( _T("PREFERRED_GUI_LANG"), lang ) == ERROR_SUCCESS )
	{
		dest.SetDWORDValue( _T("PREFERRED_GUI_LANG"), (DWORD)gui_lang_from_shared_key( (int)lang ) ) ;
	}
	return true ;
}
