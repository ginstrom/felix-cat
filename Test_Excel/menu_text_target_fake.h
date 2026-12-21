#pragma once

#include <map>
#include <stdexcept>
#include "../ExcelAssist/ExcelAssist/menu_text.h"

//! Records how many times each menu item's text was set, and whether the menu
//! was marked as up to date. Setting the text of failing_item throws while
//! failures is more than 0, counting down.
class menu_text_target_fake : public menu_text_target
{
public:
	std::map< int, int > times_set ;
	bool tagged ;
	menu_text_item failing_item ;
	int failures ;

	menu_text_target_fake() :
		tagged( false ),
		failing_item( menu_add_gloss ),
		failures( 0 )
	{
	}

	void set_item_text( menu_text_item item )
	{
		if ( item == failing_item && failures > 0 )
		{
			--failures ;
			throw std::runtime_error( "menu item failed" ) ;
		}
		++times_set[ item ] ;
	}
	void set_state_tag()
	{
		tagged = true ;
	}
} ;
