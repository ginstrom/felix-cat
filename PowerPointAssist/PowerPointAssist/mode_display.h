#pragma once

/*!
 * What a document window's Felix toolbar and menu show of the current mode,
 * language and shortcut state, kept apart from Office so it can be tested.
 * CConnect reads the text from Office; the tests use a fake source.
 */

#include <string>

//! The Felix menu's caption: "[-]" says that the keyboard shortcuts are off.
inline std::wstring felix_menu_caption( bool shortcuts_active )
{
	return shortcuts_active ? L"Feli&x" : L"Feli&x [-]" ;
}

//! The texts that together depend on the mode, the language and the shortcut state.
class mode_display
{
public:
	virtual ~mode_display() {}
	//! The caption of the Felix menu itself.
	virtual std::wstring menu_caption() const = 0 ;
	//! The caption of the menu's mode item.
	virtual std::wstring mode_item_caption() const = 0 ;
	//! The tooltip of the toolbar's mode button.
	virtual std::wstring mode_button_tooltip() const = 0 ;
} ;

//! True if the window shows the given mode item and button text, and the
//! shortcut state, which is only in the menu's caption.
inline bool shows_mode( const mode_display &window, const std::wstring &mode_item, const std::wstring &mode_button,
	bool shortcuts_active )
{
	return window.menu_caption() == felix_menu_caption( shortcuts_active )
		&& window.mode_item_caption() == mode_item
		&& window.mode_button_tooltip() == mode_button ;
}
