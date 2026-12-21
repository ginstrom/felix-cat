#pragma once

/*!
 * What a document window's Felix toolbar and menu show of the current mode,
 * interface, language and shortcut state, kept apart from Office so it can be
 * tested. CConnect reads the text from Office and makes the menus; the tests
 * use fakes.
 */

#include <string>

#include <boost/algorithm/string.hpp>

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

//! True if a menu with this caption is a Felix menu, in any mode and shortcut
//! state, or one from when Felix was called TransAssist.
inline bool is_felix_menu( std::wstring caption )
{
	boost::replace_all( caption, L"&", L"" ) ;
	boost::to_lower( caption ) ;
	return caption.find( L"felix" ) != std::wstring::npos
		|| caption.find( L"transassist" ) != std::wstring::npos ;
}

//! The texts that together depend on the mode, the interface, the language
//! and the shortcut state.
class mode_display
{
public:
	virtual ~mode_display() {}
	//! The caption of the window's Felix menu; empty if it has none.
	virtual std::wstring menu_caption() const = 0 ;
	//! The caption of the toolbar's mode button.
	virtual std::wstring mode_button_caption() const = 0 ;
} ;

//! True if the window shows the mode, the given mode button text, and the
//! shortcut state, which is only in the menu's caption.
inline bool shows_mode( const mode_display &window, toolbar_mode mode, const std::wstring &mode_button,
	bool shortcuts_active )
{
	return window.menu_caption() == felix_menu_caption( mode, shortcuts_active )
		&& window.mode_button_caption() == mode_button ;
}
