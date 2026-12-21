#pragma once

#include "../PowerPointAssist/PowerPointAssist/mode_display.h"

//! A window whose Felix menu and toolbar show the texts it is given.
class mode_display_fake : public mode_display
{
public:
	std::wstring menu ;
	std::wstring mode_item ;
	std::wstring mode_button ;

	mode_display_fake( const std::wstring &menu_text, const std::wstring &item_text, const std::wstring &button_text ) :
		menu( menu_text ), mode_item( item_text ), mode_button( button_text )
	{
	}

	std::wstring menu_caption() const { return menu ; }
	std::wstring mode_item_caption() const { return mode_item ; }
	std::wstring mode_button_tooltip() const { return mode_button ; }
} ;
