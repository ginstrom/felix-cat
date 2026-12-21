#include "stdafx.h"
#include "Hooker.h"
#include "logging.h"
#include "hook_log.h"

using namespace except;

HHOOK	hkb ;
shortcuts::KeyboardShortcuts *hook_keys ;


shortcuts::KeyboardShortcuts* getInterface() 
{
	return hook_keys ;
}

//////////////////////////////////////////////////////////////////////////
// Keyboard listener proc
//////////////////////////////////////////////////////////////////////////

LRESULT __declspec(dllexport)__stdcall  CALLBACK KeyboardProc(int nCode,
															  WPARAM wParam, 
															  LPARAM lParam)
{
	static const int stop_flags = ( KF_DLGMODE | KF_UP | KF_MENUMODE ) ;
	if ( HC_ACTION != nCode )
	{
		return CallNextHookEx(hkb, nCode, wParam, lParam); 
	}

	// get the first word
	const WORD wKeystrokeMsg = (WORD)(lParam >> 16);

	if ( wKeystrokeMsg & stop_flags ) // key is up
	{
		shortcuts::log_hook_pass_on( "dialog or menu mode", wParam, wKeystrokeMsg ) ;
		return CallNextHookEx(hkb, nCode, wParam, lParam); 
	}
	if ( wParam == VK_MENU || wParam == VK_CONTROL ) 
	{
		return CallNextHookEx(hkb, nCode, wParam, lParam); 
	}

	// Only react when keyboard focus is in the main window (not a dialog or prompt)
	if ( ! shortcuts::keystroke_target_is_main_window( ::GetFocus(), L"PPTFrameClass" ) )
	{
		shortcuts::log_hook_pass_on( "focus not in main window", wParam, wKeystrokeMsg ) ;
		return CallNextHookEx(hkb, nCode, wParam, lParam);
	}

	const bool control_key_pressed = control_key_is_pressed() ;
	const bool alt_key_pressed = alt_key_is_pressed(wKeystrokeMsg) ;

	// Don't react to control + shift combo
	if (control_key_pressed && shortcuts::physical_shift_key_is_pressed())
	{
		shortcuts::log_hook_pass_on( "ctrl+shift guard", wParam, wKeystrokeMsg ) ;
		return CallNextHookEx(hkb, nCode, wParam, lParam); 
	}

	if (hook_keys->receive_keypress(control_key_pressed, alt_key_pressed, static_cast<wchar_t>(wParam)))
	{
		return 1 ;
	}
	shortcuts::log_hook_pass_on( hook_keys->m_shortcuts_enabled ? "not mapped or declined" : "shortcuts off", wParam, wKeystrokeMsg ) ;
	return CallNextHookEx(hkb, nCode, wParam, lParam); 

}

// installhook
BOOL installhook( shortcuts::KeyboardShortcuts *keys )
{
	hook_keys = keys ;
	HINSTANCE res ;
#ifdef UNIT_TEST
	res = NULL ;
#else
	res = _AtlModule.GetResourceInstance() ;
#endif

	hkb=SetWindowsHookEx(WH_KEYBOARD,
						(HOOKPROC)KeyboardProc,
						res,
						::GetCurrentThreadId() ); 

	return TRUE;
}

// uninstallhook
BOOL uninstallhook( shortcuts::KeyboardShortcuts *keys )
{
	keys ;

	ATLASSERT( hook_keys == keys ) ;

	return UnhookWindowsHookEx( hkb ) ;

}
