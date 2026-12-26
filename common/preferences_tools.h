/*!
	@file preferences_tools.h
	@brief The Rule Manager and the keyboard shortcuts editor, and what to say
	if they aren't installed (#211, #212, #14).
 */

#pragma once

//! The COM server for both tools. Felix's installer doesn't include it.
const LPCWSTR PREFERENCES_TOOLS_SERVER = L"Felix.Preferences" ;

//! Whether the COM server is registered. Using it when it isn't gives a COM error.
inline bool are_preferences_tools_installed(LPCWSTR server_name = PREFERENCES_TOOLS_SERVER)
{
	CLSID class_id ;
	return SUCCEEDED(::CLSIDFromProgID(server_name, &class_id)) ;
}

inline LPCWSTR no_rule_manager_message(bool is_japanese)
{
	return is_japanese ?
		L"このバージョンの Felix には、置換ルールの管理ツールが含まれていません。\n\n既存のルールは引き続き使えます。" :
		L"This version of Felix doesn't include the Rule Manager.\n\nExisting rules still work." ;
}

inline LPCWSTR no_shortcuts_editor_message(bool is_japanese)
{
	return is_japanese ?
		L"このバージョンの Felix には、ショートカットの設定ツールが含まれていません。\n\n設定済みのショートカットは引き続き使えます。" :
		L"This version of Felix doesn't include the keyboard shortcuts editor.\n\nYour shortcuts still work." ;
}

//! For the add-ins' Keyboard Shortcuts button. If the editor isn't installed,
//! says so and returns true.
inline bool explain_missing_shortcuts_editor(HWND parent, bool is_japanese)
{
	if (are_preferences_tools_installed())
	{
		return false ;
	}
	::MessageBoxW(parent, no_shortcuts_editor_message(is_japanese), L"Felix", MB_OK | MB_ICONINFORMATION) ;
	return true ;
}
