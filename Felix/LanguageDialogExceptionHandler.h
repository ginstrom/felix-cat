#pragma once

#include "WindowExceptionHandler.h"

/**
@class CLanguageDialogExceptionHandler
@brief The exception handler of the dialogs that ask for languages.
*
* What they throw is a message about the input, so it is titled like the dialog
* rather than "Exception" (#178).
*/
template < class T >
class CLanguageDialogExceptionHandler : public CWindowExceptionHandler< T >
{
public:
	using CWindowExceptionHandler< T >::handle_exception ;

	BOOL handle_exception( except::CException &e, const CString &failure_message ) override
	{
		CWindow window( static_cast< T* >(this)->m_hWnd ) ;
		CString caption( L"Exception" ) ;
		if ( window.IsWindow() )
		{
			window.FlashWindow( FALSE ) ;
			window.GetWindowText( caption ) ;
		}
		const CString message = caption + L":\r\n" + failure_message ;
		logging::log_error(string2string(wstring(static_cast< LPCWSTR >(message)))) ;
		logging::log_exception(e) ;
		show_validation_message(e, message, caption) ;
		return FALSE ;
	}

	virtual void show_validation_message( except::CException &e, const CString &message, const CString &title )
	{
		e.notify_user( message, MB_OK, title, static_cast< T* >(this)->m_hWnd ) ;
	}
} ;
