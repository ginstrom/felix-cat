#pragma once

#include <map>
#include "../PowerPointAssist/PowerPointAssist/mode_menu_text.h"

//! Records the text put on each menu item, and how many times each was set.
class mode_menu_target_fake : public mode_menu_target
{
public:
	std::map< int, menu_item_text > text ;
	std::map< int, int > times_set ;

	void set_item_text( mode_menu_item item, const menu_item_text &item_text )
	{
		text.erase( item ) ;
		text.insert( std::make_pair( static_cast< int >( item ), item_text ) ) ;
		++times_set[ item ] ;
	}

	bool has( mode_menu_item item ) const
	{
		return text.find( item ) != text.end() ;
	}
	int caption( mode_menu_item item ) const
	{
		return has( item ) ? text.find( item )->second.caption_id : 0 ;
	}
	int tooltip( mode_menu_item item ) const
	{
		return has( item ) ? text.find( item )->second.tooltip_id : 0 ;
	}
} ;
