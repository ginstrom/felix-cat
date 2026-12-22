#pragma once

/*!
 * The text of the Felix menu items whose labels depend on the mode or the
 * language (#80, #105, #173), kept apart from Office so it can be tested.
 * CConnect puts the text on the menu; the tests use a fake target.
 */

#include "resource.h"
#include "app_state.h"

//! The menu items whose text set_mode_menu_text sets.
enum mode_menu_item
{
	mode_menu_get,
	mode_menu_get_and_next,
	mode_menu_set,
	mode_menu_set_and_next,
	mode_menu_extend_lookup,
	mode_menu_switch_mode,
	mode_menu_item_count
} ;

//! String IDs of a menu item's caption and tooltip.
struct menu_item_text
{
	int caption_id ;
	int tooltip_id ;

	menu_item_text( int caption, int tooltip ) : caption_id( caption ), tooltip_id( tooltip ) {}
} ;

//! True if the add-in's saved GUI language (app_state::get_preferred_gui_lang) is Japanese.
inline bool gui_is_japanese( int preferred_gui_lang )
{
	return preferred_gui_lang == PREF_LANG_JAPANESE ;
}

//! The caption and tooltip of a menu item, for the mode and the saved GUI language.
inline menu_item_text mode_menu_text( mode_menu_item item, bool translation_mode, int preferred_gui_lang )
{
	const bool japanese = gui_is_japanese( preferred_gui_lang ) ;

	switch ( item )
	{
	case mode_menu_get:
		if ( translation_mode )
		{
			return japanese ? menu_item_text( IDS_GET_J, IDS_GET_J ) : menu_item_text( IDB_GET, IDB_GET ) ;
		}
		return japanese ? menu_item_text( IDS_MENU_RESTORE_J, IDS_MENU_RESTORE_J ) : menu_item_text( IDS_MENU_RESTORE_E, IDS_MENU_RESTORE_E ) ;
	case mode_menu_get_and_next:
		if ( translation_mode )
		{
			return japanese ? menu_item_text( IDS_GET_AND_NEXT_J, IDS_GET_AND_NEXT_J ) : menu_item_text( IDB_GET_AND_NEXT, IDB_GET_AND_NEXT ) ;
		}
		return japanese ? menu_item_text( IDS_MENU_RESTORE_AND_NEXT_J, IDS_MENU_RESTORE_AND_NEXT_J ) : menu_item_text( IDS_MENU_RESTORE_AND_NEXT_E, IDS_MENU_RESTORE_AND_NEXT_E ) ;
	case mode_menu_set:
		if ( translation_mode )
		{
			return japanese ? menu_item_text( IDS_SET_J, IDS_SET_J ) : menu_item_text( IDB_SET, IDB_SET ) ;
		}
		return japanese ? menu_item_text( IDS_CORRECT_TRANS_J, IDS_CORRECT_TRANS_J ) : menu_item_text( IDS_MENU_CORRECT_E, IDS_MENU_CORRECT_E ) ;
	case mode_menu_set_and_next:
		if ( translation_mode )
		{
			return japanese ? menu_item_text( IDS_SET_AND_NEXT_J, IDS_SET_AND_NEXT_J ) : menu_item_text( IDB_SET_AND_NEXT, IDB_SET_AND_NEXT ) ;
		}
		return japanese ? menu_item_text( IDS_MENU_CORRECT_AND_NEXT_J, IDS_MENU_CORRECT_AND_NEXT_J ) : menu_item_text( IDS_MENU_CORRECT_AND_NEXT_E, IDS_MENU_CORRECT_AND_NEXT_E ) ;
	case mode_menu_extend_lookup:
		return japanese ? menu_item_text( IDS_EXTEND_LOOKUP_J, IDS_EXTEND_LOOKUP_J ) : menu_item_text( IDS_EXTEND_LOOKUP, IDS_EXTEND_LOOKUP_TT ) ;
	default:
		// The mode item names the mode it switches to.
		if ( translation_mode )
		{
			return japanese ? menu_item_text( IDS_TO_REVIEW_MODE_J, IDS_TO_REVIEW_MODE_J ) : menu_item_text( IDS_TO_REVIEW_MODE_E, IDS_TO_REVIEW_MODE_E ) ;
		}
		return japanese ? menu_item_text( IDS_TO_TRANS_MODE_J, IDS_TO_TRANS_MODE_J ) : menu_item_text( IDS_TO_TRANS_MODE_E, IDS_TO_TRANS_MODE_E ) ;
	}
}

//! Something that can show a menu item's text. CConnect implements it with
//! Office command bar buttons; the tests use a fake.
class mode_menu_target
{
public:
	virtual ~mode_menu_target() {}
	virtual void set_item_text( mode_menu_item item, const menu_item_text &text ) = 0 ;
} ;

//! Sets the text of every item in mode_menu_item, for the mode and the saved GUI language.
inline void set_mode_menu_text( mode_menu_target &target, bool translation_mode, int preferred_gui_lang )
{
	for ( int item = 0 ; item < mode_menu_item_count ; ++item )
	{
		const mode_menu_item menu_item = static_cast< mode_menu_item >( item ) ;
		target.set_item_text( menu_item, mode_menu_text( menu_item, translation_mode, preferred_gui_lang ) ) ;
	}
}
