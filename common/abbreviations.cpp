#include "stdafx.h"
#include "abbreviations.h"
#include "input_device_file.h"
#include "logging.h"

void Abbreviations::load(const wstring &text)
{
	std::vector<wstring> tokens ;
	boost::split(tokens, text, boost::is_space()) ;
	if (! tokens.empty())
	{
		m_abbreviations.clear() ;
		for(wstring token: tokens)
		{
			if (! token.empty())
			{
				m_abbreviations.insert(token) ;
			}
		}
	}
}

Abbreviations::Abbreviations()
{
	// add common abbreviations
	std::vector<wstring> tmp{ L"Mr.", L"Mrs.", L"Ms.", L"Dr.", L"e.g.", L"i.e." };
	std::copy(tmp.begin(), tmp.end(), std::inserter(m_abbreviations, m_abbreviations.begin())) ;
}

const char * const DEFAULT_ABBREVIATIONS_TEXT = "Mr.\r\nDr.\r\nMrs.\r\nMs.\r\ne.g.\r\ni.e.\r\n" ;

CString prepare_abbreviations_file( output_device_ptr output, input_device_ptr input )
{
	const CString filename = get_config_filename( _T("abbreviations.txt"), output ) ;
	if ( ! input->exists( filename ) )
	{
		output->open( filename ) ;
		output->write( string( DEFAULT_ABBREVIATIONS_TEXT ) ) ;
		output->close() ;
	}
	return filename ;
}

void edit_abbreviations( HWND parent )
{
	output_device_ptr output( new OutputDeviceFile ) ;
	input_device_ptr input( new InputDeviceFile ) ;
	const CString filename = prepare_abbreviations_file( output, input ) ;

	SHELLEXECUTEINFO info = { sizeof( info ) } ;
	info.fMask = SEE_MASK_NOCLOSEPROCESS ;
	info.hwnd = parent ;
	info.lpVerb = _T("open") ;
	info.lpFile = _T("notepad.exe") ;
	CString params ;
	params.Format( _T("\"%s\""), static_cast<LPCTSTR>( filename ) ) ;
	info.lpParameters = params ;
	info.nShow = SW_SHOWNORMAL ;
	if ( ! ::ShellExecuteEx( &info ) || ! info.hProcess )
	{
		logging::log_error( "Failed to open the abbreviations file in Notepad" ) ;
		::MessageBox( parent, filename, _T("Could not open the abbreviations file"), MB_OK | MB_ICONERROR ) ;
		return ;
	}

	// The caller reloads the abbreviations after the dialog closes,
	// so wait here until the user is done editing.
	const BOOL was_enabled = parent && ::IsWindowEnabled( parent ) ;
	if ( was_enabled )
	{
		::EnableWindow( parent, FALSE ) ;
	}
	bool waiting = true ;
	while ( waiting )
	{
		const DWORD result = ::MsgWaitForMultipleObjects( 1, &info.hProcess, FALSE, INFINITE, QS_ALLINPUT ) ;
		if ( result != WAIT_OBJECT_0 + 1 )
		{
			break ;
		}
		MSG msg ;
		while ( waiting && ::PeekMessage( &msg, NULL, 0, 0, PM_REMOVE ) )
		{
			if ( msg.message == WM_QUIT )
			{
				// Leave it for the host's own message loop.
				::PostQuitMessage( static_cast<int>( msg.wParam ) ) ;
				waiting = false ;
				break ;
			}
			::TranslateMessage( &msg ) ;
			::DispatchMessage( &msg ) ;
		}
	}
	::CloseHandle( info.hProcess ) ;
	if ( was_enabled )
	{
		::EnableWindow( parent, TRUE ) ;
		::SetForegroundWindow( parent ) ;
	}
}
