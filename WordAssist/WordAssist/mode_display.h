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

//! Makes the Felix menu of each mode in the active window, in place of the
//! menu that is there.
class mode_menus
{
public:
	virtual ~mode_menus() {}
	virtual void switch_to_classic_menu() = 0 ;
	virtual void switch_to_translation_menu() = 0 ;
	virtual void switch_to_review_menu() = 0 ;
} ;

//! Makes the menu that belongs to the mode.
inline void switch_to_mode_menu( mode_menus &menus, toolbar_mode mode )
{
	if ( mode == toolbar_classic_mode )
	{
		menus.switch_to_classic_menu() ;
	}
	else if ( mode == toolbar_review_mode )
	{
		menus.switch_to_review_menu() ;
	}
	else
	{
		menus.switch_to_translation_menu() ;
	}
}
