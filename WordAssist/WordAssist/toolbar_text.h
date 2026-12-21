#pragma once

/*!
 * The text of the Word add-in's Felix toolbar buttons, which depends on the
 * mode, the classic interface and the language, kept apart from Office so it
 * can be tested. CConnect puts the text on the toolbar: each string is the
 * button's caption, and the string after it its tooltip.
 */

#include "resource.h"
#include "app_state.h"
#include "toolbar_text_target.h"

//! What the toolbar shows. The classic interface has no Review Mode.
enum toolbar_mode
{
	toolbar_classic_mode,
	toolbar_translation_mode,
	toolbar_review_mode
} ;

inline toolbar_mode current_toolbar_mode( bool classic_if, bool translation_mode )
{
	if ( classic_if )
	{
		return toolbar_classic_mode ;
	}
	return translation_mode ? toolbar_translation_mode : toolbar_review_mode ;
}

//! The string ID of a button's caption, for the mode and the saved GUI
//! language.
inline int toolbar_text( toolbar_button button, toolbar_mode mode, int preferred_gui_lang )
{
	int offset = 0 ;
	if ( preferred_gui_lang == PREF_LANG_JAPANESE )
	{
		offset += IDS_MENU_JAPANESE_FIRST - IDS_MENU_ENGLISH_FIRST ;
	}
	if ( mode == toolbar_classic_mode )
	{
		offset += IDS_CLASSIC_MENU_ENGLISH_FIRST - IDS_MENU_ENGLISH_FIRST ;
	}

	if ( mode == toolbar_review_mode )
	{
		switch ( button )
		{
		case toolbar_lookup:		return IDS_MENU_LOOKUP_TRANS + offset ;
		case toolbar_lookup_next:	return IDS_MENU_LOOKUP_NEXT_TRANS + offset ;
		case toolbar_get:			return IDS_MENU_RESTORE + offset ;
		case toolbar_get_and_next:	return IDS_MENU_RESTORE_AND_NEXT + offset ;
		case toolbar_set:			return IDS_MENU_CORRECT_TRANS + offset ;
		case toolbar_set_and_next:	return IDS_MENU_CORRECT_AND_NEXT + offset ;
		case toolbar_switch_mode:	return IDS_MENU_TO_TRANS_MODE + offset ;
		default:					return IDS_MENU_HELP + offset ;
		}
	}

	switch ( button )
	{
	case toolbar_lookup:		return IDS_MENU_LOOKUP + offset ;
	case toolbar_lookup_next:	return IDS_MENU_LOOKUP_NEXT + offset ;
	case toolbar_get:			return IDS_MENU_GET + offset ;
	case toolbar_get_and_next:	return IDS_MENU_GET_AND_NEXT + offset ;
	case toolbar_set:			return IDS_MENU_REGISTER + offset ;
	case toolbar_set_and_next:	return IDS_MENU_SET_AND_NEXT + offset ;
	case toolbar_switch_mode:
		return ( mode == toolbar_classic_mode ? IDS_MENU_GLOSS_N : IDS_MENU_TO_REVIEW_MODE ) + offset ;
	// No mode used to set Help: after a language change it kept the old
	// language until Word restarted.
	default:					return IDS_MENU_HELP + offset ;
	}
}

//! Sets the text of the toolbar's buttons, for the mode and the saved GUI language.
inline void set_toolbar_text( toolbar_text_target &target, toolbar_mode mode, int preferred_gui_lang )
{
	for ( int index = 0 ; index < toolbar_button_count ; ++index )
	{
		const toolbar_button button = static_cast< toolbar_button >( index ) ;
		target.set_button_text( button, toolbar_text( button, mode, preferred_gui_lang ) ) ;
	}
}
