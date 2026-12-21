#pragma once

/*!
 * Puts the text on the Felix menu's items, kept apart from Office so it can
 * be tested. CConnect puts the text on the Office menu; the tests use a fake
 * target.
 */

//! The Felix menu's items.
enum menu_text_item
{
	menu_add_gloss,
	menu_add_memory,
	menu_lookup,
	menu_lookup_next,
	menu_set,
	menu_set_and_next,
	menu_get,
	menu_get_and_next,
	menu_next,
	menu_prev,
	menu_gloss_popup,
	menu_gloss_entry_1,
	menu_gloss_entry_10 = menu_gloss_entry_1 + 9,
	menu_auto_popup,
	menu_auto_trans_sel,
	menu_auto_trans_sheet,
	menu_auto_trans_workbook,
	menu_switch_lang,
	menu_preferences,
	menu_text_item_count
} ;

//! Something that can show the menu's text, in the current mode and language.
//! CConnect implements it with Office command bar controls; the tests use a
//! fake. Both functions throw if the control can't be changed.
class menu_text_target
{
public:
	virtual ~menu_text_target() {}
	//! Sets an item's caption and tooltip.
	virtual void set_item_text( menu_text_item item ) = 0 ;
	//! Marks the menu as showing the current mode, language and shortcut
	//! state, so that shows_current_mode finds it.
	virtual void set_state_tag() = 0 ;
} ;

/*!
 * Sets the text of every menu item, then marks the menu as up to date.
 *
 * Doesn't catch errors: switch_mode must know that the menu doesn't show the
 * new mode, and on_window_activated's caller logs the error.
 */
inline void set_menu_text( menu_text_target &target )
{
	for ( int item = 0 ; item < menu_text_item_count ; ++item )
	{
		target.set_item_text( static_cast< menu_text_item >( item ) ) ;
	}
	target.set_state_tag() ;
}
