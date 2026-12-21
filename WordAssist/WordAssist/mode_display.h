#pragma once

/*!
 * What a document window's Felix toolbar and menu show of the current mode,
 * interface, language and shortcut state, kept apart from Office so it can be
 * tested. CConnect reads the text from Office and makes the menus; the tests
 * use fakes.
 */

#include <string>

#include "toolbar_text.h"

//! The Felix menu's caption: "[*]" says that this is Review Mode, and "[-]"
//! that the keyboard shortcuts are off.
inline std::wstring felix_menu_caption( toolbar_mode mode, bool shortcuts_active )
{
	std::wstring caption = L"Feli&x" ;
	if ( mode == toolbar_review_mode )
	{
		caption += L" [*]" ;
	}
	if ( ! shortcuts_active )
	{
		caption += L" [-]" ;
	}
	return caption ;
}
